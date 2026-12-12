#!/usr/bin/env python3
"""Read-only evidence collection; never run or flash a firmware binary.

Retain original workflow ZIP bytes, including adverse results. Independently
verify available archive digests, committed input manifests and target output
hashes. SDK/library hashes are recorded by the original builds, not re-derived
on this archive-only runner. No inference of runtime stack or physical cadence.
"""
import argparse
import concurrent.futures
import functools
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import urllib.request
import zipfile

RUNS = {
    "early": [48994688018,48995017168,48995414442,48995762017,48996143658],
    "refined": [48996451545,48996787947,48997225163,48997419923,48997578074],
    "matched": [48998146981],
    "extra": [48998330883,48998570425],
    "final": [48998641061,48998823935],
}
# The full mirrored-products workflow deliberately checks out the earlier,
# immutable products implementation for BOTH host and target jobs.
EXPLICIT_CHECKOUT_PINS = {48998823935: "a7e9f8799c181a683252561b014ec014175e59da"}
ROOT = Path(__file__).resolve().parents[2]
PROJECT = "experiments/voxel-frontiers-003/"
API = "https://api.github.com/repos/" + os.environ["GITHUB_REPOSITORY"]
TOKEN = os.environ["GITHUB_TOKEN"]


def require(ok, message):
    if not ok:
        raise RuntimeError(message)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def fingerprint(values):
    return sha(json.dumps(values,sort_keys=True).encode())


def file_sha(path):
    h=hashlib.sha256()
    with path.open("rb") as f:
        for b in iter(lambda:f.read(1024*1024),b""):
            h.update(b)
    return h.hexdigest()


def request(path):
    req=urllib.request.Request(API+"/"+path,headers={
        "Accept":"application/vnd.github+json",
        "User-Agent":"CYD-WANDERER-read-only-evidence",
        "X-GitHub-Api-Version":"2022-11-28"})
    # Authorization is only attached to the GitHub request; never forward it
    # to the signed storage URL returned by the download endpoint.
    req.add_unredirected_header("Authorization","Bearer "+TOKEN)
    return urllib.request.urlopen(req,timeout=120)


def api(path):
    with request(path) as response:
        return json.load(response)


def page(path,key):
    result=[]
    for i in range(1,101):
        chunk=api(path+("?"+"" if "?" not in path else "&")+"per_page=100&page="+str(i))[key]
        result.extend(chunk)
        if len(chunk)<100:
            return result
    raise RuntimeError("pagination limit reached")


@functools.lru_cache(maxsize=None)
def tree(commit):
    return subprocess.check_output(["git","rev-parse",commit+"^{tree}"],cwd=ROOT,text=True).strip()


@functools.lru_cache(maxsize=None)
def git_file(commit,path):
    return sha(subprocess.check_output(["git","show",commit+":"+path],cwd=ROOT))


def verify_sources(commit, expected_tree, inputs, prefix=""):
    require(tree(commit)==expected_tree,"git tree mismatch "+commit)
    for path,digest in inputs.items():
        require(git_file(commit,prefix+path)==digest,"source hash mismatch "+commit+":"+prefix+path)
    return len(inputs)


def member_sha(z,n):
    h=hashlib.sha256()
    with z.open(n) as f:
        for b in iter(lambda:f.read(1024*1024),b""):
            h.update(b)
    return h.hexdigest()


def json_at(z,n):
    return json.loads(z.read(n))


def entry_frames(z,n):
    # Linked instruction entry sizes, not dynamic call-chain high water.
    functions=[]
    current=None
    wanted=re.compile(r"(Cavern::(?:rayPrepared|projectThrough|startProjection|prepare|shadeSurfaceVertexLit|renderRow)\(|^loop\(\)$|^__divsf3$)")
    with z.open(n) as f:
        for raw in f:
            line=raw.decode("utf-8","replace").rstrip()
            match=re.match(r"^[0-9a-f]+ <(.*)>:$",line)
            if match:
                current=match[1]
                continue
            if current and wanted.search(current):
                match=re.search(r"\bentry\s+a1,\s*(0x[0-9a-f]+|\d+)",line)
                if match:
                    value=int(match[1],0)
                    functions.append({"function":current,"entry_bytes":value})
                    current=None
    return functions


