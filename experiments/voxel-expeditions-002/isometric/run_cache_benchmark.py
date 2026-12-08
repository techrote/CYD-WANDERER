#!/usr/bin/env python3
"""Reproduce the exact 120-byte row-range comparison; host computation only."""
from pathlib import Path
import argparse, csv, difflib, hashlib, io, json, os, platform, shlex, subprocess
ROOT=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument("--output",type=Path,default=ROOT/"build/mesa-cache")
parser.add_argument("--samples",type=int,default=32)
parser.add_argument("--cxx",default=os.environ.get("CXX","g++"))
args=parser.parse_args()
if args.samples<8:raise SystemExit("At least8 retained samples are required")
out=args.output.resolve()
if out.exists() and (not out.is_dir() or any(out.iterdir())):
    raise SystemExit("Output must be empty; preserve previous comparison evidence")
out.mkdir(parents=True,exist_ok=True)
def git_identity():
    return {key:subprocess.check_output(["git","rev-parse",value],cwd=ROOT,text=True).strip()
            for key,value in (("commit","HEAD"),("tree","HEAD^{tree}"))}
initial_git=git_identity()
baseline=out/"baseline"
(baseline/"isometric").mkdir(parents=True,exist_ok=True)
(baseline/"common").mkdir(parents=True,exist_ok=True)
paths=["isometric/isometric.hpp","isometric/isometric.cpp","isometric/fixture.hpp",
       "isometric/expedition_fixture.hpp","isometric/benchmark_cache.cpp","common/contracts.hpp"]
def digests(base):return {p:hashlib.sha256((base/p).read_bytes()).hexdigest() for p in paths}
before_sources=digests(ROOT)
runner_hash=hashlib.sha256(Path(__file__).read_bytes()).hexdigest()
for name in paths:
    text=(ROOT/name).read_text()
    if name.endswith("isometric.hpp"):
        old="  struct RowRange { uint16_t begin=WorldSize*WorldSize,end=0; };\n  RowRange rowRanges_[Height/8]{}; // 120 bytes; conservative 8-row paint-index bounds\n"
        if text.count(old)!=1:raise RuntimeError("Missing unique row-range header")
        text=text.replace(old,"")
    if name.endswith("isometric.cpp"):
        old="  for(auto& range:rowRanges_)range=RowRange{};\n"
        if text.count(old)!=1:raise RuntimeError("Missing unique row-range init")
        text=text.replace(old,"")
        a=text.index("    const uint16_t index=tileCount_;")
        b=text.index("    work_.faces",a)
        text=text[:a]+"    tiles_[tileCount_++]=tile;\n"+text[b:]
        old="    const RowRange range=rowRanges_[y/8];\n    for(unsigned i=range.begin;i<range.end;++i) {"
        if text.count(old)!=1:raise RuntimeError("Missing unique row-range loop")
        text=text.replace(old,"    for(unsigned i=0;i<tileCount_;++i) {")
    (baseline/name).write_text(text)
cxx=shlex.split(args.cxx)
flags=["-std=c++17","-O2","-fno-fast-math","-ffp-contract=off"]
commands=[]
for label,base in [("before",baseline),("after",ROOT)]:
    command=cxx+flags+[str(base/"isometric/isometric.cpp"),str(base/"isometric/benchmark_cache.cpp"),"-o",str(out/label)]
    commands.append(command)
    with (out/(label+"-compile.log")).open("w") as log:
        log.write("Command: "+shlex.join(command)+"\n");log.flush()
        subprocess.run(command,check=True,stdout=log,stderr=subprocess.STDOUT)
order=["before","after","after","before","after","before","before","after"]
rows=[]
for run,mode in enumerate(order):
    command=[str(out/mode),str(args.samples)];commands.append(command)
    executed=subprocess.run(command,text=True,capture_output=True,check=False)
    (out/f"run-{run:02d}-{mode}.csv").write_text(executed.stdout)
    (out/f"run-{run:02d}-{mode}.log").write_text(
        "Command: "+shlex.join(command)+"\nReturn code: "+str(executed.returncode)+"\n"+executed.stderr)
    executed.check_returncode()
    for row in csv.DictReader(io.StringIO(executed.stdout)):rows.append({"run":run,"variant":mode,**row})
