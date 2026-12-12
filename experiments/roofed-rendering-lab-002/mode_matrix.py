#!/usr/bin/env python3
"""Compare complete RGB565 frames and ownership/state witnesses across modes."""
import argparse
import csv
import hashlib
import json
import struct
import subprocess
from pathlib import Path
import run as lab

FRAME=320*240*2
def compare(left,right,mode):
    rows=[list(csv.DictReader(Path(str(p)+".tsv").open(),delimiter="\t")) for p in (left,right)]
    if len(rows[0])!=len(rows[1]) or not rows[0]:raise RuntimeError("mode count mismatch")
    hashes=[hashlib.sha256(),hashlib.sha256()]
    mismatches=[];identity=[]
    with Path(str(left)+".rgb").open("rb") as a,Path(str(right)+".rgb").open("rb") as b:
        for i,(x,y) in enumerate(zip(*rows)):
            av,bv=a.read(FRAME),b.read(FRAME)
            if len(av)!=FRAME or len(bv)!=FRAME:raise RuntimeError("short RGB frame")
            hashes[0].update(av);hashes[1].update(bv)
            if x!=y:identity.append({"frame":i,"reference":x,"candidate":y})
            if av!=bv:
                n=sum(a!=b for a,b in zip(struct.iter_unpack("<H",av),struct.iter_unpack("<H",bv)))
                mismatches.append({"frame":i,"case":x["case"],"sequence":x["sequence"],"raster":x["raster"],"different_pixels":n})
                if len(mismatches)==1:
                    Path(str(right)+".first-mismatch-reference.rgb").write_bytes(av)
                    Path(str(right)+".first-mismatch-candidate.rgb").write_bytes(bv)
        if a.read(1) or b.read(1):raise RuntimeError("excess RGB data")
    return {"mode":mode,"frames":len(rows[0]),"exact_equal":not mismatches and not identity,
            "rgb_sha256":[h.hexdigest() for h in hashes],"rgb_mismatches":mismatches,"identity_mismatches":identity}

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--scene",choices=lab.SCENES,required=True)
    p.add_argument("--variant",choices=lab.VARIANTS,required=True)
    p.add_argument("--out",type=Path,required=True)
    p.add_argument("--direct-probe",action="store_true")
    args=p.parse_args()
    arm,variant=lab.VARIANTS[args.variant]
    if arm!="prefix" or args.variant.startswith(("fixed","lean","cost")):raise RuntimeError("exact prefix candidates only")
    out=args.out.resolve();out.mkdir(parents=True,exist_ok=False)
    staged=out/"control-source";inputs=lab.stage(lab.PINS["prefix"],staged)
    witness=Path("experiments/roofed-rendering-lab-002/mode_matrix.cpp")
    source=lab.ROOT/witness
    # The same harness is compiled against both pinned and candidate runtime.
    copy=staged/witness;copy.parent.mkdir(parents=True,exist_ok=True);copy.write_bytes(source.read_bytes())
    assert lab.sha(copy)==lab.sha(source)
    flags=["-D"+x+"=1" for x in lab.SCENES[args.scene]]+["-DCAVERN_EMPTY_BRICKS=1"]
    extra=["-D"+x+("" if "=" in x else "=1") for x in variant.split(",")]
    receipt={"host_only":True,"physical_run":False,"scene":args.scene,"variant":args.variant,"control":lab.PINS["prefix"],
       "candidate":lab.git("rev-parse","HEAD").decode().strip(),"tree":lab.git("rev-parse","HEAD^{tree}").decode().strip(),
       "source_sha256":lab.sha(source),"control_inputs":inputs,"builds":{}}
    for label,src,defines in (("reference",staged,[]),("candidate",lab.ROOT,extra)):
        cmd=["g++","-O2","-std=c++17","-fno-fast-math","-ffp-contract=off","-fno-access-control","-pthread",
             "-DCAVERN_LAB_NATIVE=1","-DCAVERN_SCALAR_DDA=1",*flags,*defines,
             "-I"+str(src/lab.PROJECT),"-I"+str(src/lab.PROJECT/"vendor/visions/include"),
             src/lab.PROJECT/"cavern/cavern.cpp",src/witness,"-o",out/label]
        with (out/(label+"-build.log")).open("w") as log:lab.run(cmd,stdout=log,stderr=subprocess.STDOUT)
        receipt["builds"][label]={"command":[str(x) for x in cmd],"sha256":lab.sha(out/label)}
    (out/"receipt.json").write_text(json.dumps(receipt,indent=2)+"\n")
    results=[]
    for mode in (["adapter","direct"] if args.direct_probe else ["adapter"]):
        prefixes=[out/(mode+"-"+label) for label in ("reference","candidate")]
        for label,prefix in zip(("reference","candidate"),prefixes):
            lab.run([out/label,prefix,mode],cwd=out)
        report=compare(*prefixes,mode);results.append(report)
        (out/(mode+"-comparison.json")).write_text(json.dumps(report,indent=2)+"\n")
        for prefix in prefixes:Path(str(prefix)+".rgb").unlink()
        print(json.dumps({"mode":mode,"frames":report["frames"],"exact_equal":report["exact_equal"],"rgb_mismatch_frames":len(report["rgb_mismatches"]),"identity_mismatches":len(report["identity_mismatches"])}))
    # Direct probe is intentionally outside the adapter contract and is
    # retained even when adverse. The production-style sequence must match.
    return 0 if results[0]["exact_equal"] else 1
if __name__=="__main__":raise SystemExit(main())