def verify_zip(z,run,artifact,out):
    build_source=run["build_source_sha"]
    names=set(z.namelist())
    require(z.testzip() is None,"bad ZIP CRC "+str(artifact["id"]))
    target_names=[n for n in names if n.endswith("build-receipt.json")]
    summary={"members":len(names),"receipts":[],"measurements":{},"target":bool(target_names)}
    for n in sorted(target_names):
        b=json_at(z,n)
        parent=n[:-len("build-receipt.json")]
        require(b["commit"]==build_source,"target run/source mismatch")
        require(not b["dirty"],"dirty target source")
        count=verify_sources(b["commit"],b["tree"],b["inputs"],PROJECT)
        require(fingerprint(b["inputs"])==b["source_sha256"],"target source fingerprint mismatch")
        require(fingerprint(b["installed_source_inputs"])==b["installed_source_inputs_sha256"],"installed inventory fingerprint mismatch")
        require(fingerprint(b["build_environment"])==b["build_environment_sha256"],"target environment fingerprint mismatch")
        actual={}
        for f in ("firmware.bin","firmware.elf","firmware.map","resources.json"):
            path=parent+f
            require(path in names,"missing linked output "+path)
            actual[f]=member_sha(z,path)
            require(actual[f]==b["outputs"][f],"linked output hash mismatch "+path)
        require(b["source_sha256"].encode() in z.read(parent+"firmware.bin"),"embedded fingerprint absent")
        rr=json_at(z,parent+"resources.json")
        require(rr["elf_sha256"]==actual["firmware.elf"],"resource ELF hash mismatch")
        require(rr["render_dimensions"]==[320,240] and rr["native_capability_samples"]==76800,"not native target")
        require(not rr["physical_operations"] and not b["qualification"]["physical_operations"],"physical operations present")
        require(not b["qualification"]["psram_required"] and b["qualification"]["physical_acceptance"]=="NOT RUN","unexpected qualification")
        require(rr["compiler_sizeof"]["mode_storage_bytes"]<=rr["storage_admission_limit_bytes"],"mode storage limit exceeded")
        frames=entry_frames(z,parent+"lab002-disassembly.txt") if parent+"lab002-disassembly.txt" in names else []
        item={"environment":b["environment"],"commit":b["commit"],"tree":b["tree"],"source_inputs_verified":count,
              "source_sha256":b["source_sha256"],"expanded_definitions":b["build_environment"]["expanded_definitions"],
              "compiler":b["compiler"],"app_bytes":z.getinfo(parent+"firmware.bin").file_size,
              "linked_output_hashes":actual,"omitted_build_outputs":sorted(set(b["outputs"])-set(actual)),
              "compiler_sizeof":rr["compiler_sizeof"],"static_dram_bytes":rr["static_dram_bytes"],
              "iram_sections_bytes":rr["iram_sections_bytes"],"storage_admission_limit_bytes":rr["storage_admission_limit_bytes"],
              "linked_entry_frames":frames,"physical_acceptance":"NOT RUN"}
        summary["receipts"].append(item)
        if artifact["name"].startswith("roofed002-matched-target-"):
            dest=out/"app-only-matched"/b["environment"]
            dest.mkdir(parents=True,exist_ok=False)
            for f in ("firmware.bin","build-receipt.json","resources.json","lab002-sha256.txt","lab002-sections.txt","lab002-symbols.txt"):
                if parent+f in names:
                    with z.open(parent+f) as src,(dest/f).open("wb") as dst:
                        shutil.copyfileobj(src,dst)
            (dest/"identity.json").write_text(json.dumps(item,indent=2)+"\n")
    for n in sorted(names):
        if n=="receipt.json" or n.endswith("/receipt.json"):
            b=json_at(z,n)
            item={"path":n}
            if "candidate_commit" in b:
                require(b["candidate_commit"]==build_source,"host candidate run/source mismatch")
                require(not b.get("candidate_dirty"),"dirty host source")
                item["candidate_inputs_verified"]=verify_sources(b["candidate_commit"],b["candidate_tree"],b["candidate_inputs"])
                item["reference_inputs_verified"]=verify_sources(b["control_commit"],b["control_tree"],b["reference_inputs"])
                override=b.get("reference_witness_override")
                if override:
                    path="experiments/roofed-rendering-lab-001/shared/witness.cpp"
                    require(git_file(b["candidate_commit"],path)==override["shared"] and git_file(b["control_commit"],path)==override["pinned"],"shared witness override mismatch")
                item.update({"candidate":b["candidate_commit"],"control":b["control_commit"],"variant":b.get("variant"),"scene":b.get("scene")})
            elif "source_hashes" in b and "commit" in b:
                require(b["commit"]==build_source,"phase run/source mismatch")
                item["source_inputs_verified"]=verify_sources(b["commit"],b["tree"],b["source_hashes"])
                for t in b.get("traces",[]):
                    rel=n[:-len("receipt.json")]+f"traces/{t['arm']}/case-{t['case']}.u32"
                    require(member_sha(z,rel)==t["sha256"],"material trace hash mismatch "+rel)
            elif "candidate" in b and "control" in b and isinstance(b.get("candidate"),str) and "control_inputs" in b:
                require(b["candidate"]==build_source,"mode run/source mismatch")
                require(tree(b["candidate"])==b["tree"],"mode candidate tree mismatch")
                require(git_file(b["candidate"],"experiments/roofed-rendering-lab-002/mode_matrix.cpp")==b["source_sha256"],"mode witness hash mismatch")
                item["reference_inputs_verified"]=verify_sources(b["control"],tree(b["control"]),b["control_inputs"])
            else:
                # Additional triad/standalone schemas are preserved verbatim;
                # do not pretend that unknown schema got full source checking.
                item["source_audit"]="preserved schema; archive SHA/CRC checked"
            summary["receipts"].append(item)
        if n.endswith(("summary.json","comparison.json","adversarial.json","threaded.json","results.json")):
            summary["measurements"][n]=json_at(z,n)
    return summary


