#!/usr/bin/env python3
"""Source-pinned independent lab002 native comparison. No device operations."""
import argparse
import csv
import hashlib
import json
import os
from pathlib import Path
import platform
import statistics
import subprocess
import sys

ROOT=Path(__file__).resolve().parents[2]
PROJECT=Path("experiments/voxel-frontiers-003")
LAB=Path("experiments/roofed-rendering-lab-001")
PINS={"scalar":"ae5675796c3487be1a1ffaa837423f1087fa46f0",
      "prefix":"657a3ad390a6bc6463f3f8cbefd3db369e7b24c4"}
SCENES={"crystal":["CAVERN_NIGHT_FOREST","CAVERN_NIGHTWOOD_LONG","CAVERN_SHAPE_LAB","CAVERN_CRYSTAL_RUN"],
        "atlas":[],"nightwood":["CAVERN_NIGHT_FOREST","CAVERN_NIGHTWOOD_LONG"]}
VARIANTS={"u-table":("prefix","CAVERN_LAB_NATIVE_U_TABLE"),
          "xz-cache":("prefix","CAVERN_LAB_XZ_CACHE"),
          "cost-prefix":("prefix","CAVERN_LAB_COST"),
          "cost-scalar":("scalar","CAVERN_LAB_COST"),
          "shared-y":("prefix","CAVERN_LAB_SHARED_Y"),
          "grouped-prefix":("prefix","CAVERN_LAB_GROUPED_PREFIX"),
          "axis-shade":("prefix","CAVERN_LAB_AXIS_SHADE"),
          "material-lut":("prefix","CAVERN_LAB_MATERIAL_LUT"),
          "mixed-dda":("prefix","CAVERN_LAB_MIXED_DDA"),
          "combined-crystal-ablation":("prefix","CAVERN_LAB_NATIVE_U_TABLE,CAVERN_LAB_AXIS_SHADE,CAVERN_LAB_CORNER_STRIDE"),
          "combined-atlas-ablation":("prefix","CAVERN_LAB_MIXED_DDA,CAVERN_LAB_AXIS_SHADE,CAVERN_LAB_CORNER_STRIDE,CAVERN_LAB_SHARED_Y,CAVERN_LAB_FAST_Y,CAVERN_LAB_NATIVE_U_TABLE"),
          "combined-nightwood-ablation":("prefix","CAVERN_LAB_NATIVE_U_TABLE,CAVERN_LAB_MATERIAL_LUT,CAVERN_LAB_CORNER_STRIDE,CAVERN_LAB_AXIS_SHADE"),
          "bit-dda":("prefix","CAVERN_LAB_BIT_DDA"),
          "event-dda":("prefix","CAVERN_LAB_EVENT_DDA"),
          "fixed16":("prefix","CAVERN_LAB_FIXED_DDA=16"),
          "fixed20":("prefix","CAVERN_LAB_FIXED_DDA=20"),
          "binade-prefix":("prefix","CAVERN_LAB_BIN_PREFIX"),
          "fast-y":("prefix","CAVERN_LAB_SHARED_Y,CAVERN_LAB_FAST_Y"),
          "row-base":("prefix","CAVERN_LAB_ROW_BASE"),
          "corner-stride":("prefix","CAVERN_LAB_CORNER_STRIDE"),
          "fog-shortcut":("prefix","CAVERN_LAB_FOG_SHORTCUT"),
          "fade-bypass":("prefix","CAVERN_LAB_FADE_BYPASS"),
          "combined-crystal":("prefix","CAVERN_LAB_NATIVE_U_TABLE,CAVERN_LAB_AXIS_SHADE,CAVERN_LAB_CORNER_STRIDE,CAVERN_LAB_SHARED_Y,CAVERN_LAB_FAST_Y"),
          "combined-atlas":("prefix","CAVERN_LAB_MIXED_DDA,CAVERN_LAB_AXIS_SHADE,CAVERN_LAB_CORNER_STRIDE,CAVERN_LAB_SHARED_Y,CAVERN_LAB_FAST_Y"),
          "combined-nightwood":("prefix","CAVERN_LAB_NATIVE_U_TABLE,CAVERN_LAB_MATERIAL_LUT,CAVERN_LAB_CORNER_STRIDE"),
          "recip8":("prefix","CAVERN_LAB_GUARDED_RECIP=8"),
          "recip11":("prefix","CAVERN_LAB_GUARDED_RECIP=11"),
          "u-products":("prefix","CAVERN_LAB_U_PRODUCTS"),
          **{"lean-"+str(i):("prefix","CAVERN_LAB_LEAN_COST="+str(i)) for i in range(8)}}
