#!/usr/bin/env python3
"""Bounded-memory byte comparison of full RGB565 and first-hit transcripts.

Named pipes prevent multi-gigabyte hit witnesses consuming artifact disk. Every
byte is compared and SHA-256 hashed; evidence retains counts and first mismatch.
This correctness run is concurrent, and is explicitly NOT a timing experiment.
"""
from __future__ import annotations
import argparse
import csv
import hashlib
import json
import os
from pathlib import Path
import subprocess
import threading

CHUNK=65536
IDENTITY_FIELDS=("case","name","scene","fixture","geometry","range","hud","ticks","repeat",
                 "state","scene_hash","save_hash","samples","services","logical_steps","max_steps","shape_checks")

def drain_compare(a: Path,b: Path,result: dict,frame_bytes: int):
    ha,hb=hashlib.sha256(),hashlib.sha256();na=nb=0;different=0;first=None
    with a.open("rb") as left,b.open("rb") as right:
        while True:
            # Never read ahead into the next frame. Producers alternate RGB and
            # hit streams; a cross-frame buffered read can otherwise deadlock
            # with the other producer waiting on its second stream.
            count=min(CHUNK,frame_bytes-na%frame_bytes)
            av,bv=left.read(count),right.read(count)
            if not av and not bv:break
            ha.update(av);hb.update(bv)
            if av!=bv:
                for i in range(max(len(av),len(bv))):
                    if i>=len(av) or i>=len(bv) or av[i]!=bv[i]:
                        different+=1
                        if first is None:first=max(na,nb)+i
            na+=len(av);nb+=len(bv)
    result.update(reference_bytes=na,candidate_bytes=nb,reference_sha256=ha.hexdigest(),candidate_sha256=hb.hexdigest(),
                  differing_bytes=different,first_differing_offset=first,equal=na==nb and different==0)

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--reference",type=Path,required=True);p.add_argument("--candidate",type=Path,required=True)
    p.add_argument("--output",type=Path,required=True);p.add_argument("--smoke",action="store_true")
    p.add_argument("--negative",choices=("pixel","hit"));p.add_argument("--timeout",type=float,default=300)
    args=p.parse_args();args.output.mkdir(parents=True,exist_ok=False)
    dirs=[args.output/name for name in ("reference","candidate")]
    for d in dirs:
        d.mkdir()
        for name in ("frames.rgb565","hits.u32le"):os.mkfifo(d/name)
    processes=[];logs=[]
    for exe,d in zip((args.reference,args.candidate),dirs):
        flags=[str(exe.resolve()),"--out",str(d),"--dump","--hits"]
        if args.smoke:flags.append("--smoke")
        if args.negative and d.name=="candidate":flags.append("--negative-"+args.negative)
        out=(d/"run.stdout").open("wb");err=(d/"run.stderr").open("wb");logs.extend((out,err))
        processes.append(subprocess.Popen(flags,stdout=out,stderr=err))
    # Open order matches witness.cpp. Both streams must drain independently:
    # each producer alternates one frame of pixels and one frame of hit records.
    results={name:{} for name in ("frames.rgb565","hits.u32le")}
    frame_sizes={"frames.rgb565":320*240*2,"hits.u32le":320*240*11*4}
    threads=[threading.Thread(target=drain_compare,args=(dirs[0]/name,dirs[1]/name,results[name],frame_sizes[name]),daemon=True) for name in results]
    for t in threads:t.start()
    codes=[];timed_out=False
    try:
        for proc in processes:codes.append(proc.wait(timeout=args.timeout))
    except subprocess.TimeoutExpired:
        timed_out=True
        for proc in processes:
            if proc.poll() is None:proc.kill()
        codes=[proc.wait() for proc in processes]
    for t in threads:t.join(timeout=5)
    for f in logs:f.close()
    for d in dirs:
        for name in results:(d/name).unlink()
    completed=not timed_out and not any(t.is_alive() for t in threads) and codes==[0,0]
    identity=[];rows=[]
    if completed:
        rows=[list(csv.DictReader((d/"frames.csv").open())) for d in dirs]
        if len(rows[0])!=len(rows[1]):identity.append({"error":"frame counts differ"})
        for index,(left,right) in enumerate(zip(*rows)):
            for key in IDENTITY_FIELDS:
                if left[key]!=right[key]:identity.append({"frame":index,"field":key,"reference":left[key],"candidate":right[key]})
    equal=completed and not identity and all(r.get("equal",False) for r in results.values())
    expected_stream="frames.rgb565" if args.negative=="pixel" else "hits.u32le" if args.negative else None
    negative_detected=bool(expected_stream and completed and results[expected_stream].get("differing_bytes",0)>0)
    report={"physical_run":False,"purpose":"concurrent correctness; timing columns are not benchmark results",
            "completed":completed,"exit_codes":codes,"timed_out":timed_out,
            "frames":len(rows[0]) if rows else 0,"streams":results,"identity_mismatches":identity,
            "exact_equal":equal,"negative_control":args.negative,"negative_detected":negative_detected,
            "resident_compare_buffers_bytes":CHUNK*4,"host_fifos_not_retained":True}
    (args.output/"comparison.json").write_text(json.dumps(report,indent=2)+"\n")
    print(json.dumps({k:report[k] for k in ("completed","frames","exact_equal","negative_control","negative_detected")},indent=2))
    passed=negative_detected if args.negative else equal
    return 0 if passed else 1

if __name__=="__main__":raise SystemExit(main())
