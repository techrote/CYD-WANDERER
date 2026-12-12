#!/usr/bin/env python3
"""Balanced three-arm full-population timing on one CPU and frozen source."""
import argparse
import csv
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import platform
import statistics
import subprocess
import sys
import time
import run as lab

PROFILE_SOURCE="ef91b4449745d3366a6ba6ab213474d2aff6b970"
PREFIX_SOURCE="657a3ad390a6bc6463f3f8cbefd3db369e7b24c4"
# Explicit frozen definitions; later experiments cannot alter this campaign.
PROFILES={
 "crystal":("CAVERN_LAB_NATIVE_U_TABLE,CAVERN_LAB_AXIS_SHADE,CAVERN_LAB_CORNER_STRIDE,CAVERN_LAB_SHARED_Y,CAVERN_LAB_FAST_Y",
            "CAVERN_LAB_NATIVE_U_TABLE,CAVERN_LAB_AXIS_SHADE,CAVERN_LAB_CORNER_STRIDE"),
 "atlas":("CAVERN_LAB_MIXED_DDA,CAVERN_LAB_AXIS_SHADE,CAVERN_LAB_CORNER_STRIDE,CAVERN_LAB_SHARED_Y,CAVERN_LAB_FAST_Y",
          "CAVERN_LAB_MIXED_DDA,CAVERN_LAB_AXIS_SHADE,CAVERN_LAB_CORNER_STRIDE,CAVERN_LAB_SHARED_Y,CAVERN_LAB_FAST_Y,CAVERN_LAB_NATIVE_U_TABLE"),
 "nightwood":("CAVERN_LAB_NATIVE_U_TABLE,CAVERN_LAB_MATERIAL_LUT,CAVERN_LAB_CORNER_STRIDE",
              "CAVERN_LAB_NATIVE_U_TABLE,CAVERN_LAB_MATERIAL_LUT,CAVERN_LAB_CORNER_STRIDE,CAVERN_LAB_AXIS_SHADE")}
IDENTITY=("case","name","scene","fixture","geometry","range","hud","ticks","state","scene_hash","save_hash",
          "rgb_hash","samples","services","logical_steps","max_steps","shape_checks","x","feet","z","heading","pitch","speed")
# Each of the six permutations exactly once; balance order and positions.
ORDERS=("ABC","BCA","CAB","CBA","ACB","BAC")
FIELDS=("projection_us","conversion_us","host_service_gap_us","setup_us")
def percentile(a,p):
    a=sorted(a);return a[int((len(a)-1)*p)]