with (out/"frame-samples.csv").open("w",newline="") as f:
    writer=csv.DictWriter(f,rows[0].keys());writer.writeheader();writer.writerows(rows)
def quant(values,p):
    values=sorted(values);return values[min(len(values)-1,int((len(values)-1)*p+.5))]
summary=[]
for scene in range(4):
    for pose in range(3):
        selected=[r for r in rows if int(r["scene"])==scene and int(r["pose"])==pose]
        if len({r["hash"] for r in selected})!=1:raise RuntimeError("Changed RGB565 pixels")
        item={"scene":scene,"pose":pose,"exact_rgb565_fnv32":selected[0]["hash"]}
        for mode in ("before","after"):
            values=[r for r in selected if r["variant"]==mode]
            phases={phase:[float(r[phase+"_us"]) for r in values] for phase in ("prepare","raster")}
            phases["total"]=[a+b for a,b in zip(phases["prepare"],phases["raster"])]
            item[mode]={"samples":len(values),"storage_bytes":int(values[0]["storage"]),
                        **{phase:{"p50_us":quant(v,.5),"p95_us":quant(v,.95),"p99_us":quant(v,.99)} for phase,v in phases.items()}}
        item["median_ratio_before_over_after"]=item["before"]["total"]["p50_us"]/item["after"]["total"]["p50_us"]
        summary.append(item)
patch=""
for name in ("isometric.hpp","isometric.cpp"):
    a=(baseline/"isometric"/name).read_text().splitlines(True);b=(ROOT/"isometric"/name).read_text().splitlines(True)
    patch+="".join(difflib.unified_diff(a,b,fromfile="before/"+name,tofile="after/"+name))
(out/"optimization.patch").write_text(patch)
cpu=platform.processor()
if Path("/proc/cpuinfo").exists():
    cpu=next((line.split(":",1)[1].strip() for line in Path("/proc/cpuinfo").read_text().splitlines() if line.startswith("model name")),cpu)
report={"format":1,"result":"PASS","sources_unchanged":True,"physical_operations":[],
        "scope":"Host computation only, no LCD/DMA/device FPS","cpu":cpu,"platform":platform.platform(),
        "compiler":subprocess.check_output(cxx+["--version"],text=True).splitlines()[0],
        "commit":initial_git["commit"],"tree":initial_git["tree"],
        "flags":flags,"commands":commands,"runner_sha256":runner_hash,"source_inputs":{"before":digests(baseline),"after":before_sources},
        "source_relation":"before reconstructed by removing only the retained120-byte row-range patch; both binaries compiled afresh",
        "sample_order":order,"warmup_frames_per_pose_per_process":8,"retained_frames_per_pose_per_process":args.samples,
        "scene_count":4,"poses_per_scene":3,"seed":103,"alpha":.5,"pixels":[320,240],
        "hash_scope":"full actual RGB565 frame after timers, exact all matched poses",
        "timing_scope":"prepare and240 full-width rows; excludes tick/hash/process launch/file IO/LCD/pacing",
        "raw_records":len(rows),"results":summary}
report["outputs"]={
    p.relative_to(out).as_posix():{"sha256":hashlib.sha256(p.read_bytes()).hexdigest(),"bytes":p.stat().st_size}
    for p in sorted(out.rglob("*")) if p.is_file() and p!=out/"benchmark.json"}
if (digests(ROOT)!=before_sources or
        hashlib.sha256(Path(__file__).read_bytes()).hexdigest()!=runner_hash or git_identity()!=initial_git):
    raise RuntimeError("Source or Git identity changed during benchmark; raw evidence retained")
(out/"benchmark.json").write_text(json.dumps(report,indent=2)+"\n")
print(json.dumps({"result":"PASS","raw_records":len(rows),"exact_poses":len(summary),"report":str(out/"benchmark.json")}))

print("MESA_CACHE_RECEIPT "+json.dumps({"commit":report["commit"],"cpu":cpu,"compiler":report["compiler"],"runner_sha256":runner_hash,"raw_records":len(rows),"results":summary,"scope":report["scope"]}))
