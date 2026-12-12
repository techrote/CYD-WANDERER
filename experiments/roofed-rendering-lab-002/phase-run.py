#!/usr/bin/env python3
"""Matched whole-batch host attribution: no per-event timer, no board activity."""
import argparse
import csv
import hashlib
import json
import os
from pathlib import Path
import platform
import statistics
import subprocess

ROOT=Path(__file__).resolve().parents[2]
PROJECT=ROOT/"experiments/voxel-frontiers-003"
LAB=ROOT/"experiments/roofed-rendering-lab-002"
SCENES={"crystal":["CAVERN_NIGHT_FOREST","CAVERN_NIGHTWOOD_LONG","CAVERN_SHAPE_LAB","CAVERN_CRYSTAL_RUN"],
        "atlas":[],"nightwood":["CAVERN_NIGHT_FOREST","CAVERN_NIGHTWOOD_LONG"]}
# Existing smoke selector: choose distinct initial/last view, geometry, pitch,
# stacked fixture and moving route. These are not all full-population timings.
CASES={"crystal":[0,2,4,6,8,10,12,15],"atlas":[0,2,4,5,6,8,10,11],"nightwood":[0,2,4,5,6,8,10,11]}
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def git(*args):return subprocess.check_output(["git",*args],cwd=ROOT,text=True).strip()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--scene",choices=SCENES,required=True);p.add_argument("--out",type=Path,required=True)
    a=p.parse_args();out=a.out.resolve();out.mkdir(parents=True,exist_ok=False)
    cpu=min(os.sched_getaffinity(0))
    flags=["g++","-O2","-std=c++17","-fno-fast-math","-ffp-contract=off","-fno-access-control","-DCAVERN_LAB_NATIVE=1","-DCAVERN_SCALAR_DDA=1",*["-D"+x+"=1" for x in SCENES[a.scene]],"-I"+str(PROJECT),"-I"+str(PROJECT/"vendor/visions/include")]
    arms={"scalar":[],"prefix":["CAVERN_EMPTY_BRICKS"],"axis":["CAVERN_EMPTY_BRICKS","CAVERN_LAB_AXIS_SHADE"],
          "stride":["CAVERN_EMPTY_BRICKS","CAVERN_LAB_CORNER_STRIDE"]}
    if a.scene!="atlas":arms["material"]=["CAVERN_EMPTY_BRICKS","CAVERN_LAB_MATERIAL_LUT"]
    definitions={**arms,"trace-scalar":["CAVERN_LAB_HOST_TRACE"],"trace-prefix":["CAVERN_EMPTY_BRICKS","CAVERN_LAB_HOST_TRACE"]}
    receipt={"host_only":True,"physical_run":False,"commit":git("rev-parse","HEAD"),"tree":git("rev-parse","HEAD^{tree}"),"dirty":git("status","--porcelain","--untracked-files=no"),
             "scene":a.scene,"cpu":cpu,"compiler":subprocess.check_output(["g++","--version"],text=True),"platform":platform.platform(),"builds":{},"traces":[]}
    receipt["source_hashes"]={str(f.relative_to(ROOT)):sha(f) for folder in (PROJECT/"cavern",PROJECT/"common",PROJECT/"vendor/visions/include",ROOT/"experiments/roofed-rendering-lab-001/shared") for f in sorted(folder.rglob("*")) if f.suffix in (".cpp",".hpp",".h",".inc") and f.is_file()}
    receipt["source_hashes"][str((LAB/"phase-kernel.cpp").relative_to(ROOT))]=sha(LAB/"phase-kernel.cpp")
    for name,defs in definitions.items():
        cmd=[*flags,*["-D"+d+"=1" for d in defs],str(PROJECT/"cavern/cavern.cpp"),str(LAB/"phase-kernel.cpp"),"-o",str(out/name)]
        with (out/(name+"-build.log")).open("w") as f:subprocess.run(cmd,check=True,stdout=f,stderr=subprocess.STDOUT)
        receipt["builds"][name]={"command":cmd,"sha256":sha(out/name)}
    (out/"receipt.json").write_text(json.dumps(receipt,indent=2)+"\n")
    def execute(name,case,trace,outdir):
        cmd=["taskset","-c",str(cpu),str(out/name),"--case",str(case),"--out",str(outdir),"--trace-dir",str(trace)]
        completed=subprocess.run(cmd,check=True,capture_output=True,text=True,timeout=120)
        return json.loads(completed.stdout.strip().splitlines()[-1])
    raw=[]
    for case in CASES[a.scene]:
        # The exact access sequence is captured before timing in a distinct
        # trace-instrumented binary. It is never timed as traversal.
        for arm in ("scalar","prefix"):
            trace=out/"traces"/arm
            record=execute("trace-"+arm,case,trace,out/"trace-scratch")
            path=trace/("case-%d.u32"%case)
            receipt["traces"].append({**record,"arm":arm,"sha256":sha(path),"bytes":path.stat().st_size})
        for candidate in [k for k in arms if k!="prefix"]:
            control="prefix"
            for order,tag in enumerate("ABBABAAB"):
                name=control if tag=="A" else candidate
                trace=out/"traces"/("scalar" if name=="scalar" else "prefix")
                result=execute(name,case,trace,out/"scratch")
                with (out/"scratch/phase.csv").open() as f:rows=list(csv.DictReader(f))
                if len(rows)!=18:raise RuntimeError("missing measured phase rows")
                for row in rows:
                    row.update(candidate=candidate,tag=tag,order=order,arm=name)
                    raw.append(row)
    with (out/"raw.csv").open("w") as f:
        w=csv.DictWriter(f,fieldnames=list(raw[0]));w.writeheader();w.writerows(raw)
    (out/"receipt.json").write_text(json.dumps(receipt,indent=2)+"\n")
    paired=[]
    for case in CASES[a.scene]:
        for candidate in [k for k in arms if k!="prefix"]:
            for phase in sorted({r["phase"] for r in raw}):
                groups={tag:[int(r["elapsed_ns"]) for r in raw if int(r["case"])==case and r["candidate"]==candidate and r["phase"]==phase and r["tag"]==tag] for tag in "AB"}
                pa,pb=statistics.median(groups["A"]),statistics.median(groups["B"])
                paired.append({"case":case,"candidate":candidate,"phase":phase,"prefix_median_ns":pa,"other_median_ns":pb,"ratio":pb/pa})
    with (out/"paired.csv").open("w") as f:
        w=csv.DictWriter(f,fieldnames=list(paired[0]));w.writeheader();w.writerows(paired)
    summary={}
    for candidate in [k for k in arms if k!="prefix"]:
        summary[candidate]={}
        for phase in sorted({r["phase"] for r in raw}):
            ratios=[p["ratio"] for p in paired if p["candidate"]==candidate and p["phase"]==phase]
            summary[candidate][phase]={"median_ratio":statistics.median(ratios),"worst_ratio":max(ratios),"slower_cases":sum(x>1 for x in ratios)}
    result={"host_only":True,"scene":a.scene,"cases":len(CASES[a.scene]),"raw_samples":len(raw),"ratios_other_over_prefix":summary,
            "limits":"Batch memory writes and trace replay change cache and fusion. Traversal includes reciprocal setup. These phases are not additive; they are independent elapsed kernels, not ESP32 cycle percentages."}
    (out/"summary.json").write_text(json.dumps(result,indent=2)+"\n")
    # The trace is reproducible from the pinned source and case. Keep the
    # raw sequences in the hosted artifact as well as their hashes.
    print(json.dumps(result))
if __name__=="__main__":main()
