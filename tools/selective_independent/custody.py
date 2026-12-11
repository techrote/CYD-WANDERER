#!/usr/bin/env python3
"""Independent byte custody, target ELF audit and offline evaluator readback.
Only existing CYD-WANDERER artifacts are read. No flash or device APIs are used.
"""
from pathlib import Path
import argparse, hashlib, json, re, shutil, struct, subprocess, zipfile

REPO = "techrote/CYD-WANDERER"
ARTIFACTS = [
    ("tangents", 16209490203, 48146207444, "36a4d19c2451d43b0931d10d0e0d094b647137adb38e5d10c5e6b5e93dc2f3d9"),
    ("expeditions", 16230625471, 48186818200, "1b015a4c3798ddb0bba333bfac741122604c6400a1b1db82b9aef9931f4c3249"),
    ("native012", 16471579701, 48683779544, "1b8204c43a453fb1ec0c0c37e8003d93e0dca53e3985550688dd93f80b67257b"),
    ("roofed006", 16476059547, 48692383645, "ac960e019764f713c9bb358f7cf52195db83b8fc1af94780ed6f3d58b58fcd1d"),
]
def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def command(args, *, stdout=None):
    try:
        return subprocess.run(list(map(str,args)), check=True, text=stdout is None,
                              stdout=stdout, capture_output=stdout is None)
    except subprocess.CalledProcessError as error:
        if error.stdout: print(error.stdout)
        if error.stderr: print(error.stderr)
        raise

def extract(archive, destination):
    destination.mkdir(parents=True, exist_ok=False)
    with zipfile.ZipFile(archive) as z:
        total = sum(i.file_size for i in z.infolist())
        if total > 1024**3:
            raise RuntimeError("Unexpected archive expansion")
        for i in z.infolist():
            p = (destination / i.filename).resolve()
            if not p.is_relative_to(destination.resolve()):
                raise RuntimeError("Archive traversal")
        z.extractall(destination)

def sections(path):
    data = path.read_bytes()
    assert data[:6] == b"\x7fELF\x01\x01", "Not ELF32 little endian"
    h = struct.unpack_from("<16sHHIIIIIHHHHHH", data)
    assert h[2] == 94, "Not Xtensa"
    start,stride,count,names = h[6],h[11],h[12],h[13]
    assert stride == 40
    raw = [struct.unpack_from("<10I",data,start+i*stride) for i in range(count)]
    table = data[raw[names][4]:raw[names][4]+raw[names][5]]
    result = {}
    for s in raw:
        name = table[s[0]:table.find(b"\0",s[0])].decode()
        if s[2]&2:
            result[name]={"bytes":s[5],"address":s[3],"flags":s[2]}
    return result

def inspect_native(root, out):
    packages = list(root.rglob("SOURCE-RECEIPT.json"))
    package = next(p.parent for p in packages if p.parent.name == "WANDERER-012")
    app,elf = package/"firmware/firmware.bin",package/"firmware/firmware.elf"
    assert sha(app) == "229a1de5a70f83d7b12e0f045c1624d7a4af0ae32fd0983a26216543e0a7bec1"
    assert sha(elf) == "4117e4ec0cc7e9df8203d369d94331d14ee8dd9d3b71d114ebdcfedb3c938781"
    assert app.read_bytes()[0xb0:0xd0].hex() == sha(elf)
    sec = sections(elf)
    static_dram = sum(sec.get(x,{}).get("bytes",0) for x in (".dram0.data",".dram0.bss",".noinit"))
    assert static_dram == 40836
    names = command(["nm","-C","-S","--defined-only",elf]).stdout
    (out/"native012-symbols.txt").write_text(names)
    other_targets = [s for s in names.splitlines() if re.search(r"tangents::|Cavern|roofed.*[Pp]rof|Coherent",s)]
    retained_effects = [s for s in names.splitlines()
                       if "visions::kernel_scenes::" in s
                       and re.search(r"Plasma|Spectral|Warp",s)
                       and re.search(r"\s[TtWwVv]\s",s)]
    assert not other_targets, "Native unexpectedly links Roofed/Frontiers research"
    assert any("makePlasma" in s for s in retained_effects)
    result = {
        "target":"historical native012", "app_sha256":sha(app), "elf_sha256":sha(elf),
        "app_bytes":app.stat().st_size, "app_partition_bytes":3145728,
        "static_dram_bytes":static_dram, "allocated_sections":sec,
        "other_family_symbols":other_targets, "retained_effect_symbols":retained_effects,
        "family_boundary":"PASS: no Frontiers/Roofed symbols in actual symbol table",
        "strict_unrelated_renderer_exclusion":"HOLD: original Plasma/Spectral/Warp remain linked",
        "reachability":"Ordinary travel UI has four routes; wider console reachability not asserted",
        "physical":"PHYSICAL NOT RUN"
    }
    (out/"native012-isolation.json").write_text(json.dumps(result,indent=2)+"\n")
    browser = out/"native012-evaluator"
    shutil.copytree(package/"source/browser",browser)
    shutil.copytree(package/"browser",browser,dirs_exist_ok=True)
    return browser

