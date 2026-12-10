#!/usr/bin/env python3
"""Audit protected lineage and reproduce original004 without donor/hardware writes."""
from pathlib import Path, PurePosixPath
import argparse, datetime, hashlib, json, os, shutil, subprocess, sys, tempfile, urllib.error, urllib.request, zipfile

ROOT=Path(__file__).resolve().parents[1]
REPO=ROOT.parents[1]
REPOSITORY="techrote/CYD-WANDERER"
REMOTE="https://github.com/"+REPOSITORY+".git"
PREDECESSOR="bbc8293f35d3035cc28ba1631884af53911c07aa"
PREDECESSOR_TREE="68c6e747cd3d9a570f9655adc0526e970a73049c"
DELIVERY="f6bffcf0a5f635e6dd6e3819a9bf587491f6a629"
DELIVERY_TREE="eda7ee378e5e1bebbce38fc41a8dac0df15f140d"
PR1="32f692c7a0603531149393045bf985794d2f3ec7"
PR1_TREE="f2018302eec4bcdc331430c48b094fc3df78bf0a"
VISIONS="8a5cab55e814993361ba0aa3724746eacaa110a4"
VISIONS_TREE="a62b742774930d1bab8452b8bf31e7031a1d53cd"
WANDER="e376edd06ef5416a61dbdeb195a496d0c8812784"
WANDER_TREE="64c07900c501678b578cdc1d8e7889460d765ac7"
PR1_DIRS={"wanderer-005":"8ea7b23be10d2a52fd3ad6e3bd56b31b92fef6b9",
          "wanderer-006":"eabda2b056037f7f111aa436570ec9aa4acf3ca7",
          "wanderer-007":"127ae5d7fc5cba2ae66a9bbcb32af0db03c76473",
          "wanderer-008":"d0b3e9a39ac61b5d8550d54030aefcf4a0bdd546",
          "wanderer-010":"b84bfcefeb188d2b0ca99e84ebba2c147bfc5e67"}
OLD_ARTIFACT=16209490203
OLD_ARTIFACT_SHA="36a4d19c2451d43b0931d10d0e0d094b647137adb38e5d10c5e6b5e93dc2f3d9"
OLD_ZIPS={
 "CYD-VOXEL-TANGENTS-001-BROWSER.zip":(5987531,"a47d18f068ea409272cc2f93e3df74722985981c67628d4af3d940038dd47004"),
 "CYD-VOXEL-TANGENTS-001-FIRMWARE.zip":(16180575,"32c8c213c59e1cbb2f74350e14b79981f8214c3e530812d4d88d80fa5a7a8f0c")}
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument("--output",type=Path,default=ROOT/"build/lineage-audit")
parser.add_argument("--donor",type=Path,help="Existing VISI0NS checkout: read only; otherwise create an isolated sparse clone")
parser.add_argument("--compiler",default="g++")
parser.add_argument("--preserve-predecessor-package",action="store_true",
                    help="Download exact preferred001 Actions artifact and retain/strictly verify both original ZIPs")
args=parser.parse_args()
out=args.output.resolve()
if out.exists() and any(out.iterdir()):raise SystemExit("Audit output must be empty; previous evidence is preserved")
out.mkdir(parents=True,exist_ok=True)
commands=[]
def sha(data):return hashlib.sha256(data).hexdigest()
def file_sha(path):return sha(path.read_bytes())
def run(command,cwd=REPO):
    command=list(map(str,command));commands.append({"command":command,"cwd":str(cwd)})
    return subprocess.check_output(command,cwd=cwd,stderr=subprocess.STDOUT)
def git(*arguments,cwd=REPO):return run(["git","-C",str(cwd),*arguments],cwd=cwd)
def require(value,message):
    if not value:raise RuntimeError(message)