CASES={"crystal":812,"atlas":284,"nightwood":260}

def git(*args):
    return subprocess.check_output(["git",*args],cwd=ROOT)
def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()
def run(cmd, **kwargs):
    subprocess.run([str(x) for x in cmd],check=True,**kwargs)

def stage(ref, dest):
    """Materialize actual pinned control, never merely rebuild with today's flags."""
    prefixes=[PROJECT/"cavern",PROJECT/"common",PROJECT/"vendor/visions/include",LAB/"shared"]
    names=git("ls-tree","-r","--name-only",ref,"--",*[str(p) for p in prefixes]).decode().splitlines()
    inventory={}
    for name in names:
        path=Path(name)
        if path.suffix not in (".cpp",".hpp",".h",".inc"):continue
        target=dest/path
        target.parent.mkdir(parents=True,exist_ok=True)
        target.write_bytes(git("show",ref+":"+name))
        inventory[name]=sha(target)
    for needed in (PROJECT/"cavern/cavern.cpp",PROJECT/"cavern/cavern.hpp",LAB/"shared/witness.cpp",LAB/"shared/workloads.hpp"):
        if str(needed) not in inventory:raise RuntimeError("Pinned input missing: "+str(needed))
    return inventory

def build(source, label, flags, out, cxx):
    cmd=[cxx,"-O2","-std=c++17","-fno-fast-math","-ffp-contract=off","-fno-access-control",
         "-DCAVERN_LAB_NATIVE=1","-DCAVERN_SCALAR_DDA=1",*flags,
         "-I"+str(source/PROJECT),"-I"+str(source/PROJECT/"vendor/visions/include"),
         source/PROJECT/"cavern/cavern.cpp",source/LAB/"shared/witness.cpp","-o",out/label]
    with (out/(label+"-build.log")).open("w") as log:
        run(cmd,cwd=out,stdout=log,stderr=subprocess.STDOUT)
    return {"command":[str(x) for x in cmd],"sha256":sha(out/label),"bytes":(out/label).stat().st_size}