def stats(a):
    return {"p50":statistics.median(a),"p95":percentile(a,.95),"p99":percentile(a,.99),"max":max(a)}
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--scene",choices=PROFILES,required=True)
    p.add_argument("--out",type=Path,required=True)
    a=p.parse_args();out=a.out.resolve();out.mkdir(parents=True,exist_ok=False)
    refs={"A":PREFIX_SOURCE,"B":PROFILE_SOURCE,"C":PROFILE_SOURCE}
    inputs={}
    for ref in set(refs.values()):
        inputs[ref]=lab.stage(ref,out/ref)
    flags=["-D"+x+"=1" for x in lab.SCENES[a.scene]]+["-DCAVERN_EMPTY_BRICKS=1"]
    extra={"A":[],"B":["-D"+x+"=1" for x in PROFILES[a.scene][0].split(",")],"C":["-D"+x+"=1" for x in PROFILES[a.scene][1].split(",")]}
    cpu=min(os.sched_getaffinity(0))
    cpuinfo=Path("/proc/cpuinfo").read_text()
    receipt={"host_only":True,"physical_run":False,"scene":a.scene,"arms":{"A":"historical prefix","B":"original combined","C":"one-factor ablation"},
             "source_commits":refs,"source_trees":{ref:lab.git("rev-parse",ref+"^{tree}").decode().strip() for ref in set(refs.values())},
             "runner_commit":lab.git("rev-parse","HEAD").decode().strip(),"inputs":inputs,"cpu":cpu,"cpu_model":next((l for l in cpuinfo.splitlines() if l.startswith("model name")),"unknown"),
             "platform":platform.platform(),"compiler":subprocess.check_output(["g++","--version"],text=True),"order":ORDERS,
             "warmups_per_invocation":2,"measurements_per_invocation":2,"builds":{}}
    for tag in "ABC":
        receipt["builds"][tag]=lab.build(out/refs[tag],tag,flags+extra[tag],out,"g++")
    (out/"receipt.json").write_text(json.dumps(receipt,indent=2)+"\n")
    for tag in "BC":
        lab.run([sys.executable,lab.ROOT/lab.LAB/"tools/compare_streams.py","--reference",out/"A","--candidate",out/tag,"--output",out/("equality-"+tag),"--timeout","900"])
        eq=json.loads((out/("equality-"+tag)/"comparison.json").read_text())
        if not eq["exact_equal"] or eq["frames"]!=lab.CASES[a.scene]:raise RuntimeError("Missing full parity")
    for kind in ("pixel","hit"):
        lab.run([sys.executable,lab.ROOT/lab.LAB/"tools/compare_streams.py","--reference",out/"A","--candidate",out/"C","--output",out/("negative-"+kind),"--smoke","--negative",kind])
    paired=[];raw=[];invocations=[]
    for case in range(lab.CASES[a.scene]):
        values={tag:[] for tag in "ABC"};identity=None
        # Rotate permutation order per pose while preserving exactly balanced
        # position occupancy. All three arms on one CPU within the same block.
        orders=ORDERS[case%6:]+ORDERS[:case%6]
        for order,seq in enumerate(orders):
            for position,tag in enumerate(seq):
                dest=out/"scratch"
                started=time.perf_counter()
                lab.run(["taskset","-c",str(cpu),out/tag,"--out",dest,"--case",str(case),"--repeats","2","--warmup","2"],stdout=subprocess.DEVNULL)
                invocations.append({"case":case,"order":order,"position":position,"arm":tag,"wall_seconds":time.perf_counter()-started})
                rows=list(csv.DictReader((dest/"frames.csv").open()))
                if len(rows)!=2:raise RuntimeError("Missing measurements")
                for row in rows:
                    observed=tuple(row[k] for k in IDENTITY)
                    if identity is None:identity=observed
                    if observed!=identity:raise RuntimeError("Mismatch within timing block "+str(case))
                    row.update(arm=tag,order=order,position=position)
                    raw.append(row);values[tag].append(float(row["projection_us"]))
        med={tag:statistics.median(v) for tag,v in values.items()}
        paired.append({"case":case,"name":rows[0]["name"],"A_us":med["A"],"B_us":med["B"],"C_us":med["C"],
                       "B_over_A":med["B"]/med["A"],"C_over_A":med["C"]/med["A"],"C_over_B":med["C"]/med["B"]})
        if case%32==0:print("finished three-arm pose",case,flush=True)
    for name,rows in (("raw.csv",raw),("paired.csv",paired),("invocations.csv",invocations)):
        with (out/name).open("w") as f:
            w=csv.DictWriter(f,fieldnames=list(rows[0]));w.writeheader();w.writerows(rows)
    ratios={}
    for label in ("B_over_A","C_over_A","C_over_B"):
        vs=[row[label] for row in paired]
        ratios[label]={"median":statistics.median(vs),"p95":percentile(vs,.95),"worst":max(vs),"slower_cases":sum(x>1 for x in vs)}
    arms={}
    for tag in "ABC":
        subset=[row for row in raw if row["arm"]==tag]
        arms[tag]={field:stats([float(x[field]) for x in subset]) for field in FIELDS}
        arms[tag]["projection_plus_conversion_us"]=stats([float(x["projection_us"])+float(x["conversion_us"]) for x in subset])
    g=ratios["C_over_B"]
    selection="C" if g["median"]<=.99 and g["p95"]<=1.05 and g["worst"]<=1.10 else "B"
    summary={"host_only":True,"physical_run":False,"scene":a.scene,"full_cases":len(paired),"raw_samples":len(raw),"raw_samples_per_arm_pose":12,
             "ratios":ratios,"arms":arms,"exact_identity_checked":True,"timing_only_preference":selection,
             "selection_note":"C only if median C/B <=0.99, p95 <=1.05, worst <=1.10. Separate native/worker/mode/target qualification remains required.",
             "limits":"Host projection and conversion only; no physical panel cadence. Ratios use the same pose and CPU, not arithmetic across independent runners."}
    (out/"summary.json").write_text(json.dumps(summary,indent=2)+"\n")
    print(json.dumps(summary))
if __name__=="__main__":main()