def ensure_commit(commit):
    present=subprocess.run(["git","-C",str(REPO),"cat-file","-e",commit+"^{commit}"],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
    if present.returncode:git("fetch","--no-tags","--depth=1",REMOTE,commit)
def inventory(commit,prefix):
    result={}
    data=git("ls-tree","-r","-z","--full-tree",commit,"--",prefix)
    for entry in data.split(b"\0"):
        if not entry:continue
        attributes,path=entry.split(b"\t",1);mode,kind,blob=attributes.decode().split()
        name=path.decode()
        require(kind=="blob" and mode in ("100644","100755"),"Unexpected non-file in protected inventory: "+name)
        payload=git("cat-file","blob",blob)
        result[name]={"git_blob":blob,"mode":mode,"bytes":len(payload),"sha256":sha(payload)}
    require(result,"Empty protected inventory: "+prefix)
    return result
def api(path):
    token=os.environ.get("GITHUB_TOKEN") or os.environ.get("GH_TOKEN")
    headers={"Accept":"application/vnd.github+json","User-Agent":"CYD-WANDERER-lineage-audit"}
    if token:headers["Authorization"]="Bearer "+token
    request=urllib.request.Request("https://api.github.com/"+path,headers=headers)
    with urllib.request.urlopen(request,timeout=60) as response:return json.load(response)
def live_refs():
    data=git("ls-remote",REMOTE,"refs/heads/main","refs/pull/1/head","refs/pull/2/head",
             "refs/heads/research/voxel-game-tangents-001")
    result={}
    for line in data.decode().splitlines():
        commit,name=line.split();result[name]=commit
    require(all(name in result for name in ("refs/heads/main","refs/pull/1/head","refs/pull/2/head")),"Missing current main/PR references")
    return result
class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self,req,fp,code,msg,headers,newurl):return None
def download_artifact(meta,path):
    # Never forward the GitHub credential to a signed artifact-storage redirect.
    token=os.environ.get("GITHUB_TOKEN") or os.environ.get("GH_TOKEN")
    require(token,"Artifact custody requires a read-only Actions token")
    request=urllib.request.Request(meta["archive_download_url"],
        headers={"Accept":"application/vnd.github+json","User-Agent":"CYD-WANDERER-lineage-audit","Authorization":"Bearer "+token})
    opener=urllib.request.build_opener(NoRedirect)
    try:response=opener.open(request,timeout=60)
    except urllib.error.HTTPError as error:
        require(error.code in (301,302,303,307,308),"Artifact download was rejected: HTTP "+str(error.code))
        location=error.headers.get("Location","")
        require(location.startswith("https://"),"Expected HTTPS signed artifact URL")
        response=urllib.request.urlopen(urllib.request.Request(location,
                     headers={"User-Agent":"CYD-WANDERER-lineage-audit"}),timeout=60)
    count=0;digest=hashlib.sha256()
    with response,path.open("xb") as destination:
        while True:
            block=response.read(1024*1024)
            if not block:break
            count+=len(block);require(count<=32*1024*1024,"Predecessor artifact exceeds its known bound")
            digest.update(block);destination.write(block)
    require(count==meta["size_in_bytes"] and digest.hexdigest()==OLD_ARTIFACT_SHA,"Downloaded001 Actions artifact digest/size changed")
    return {"file":path.name,"bytes":count,"sha256":digest.hexdigest()}
report={"format":1,"result":"NOT COMPLETED","started_utc":datetime.datetime.now(datetime.timezone.utc).isoformat(),
        "physical_operations":[],"donor_remote_writes":[],"commands":commands}