def main():
    p=argparse.ArgumentParser();p.add_argument("--output",type=Path,default=Path("build/selective-custody"))
    p.add_argument("--browser",choices=["none","firefox","chromium","both"],default="both")
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    results=[];native_browser=None
    for label,artifact_id,run_id,expected in ARTIFACTS:
        record={"label":label,"artifact_id":artifact_id,"run_id":run_id,"outer_sha256_expected":expected}
        metadata=json.loads(command(["gh","api",f"repos/{REPO}/actions/artifacts/{artifact_id}"]).stdout)
        record["metadata"]=metadata
        archive=out/(label+"-outer.zip")
        with archive.open("wb") as f:
            command(["gh","api",f"repos/{REPO}/actions/artifacts/{artifact_id}/zip"],stdout=f)
        record["outer_sha256"]=sha(archive)
        assert record["outer_sha256"]==expected, label+" archive bytes changed"
        if metadata.get("digest"):
            assert metadata["digest"]=="sha256:"+expected
        assert metadata["workflow_run"]["id"]==run_id
        root=out/label
        extract(archive,root)
        inventories=[];expanded=[]
        # Each nested package stays separate. Nothing replaces a historical file.
        pending=list(root.rglob("*.zip"))
        for depth in range(3):
            if not pending:break
            following=[]
            for z in pending:
                target=z.parent/(z.name+".readback")
                extract(z,target)
                expanded.append({"path":str(z.relative_to(root)),"bytes":z.stat().st_size,"sha256":sha(z)})
                following.extend(target.rglob("*.zip"))
            pending=following
        assert not pending, "Unexpected nested archive depth"
        for sums in sorted(root.rglob("SHA256SUMS.txt")):
            count=0
            for line in sums.read_text().splitlines():
                if not line.strip():continue
                m=re.fullmatch(r"([0-9a-fA-F]{64})[ \t]+[* ]?(.+)",line)
                assert m, "Malformed hash line"
                item=(sums.parent/m[2]).resolve()
                assert item.is_relative_to(sums.parent.resolve()) and item.is_file(),m[2]
                assert sha(item)==m[1].lower(), str(item)+" bytes disagree"
                count+=1
            assert count, "Empty checksum manifest"
            inventories.append({"path":str(sums.relative_to(root)),"files_verified":count,"sha256":sha(sums)})
        assert inventories, label+" has no verified SHA256 manifest"
        receipts=[]
        for rp in root.rglob("*.json"):
            if "receipt" not in rp.name.lower() and rp.name!="SOURCE.json":continue
            try:
                value=json.loads(rp.read_text())
            except (ValueError,UnicodeError):continue
            if not isinstance(value,dict):continue
            identity={k:value[k] for k in ("commit","tree","source_commit","source_tree","repository_commit","repository_tree","physical","physical_acceptance","target") if k in value}
            receipts.append({"path":str(rp.relative_to(root)),"sha256":sha(rp),"identity":identity})
        record.update(result="PASS",manifests=inventories,nested_archives=expanded,receipts=receipts)
        results.append(record)
        (out/"custody.json").write_text(json.dumps({"result":"IN_PROGRESS","artifacts":results,"physical":"PHYSICAL NOT RUN"},indent=2)+"\n")
        if label=="native012":native_browser=inspect_native(root,out)
    browsers=[]
    if a.browser!="none":
        for browser in (["firefox","chromium"] if a.browser=="both" else [a.browser]):
            target=out/("native012-"+browser)
            command(["python",native_browser/"qualify.py","--browser",browser,"--out",target])
            result=json.loads((target/"browser-result.json").read_text())
            assert result["status"]=="PASS" and not result["network_requests"] and not result["page_errors"]
            browsers.append(result)
    result={"result":"PASS","artifacts":results,"offline_browser_observations":browsers,
            "boundary":"WASM executes compiled C++ scene/input code and browser DOM. It does not emulate ESP32 CPU, SPI DMA, flash cache, resistive touch or RTOS contention.",
            "physical":"PHYSICAL NOT RUN","historical_packages_replaced":False}
    (out/"custody.json").write_text(json.dumps(result,indent=2)+"\n")
    print(json.dumps({"result":"PASS","artifacts":len(results),"browser_cases":{r["browser"]:len(r["cases"]) for r in browsers},
                      "strict_native_renderer_isolation":"HOLD","physical":"PHYSICAL NOT RUN"}))
if __name__=="__main__":main()