def collect(run,artifact,out):
    record={"run_id":run["id"],"run_conclusion":run["conclusion"],"run_source":run["head_sha"],"declared_build_source":run["build_source_sha"],
            "artifact_id":artifact["id"],"artifact_name":artifact["name"],"reported_digest":artifact.get("digest"),
            "artifact_url":artifact["archive_download_url"],"size_reported":artifact["size_in_bytes"]}
    path=out/"original-zips"/f"{artifact['id']}-{artifact['name']}.zip"
    try:
        require(not artifact["expired"],"expired artifact")
        with request(f"actions/artifacts/{artifact['id']}/zip") as src,path.open("wb") as dst:
            shutil.copyfileobj(src,dst)
        digest=file_sha(path)
        require(artifact.get("digest")=="sha256:"+digest,"archive SHA-256 mismatch")
        record["download_sha256"]=digest
        record["download_bytes"]=path.stat().st_size
        with zipfile.ZipFile(path) as z:
            record.update(verify_zip(z,run,artifact,out))
        record["integrity"]="PASS"
    except Exception as e:
        record["integrity"]="FAIL"
        record["error"]=str(e)
    print(json.dumps({k:v for k,v in record.items() if k in ("artifact_id","artifact_name","integrity","error","download_bytes")}),flush=True)
    return record


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--group",choices=["host",*RUNS],required=True)
    p.add_argument("--out",type=Path,required=True)
    p.add_argument("--include-final",action="store_true")
    a=p.parse_args()
    out=a.out.resolve()
    (out/"original-zips").mkdir(parents=True,exist_ok=False)
    groups=[k for k in RUNS if k!="final" or a.include_final] if a.group=="host" else [a.group]
    work=[];run_records=[]
    for rid in [rid for group in groups for rid in RUNS[group]]:
        run=api(f"actions/runs/{rid}")
        require(run["status"]=="completed",f"run {rid} not complete")
        pin=EXPLICIT_CHECKOUT_PINS.get(rid)
        if pin:
            workflow=subprocess.check_output(["git","show",run["head_sha"]+":"+run["path"]],cwd=ROOT,text=True)
            require(workflow.count("ref: "+pin)==2,"declared build pin not present in both workflow jobs")
            tree(pin)
        run["build_source_sha"]=pin or run["head_sha"]
        jobs=page(f"actions/runs/{rid}/jobs","jobs")
        arts=page(f"actions/runs/{rid}/artifacts","artifacts")
        run_records.append({"id":rid,"head_sha":run["head_sha"],"declared_build_source":run["build_source_sha"],"conclusion":run["conclusion"],
                            "jobs":[{k:j[k] for k in ("id","name","status","conclusion","html_url")} for j in jobs],
                            "artifacts":[{k:x.get(k) for k in ("id","name","digest","size_in_bytes","expired","archive_download_url")} for x in arts]})
        for artifact in arts:
            target=("-xtensa-" in artifact["name"] or "-matched-target-" in artifact["name"])
            if (a.group=="host" and not target) or (a.group=="final") or (a.group!="host" and target):
                work.append((run,artifact))
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
        records=list(pool.map(lambda item:collect(*item,out),work))
    index={"physical_operations":[],"group":a.group,"campaigns":run_records,"artifacts":records,
           "verified_artifacts":sum(x["integrity"]=="PASS" for x in records),"total_artifacts":len(records)}
    # Preserve all data even if a verification fails. The original conclusion
    # of an intentionally adverse run is distinct from archive integrity.
    (out/"verified-index.json").write_text(json.dumps(index,indent=2)+"\n")
    (out/"READ-ME.txt").write_text("DRAFT / HOLD — experimental evidence, not flashing authorization.\n"
      "Original archive ZIP bytes, including failures, are retained. Read verified-index.json.\n"
      "Firmware only; bootloader and partition binaries omitted from app-only kits.\n"
      "Do not upload or execute images without separate owner approval. No physical operation occurred.\n")
    print(json.dumps({"group":a.group,"verified":index["verified_artifacts"],"total":len(records),"bytes":sum(x.get("download_bytes",0) for x in records)}))
    return 0 if index["verified_artifacts"]==len(records) else 1

if __name__=="__main__":raise SystemExit(main())