exit_code=1
try:
    candidate=git("rev-parse","HEAD").decode().strip()
    report["candidate"]={"commit":candidate,"tree":git("rev-parse","HEAD^{tree}").decode().strip()}
    report["runner_sha256"]=file_sha(Path(__file__))
    report["live_refs_start"]=live_refs()
    pins={PREDECESSOR:PREDECESSOR_TREE,DELIVERY:DELIVERY_TREE,PR1:PR1_TREE}
    intake=json.loads((ROOT/"evidence/intake/source-identities.json").read_text())
    pins[intake["base"]]=intake["base_tree"]
    for commit,tree in pins.items():
        ensure_commit(commit)
        require(git("rev-parse",commit+"^{tree}").decode().strip()==tree,"Pinned tree mismatch: "+commit)
    report["pinned_commits"]=pins
    authority=json.loads(git("show",PREDECESSOR+":experiments/voxel-tangents-001/evidence/intake/source-identities.json"))
    expected=authority["protected_base_files_sha256"]
    require(len(expected)==19 and expected==intake["protected_base_files_sha256"],"Protected baseline authority changed")
    baseline={}
    for path,digest in expected.items():
        actual=REPO/path
        require(actual.is_file() and not actual.is_symlink(),"Missing ordinary protected baseline file: "+path)
        require(file_sha(actual)==digest,"Protected working file changed: "+path)
        require(sha(git("show",candidate+":"+path))==digest,"Protected candidate Git file changed: "+path)
        require(sha(git("show",intake["base"]+":"+path))==digest,"Protected original-base file identity changed: "+path)
        baseline[path]=digest
    report["protected_baseline"]={"files":len(baseline),"sha256":baseline,"result":"PASS"}
    prefix="experiments/voxel-tangents-001/"
    original=inventory(PREDECESSOR,prefix);current=inventory(candidate,prefix)
    require(original==current,"Predecessor001 tracked blob/mode/inventory changed")
    for path,record in original.items():
        require((REPO/path).is_file() and not (REPO/path).is_symlink() and file_sha(REPO/path)==record["sha256"],
                "Predecessor001 working bytes changed: "+path)
    (out/"predecessor-001-files.json").write_text(json.dumps(original,indent=2)+"\n")
    changed=git("diff","--name-only",DELIVERY,PREDECESSOR,"--",prefix).decode().splitlines()
    production_changes=[p for p in changed if Path(p).suffix in (".cpp",".hpp",".h") or p.endswith("/platformio.ini")]
    require(not production_changes,"Delivered/evidence lineage changed compiled core source")
    report["predecessor"]={"evidence_commit":PREDECESSOR,"evidence_tree":PREDECESSOR_TREE,
        "delivered_commit":DELIVERY,"delivered_tree":DELIVERY_TREE,"preserved_files":len(original),
        "preserved_bytes":sum(v["bytes"] for v in original.values()),"all_blob_modes_and_working_bytes_identical":True,
        "inventory_sha256":file_sha(out/"predecessor-001-files.json"),
        "delivery_to_evidence_changed_paths":changed,"rebuild_of001_performed":False}
    pr1={}
    for path,tree in PR1_DIRS.items():
        require(git("rev-parse",PR1+":"+path).decode().strip()==tree,"Pinned PR1 directory identity changed: "+path)
        entries=inventory(PR1,path+"/")
        require(path+"/README.md" in entries and any(name.endswith(".patch") for name in entries),"PR1 stage lacks original README/patch: "+path)
        pr1.update(entries)
    custody=out/"pr1-005-010-custody.tar"
    custody.write_bytes(git("archive","--format=tar",PR1,*PR1_DIRS))
    (out/"pr1-pinned-commit.txt").write_bytes(git("cat-file","commit",PR1))
    (out/"pr1-files.json").write_text(json.dumps(pr1,indent=2)+"\n")
    report["pr1_custody"]={"commit":PR1,"tree":PR1_TREE,"stage_subtrees":PR1_DIRS,"files":len(pr1),
        "archive":{"file":custody.name,"bytes":custody.stat().st_size,"sha256":file_sha(custody)},
        "inventory_sha256":file_sha(out/"pr1-files.json"),
        "scope":"Original005/006/007/008/010 files and binaries retained; historical COM evidence is not successor hardware qualification"}
    live=[]
    for number in (1,2):
        data=api("repos/"+REPOSITORY+"/pulls/"+str(number))
        live.append({"number":number,"state":data["state"],"head":data["head"]["sha"],"base":data["base"]["sha"],
                     "head_branch":data["head"]["ref"],"draft":data["draft"],"merged":data["merged"]})
    report["live_pull_requests"]=live
    live_main=report["live_refs_start"]["refs/heads/main"];ensure_commit(live_main)
    report["live_main"]={"commit":live_main,"tree":git("rev-parse",live_main+"^{tree}").decode().strip()}
    wander=api("repos/techrote/CYD-WANDER/git/commits/"+WANDER)
    require(wander["tree"]["sha"]==WANDER_TREE,"Read-only WANDER donor pin changed")
    report["wander_readonly_reference"]={"commit":WANDER,"tree":WANDER_TREE,"files_copied":0,"remote_writes":[]}

    with tempfile.TemporaryDirectory(prefix="expeditions-002-donor-") as temporary:
        donor=args.donor.resolve() if args.donor else Path(temporary)/"visions"
        if not args.donor:
            run(["git","init",str(donor)])
            git("remote","add","origin","https://github.com/techrote/CYD-VISI0NS.git",cwd=donor)
            git("remote","set-url","--push","origin","disabled://read-only-donor",cwd=donor)
            git("config","remote.origin.promisor","true",cwd=donor)
            git("config","remote.origin.partialclonefilter","blob:none",cwd=donor)
            git("fetch","--no-tags","--depth=1","--filter=blob:none","origin",VISIONS,cwd=donor)
            git("sparse-checkout","init","--cone",cwd=donor)
            git("sparse-checkout","set","include","src",cwd=donor)
            git("checkout","--detach",VISIONS,cwd=donor)
        require(git("rev-parse",VISIONS+"^{tree}",cwd=donor).decode().strip()==VISIONS_TREE,"VISI0NS source tree mismatch")
        tool=ROOT/"tools/qualify_baseline.py"
        require(tool.read_bytes()==git("show",PREDECESSOR+":experiments/voxel-tangents-001/tools/qualify_baseline.py"),
                "Original004 reproducer changed")
        command=[sys.executable,str(tool),"--donor",str(donor),"--output",str(out/"original-004"),"--compiler",args.compiler]
        run(command,cwd=ROOT)
        original004=json.loads((out/"original-004/receipt.json").read_text())
        require(original004["result"]=="PASS" and original004["donor_unchanged"],"Original004 or read-only donor witness failed")
        report["original004"]={"result":"PASS","donor_unchanged":True,"donor":original004["donor"],
            "receipt_sha256":file_sha(out/"original-004/receipt.json"),"executable_sha256":original004["executable_sha256"],
            "witness_log":(out/"original-004/witness.log").read_text().strip()}

    report["predecessor_archive_custody"]={"performed":False,"reason":"--preserve-predecessor-package was not requested"}
    if args.preserve_predecessor_package:
        meta=api("repos/"+REPOSITORY+"/actions/artifacts/"+str(OLD_ARTIFACT))
        require(meta["id"]==OLD_ARTIFACT and not meta["expired"] and
                meta["name"]=="voxel-packages-"+DELIVERY and meta["digest"]=="sha256:"+OLD_ARTIFACT_SHA and
                meta["workflow_run"]["head_sha"]==DELIVERY,"Preferred original001 artifact identity changed")
        folder=out/"predecessor-archives";folder.mkdir()
        outer=folder/"actions-16209490203-original001.zip"
        outer_record=download_artifact(meta,outer)
        inner=[]
        with zipfile.ZipFile(outer) as archive:
            require(archive.testzip() is None,"Original outer ZIP CRC failed")
            for name,(size,digest) in OLD_ZIPS.items():
                matches=[i for i in archive.infolist() if PurePosixPath(i.filename).name==name and not i.is_dir()]
                require(len(matches)==1 and matches[0].file_size==size,"Original inner ZIP missing/duplicated/size changed: "+name)
                data=archive.read(matches[0])
                require(len(data)==size and sha(data)==digest,"Original delivered ZIP bytes differ: "+name)
                path=folder/name;path.write_bytes(data);inner.append(path)
        verifier=REPO/"experiments/voxel-tangents-001/tools/verify_packages.py"
        command=[sys.executable,str(verifier),*map(str,inner),"--repo",str(REPO),
                 "--source-prefix","experiments/voxel-tangents-001","--extract-parent",str(folder/"extracted"),
                 "--report",str(folder/"verification.json")]
        verification_log=run(command,cwd=ROOT);(folder/"verification.log").write_bytes(verification_log)
        verification=json.loads((folder/"verification.json").read_text())
        require(verification["status"]=="PASS","Original source/image/archive verification failed")
        report["predecessor_archive_custody"]={"performed":True,"result":"PASS","artifact_id":OLD_ARTIFACT,
            "run_id":48146207444,"source_commit":DELIVERY,"source_tree":DELIVERY_TREE,"outer":outer_record,
            "inner":[{"file":p.name,"bytes":p.stat().st_size,"sha256":file_sha(p)} for p in inner],
            "strict_verifier_sha256":file_sha(verifier),"verification_sha256":file_sha(folder/"verification.json"),
            "firmware_executed":False,"serial_access":False}
    report["live_refs_end"]=live_refs()
    report["concurrent_ref_changes"]={name:{"start":value,"end":report["live_refs_end"].get(name)}
        for name,value in report["live_refs_start"].items() if report["live_refs_end"].get(name)!=value}
    # No assumption that another mission's live head must remain frozen.
    report["result"]="PASS";exit_code=0
except Exception as error:
    report["result"]="FAIL";report["error"]=str(error)
    if isinstance(error,subprocess.CalledProcessError):
        report["failed_command"]=list(map(str,error.cmd))
        report["failed_output"]=error.output.decode(errors="replace") if isinstance(error.output,bytes) else error.output
finally:
    report["finished_utc"]=datetime.datetime.now(datetime.timezone.utc).isoformat()
    report["commands"]=commands
    (out/"receipt.json").write_text(json.dumps(report,indent=2)+"\n")
    print("LINEAGE_AUDIT_RECEIPT "+json.dumps({k:report[k] for k in
        ("result","candidate","protected_baseline","predecessor","pr1_custody","live_refs_start","live_refs_end",
         "original004","predecessor_archive_custody","error") if k in report}))
raise SystemExit(exit_code)