def build_check(name, source, flags, out, cxx, source_file, extra=()):
    cmd=[cxx,"-O2","-std=c++17","-fno-fast-math","-ffp-contract=off","-fno-access-control",
         "-DCAVERN_LAB_NATIVE=1","-DCAVERN_SCALAR_DDA=1",*flags,*extra,
         "-I"+str(source/PROJECT),"-I"+str(source/PROJECT/"vendor/visions/include"),
         source/PROJECT/"cavern/cavern.cpp",source/source_file,"-o",out/name]
    with (out/(name+"-build.log")).open("w") as log:
        run(cmd,cwd=out,stdout=log,stderr=subprocess.STDOUT)
    with (out/(name+".json")).open("w") as log:
        run([out/name],cwd=out,stdout=log)
    return {"command":[str(x) for x in cmd],"sha256":sha(out/name)}

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--scene",choices=SCENES,required=True)
    p.add_argument("--variant",choices=VARIANTS,required=True)
    p.add_argument("--against",choices=VARIANTS,help="Compare to independent build of this variant at the same committed source; default is pinned historical control")
    p.add_argument("--out",type=Path,required=True)
    p.add_argument("--smoke",action="store_true")
    p.add_argument("--timing",action="store_true")
    p.add_argument("--timing-full",action="store_true")
    p.add_argument("--adversarial",action="store_true")
    p.add_argument("--threaded",action="store_true")
    p.add_argument("--kernels",action="store_true")
    p.add_argument("--motion",action="store_true",help="separate 240-frame approximate motion accuracy campaign")
    p.add_argument("--compare-to",choices=("original","scalar","best-individual"),default="original",help="Additional independently pinned controls for combined candidates")
    p.add_argument("--cpu",type=int)
    p.add_argument("--cxx",default="g++")
    a=p.parse_args()
    out=a.out.resolve();out.mkdir(parents=True,exist_ok=False)
    arm,variant=VARIANTS[a.variant]
    combined=a.variant.startswith("combined-")
    if combined and a.variant not in ("combined-"+a.scene,"combined-"+a.scene+"-ablation"):raise RuntimeError("Combined profiles are scene-specific")
    if a.compare_to!="original" and (not combined or a.against):raise RuntimeError("Additional controls require a combined profile without --against")
    ref=PINS[arm];staged=out/"pinned-control"
    reference_extra=[]
    if a.compare_to=="scalar":ref=PINS["scalar"]
    elif a.compare_to=="best-individual":
        # Freeze the tested individual runtime source independently of the combination.
        ref="a9517596e01e1dd480053067217a1ddfe55daac2"
        best={"crystal":"CAVERN_LAB_NATIVE_U_TABLE","atlas":"CAVERN_LAB_MIXED_DDA","nightwood":"CAVERN_LAB_NATIVE_U_TABLE"}[a.scene]
        reference_extra=["-D"+best+"=1"]
    if a.against:
        other_arm,other_variant=VARIANTS[a.against]
        if other_arm!=arm or a.against.startswith(("fixed","cost","lean")):raise RuntimeError("Incremental control must be an exact variant of the same baseline")
        ref=git("rev-parse","HEAD").decode().strip()
        reference_extra=["-D"+part+("" if "=" in part else "=1") for part in other_variant.split(",")]
    inputs=stage(ref,staged)
    approximate=a.variant.startswith("fixed")
    if a.motion and not approximate:raise RuntimeError("--motion is an independent approximate accuracy campaign")
    witness_override=None
    if approximate:
        path=LAB/"shared/witness.cpp"
        workload=LAB/"shared/workloads.hpp"
        if sha(staged/workload)!=sha(ROOT/workload):raise RuntimeError("Shared workload changed")
        witness_override={"pinned":inputs[str(path)],"shared":sha(ROOT/path),"reason":"identical motion-capable harness in both arms; runtime source remains pinned"}
        (staged/path).write_bytes((ROOT/path).read_bytes())
    flags=["-D"+x+"=1" for x in SCENES[a.scene]]
    if arm=="prefix":flags+=["-DCAVERN_EMPTY_BRICKS=1"]
    reference_flags=list(flags)+reference_extra
    if a.compare_to=="scalar":reference_flags=[x for x in flags if not x.startswith("-DCAVERN_EMPTY_BRICKS")]
    receipt={"comparison_control":a.compare_to,"reference_flags":reference_flags,"host_only":True,"physical_run":False,"scene":a.scene,"variant":a.variant,
        "control_commit":ref,"control_tree":git("rev-parse",ref+"^{tree}").decode().strip(),
        "candidate_commit":git("rev-parse","HEAD").decode().strip(),"candidate_tree":git("rev-parse","HEAD^{tree}").decode().strip(),
        "candidate_dirty":git("status","--porcelain","--untracked-files=no").decode().strip(),
        "compiler":subprocess.check_output([a.cxx,"--version"],text=True),"platform":platform.platform(),
        "reference_inputs":inputs,"reference_witness_override":witness_override,"approximate_only":approximate,
        "against_variant":a.against,"reference_extra_flags":reference_extra,
        "candidate_inputs":{str(path.relative_to(ROOT)):sha(path) for folder in [PROJECT/"cavern",PROJECT/"common",PROJECT/"vendor/visions/include",LAB/"shared"] for path in sorted((ROOT/folder).rglob("*")) if path.is_file() and path.suffix in (".cpp",".hpp",".h",".inc")},
        "builds":{}}
    (out/"receipt.json").write_text(json.dumps(receipt,indent=2)+"\n")
    variant_flags=["-D"+part+("" if "=" in part else "=1") for part in variant.split(",")]
    for label,source,arm_flags in (("reference",staged,reference_flags),("candidate",ROOT,flags+variant_flags)):
        receipt["builds"][label]=build(source,label,arm_flags,out,a.cxx)
        (out/"receipt.json").write_text(json.dumps(receipt,indent=2)+"\n")
    comparator=ROOT/"experiments/roofed-rendering-lab-002/approx_compare.py" if approximate else ROOT/LAB/"tools/compare_streams.py"
    cmp=[sys.executable,comparator,"--reference",out/"reference","--candidate",out/"candidate"]
    run([*cmp,"--output",out/"equality","--timeout","900",*(["--smoke"] if a.smoke else [])])
    comparison=json.loads((out/"equality/comparison.json").read_text())
    if not a.smoke and comparison["frames"]!=CASES[a.scene]:
        raise RuntimeError("Unexpected full population size")
    for kind in ("pixel","hit"):
        negative_cmp=[sys.executable,comparator,"--reference",out/"reference","--candidate",out/"reference"] if approximate else cmp
        run([*negative_cmp,"--output",out/("negative-"+kind),"--smoke","--negative",kind])
    if a.motion:
        run([*cmp,"--output",out/"motion","--motion","--timeout","900"])
        m=json.loads((out/"motion/comparison.json").read_text())
        if m["frames"]!=240:raise RuntimeError("Motion coverage mismatch")
    if a.variant.startswith("cost"):
        # These are raw sampled host ns, NOT device cycles or calibrated phase costs.
        with (out/"equality/candidate/cost.csv").open() as f:
            rows=list(csv.DictReader(f))
        if len(rows)!=comparison["frames"] or any(int(row["rays"])!=1200 or int(row["dda_rays"])!=1200 or int(row["rows"])!=240 or int(row["jobs"])!=60 for row in rows):
            raise RuntimeError("Incomplete native cost sample coverage")
        columns=[k for k in rows[0] if k.endswith("_ns")]
        summary={k:statistics.median(int(row[k]) for row in rows) for k in columns}
        (out/"cost-summary.json").write_text(json.dumps({"host_only":True,"frames":len(rows),"sampled_rays":1200,
          "median_raw_phase_totals_ns":summary,"note":"Suffix includes shaped intersection. Sample sums are not projection wall time. Frame setup includes clock calibration; compare full projection against uninstrumented matched arm to quantify observer effect."},indent=2)+"\n")
    if a.variant.startswith("lean-"):
        with (out/"equality/candidate/lean-cost.csv").open() as f:
            rows=list(csv.DictReader(f))
        phase=int(a.variant.split("-")[1])
        if len(rows)!=comparison["frames"] or any(int(row["phase"])!=phase or int(row["samples"])!=(1200 if phase<=5 else 0) or int(row["rows"])!=240 or int(row["jobs"])!=60 for row in rows):
            raise RuntimeError("Incomplete lean sample coverage")
        totals=[int(row["phase_ns"]) for row in rows]
        probes=[int(row["probes"]) for row in rows]
        samples=[int(row["samples"]) for row in rows]
        summary={"host_only":True,"phase":phase,"frames":len(rows),"median_raw_phase_ns":statistics.median(totals),
                 "median_probes":statistics.median(probes),"median_samples":statistics.median(samples),
                 "median_ns_per_probe":statistics.median(int(row["phase_ns"])/int(row["probes"]) for row in rows if int(row["probes"])),
                 "median_clock_pair_ns":statistics.median(int(row["clock_pair_32_ns"])/32 for row in rows),
                 "note":"Independent phase builds; raw time, not overhead-subtracted cycle fractions."}
        (out/"lean-summary.json").write_text(json.dumps(summary,indent=2)+"\n")
        print(json.dumps(summary))
    checks={}
    if a.adversarial:
        checks["adversarial"]=build_check("adversarial",ROOT,flags+variant_flags,out,a.cxx,LAB/"lane-a/adversarial.cpp",["-DCAVERN_LAB_FORCE_EMPTY=1"])
    if a.threaded:
        checks["threaded"]=build_check("threaded",ROOT,flags+variant_flags,out,a.cxx,LAB/"lane-a/threaded-witness.cpp",["-pthread"])
    if a.kernels:
        checks["kernels"]=build_check("kernels",ROOT,flags+variant_flags,out,a.cxx,Path("experiments/roofed-rendering-lab-002/kernels2.cpp"))
    receipt["additional_checks"]=checks
    (out/"receipt.json").write_text(json.dumps(receipt,indent=2)+"\n")
    if a.timing or a.timing_full:
        cpu=min(os.sched_getaffinity(0)) if a.cpu is None else a.cpu
        if a.timing_full and a.smoke:raise RuntimeError("Full timing requires full equality")
        # Default timing is the complete existing smoke selector, independent
        # of full equality; obtain actual selector length from witness.
        n=comparison["frames"]
        timing_flags=[]
        if a.timing_full:timing_flags=["--full"]
        elif not a.smoke:
            run([out/"reference","--out",out/"timing-selector","--smoke"])
            with (out/"timing-selector/frames.csv").open() as f:n=sum(1 for _ in csv.DictReader(f))
        run([sys.executable,ROOT/LAB/"lane-a/compare-paired.py","--control",out/"reference",
             "--candidate",out/"candidate","--out",out/"timing","--cpu",cpu,"--cases",n,*timing_flags,*(["--approximate"] if approximate else [])])
    print(json.dumps({"scene":a.scene,"variant":a.variant,"frames":comparison["frames"],"host_only":True,"exact_equal":comparison["exact_equal"],"approximate_only":approximate}))

if __name__=="__main__":main()
