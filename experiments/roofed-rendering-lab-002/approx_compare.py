#!/usr/bin/env python3
"""Bounded frame-wise approximate comparison; preserve error distributions, not an exactness waiver."""
import argparse
import csv
import hashlib
import json
import math
import os
from pathlib import Path
import struct
import subprocess
import threading
import zlib
import numpy as np

W,H=320,240
N=W*H
LIMITS=np.array([0.,1e-6,1e-5,1e-4,1e-3,1e-2,1e-1,1.,10.,np.inf])
IDENTITY=("case","name","scene","fixture","geometry","range","hud","ticks","repeat","state","scene_hash","save_hash","samples","services","x","feet","z","heading","pitch","speed")
HIT_ID=[1,2,3,4,5,7,8]

def rgb(p):
    p=p.astype(np.uint32)
    return np.stack((((p>>11)&31)*255//31,((p>>5)&63)*255//63,(p&31)*255//31),axis=-1).astype(np.int16)

def png(path,p):
    data=np.asarray(p,dtype=np.uint8).reshape(H,W,3)
    def chunk(name,payload):
        return struct.pack(">I",len(payload))+name+payload+struct.pack(">I",zlib.crc32(name+payload)&0xffffffff)
    payload=b"".join(b"\x00"+row.tobytes() for row in data)
    path.write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",W,H,8,2,0,0,0))+chunk(b"IDAT",zlib.compress(payload,6))+chunk(b"IEND",b""))

def histogram(err):
    # Disjoint bins: exact zero, (0,1e-6], ..., >10.
    return np.bincount(np.searchsorted(LIMITS,err,side="left"),minlength=len(LIMITS)).astype(np.int64)

def drain(paths,kind,result,out,motion):
    size=N*(2 if kind=="rgb" else 44)
    a_hash,b_hash=hashlib.sha256(),hashlib.sha256()
    rows=[];top=[];first=None;prev=None
    same_hist=np.zeros(len(LIMITS),np.int64);both_hist=same_hist.copy()
    try:
        with paths[0].open("rb") as left,paths[1].open("rb") as right:
            while True:
                a,b=left.read(size),right.read(size)
                if not a and not b:break
                if len(a)!=size or len(b)!=size:raise RuntimeError("short or unmatched frame stream")
                frame=len(rows);a_hash.update(a);b_hash.update(b)
                if kind=="rgb":
                    av,bv=np.frombuffer(a,dtype="<u2"),np.frombuffer(b,dtype="<u2")
                    wrong=av!=bv;count=int(wrong.sum())
                    ac,bc=rgb(av),rgb(bv);diff=bc-ac;absolute=np.abs(diff)
                    rec={"frame":frame,"pixels":N,"different_pixels":count,
                         "rgb_abs_sum":int(absolute.sum()),"rgb_square_sum":int(np.square(diff.astype(np.int32)).sum()),"rgb_max_channel_error":int(absolute.max())}
                    if motion and prev is not None:
                        oldmask,olddiff=prev
                        temporal=diff-olddiff
                        rec.update(new_error_pixels=int((wrong&~oldmask).sum()),cleared_error_pixels=int((oldmask&~wrong).sum()),temporal_error_pixels=int(np.any(temporal!=0,axis=1).sum()),temporal_abs_sum=int(np.abs(temporal).sum()),temporal_max_channel_error=int(np.abs(temporal).max()))
                    else:
                        rec.update(new_error_pixels=0,cleared_error_pixels=0,temporal_error_pixels=0,temporal_abs_sum=0,temporal_max_channel_error=0)
                    if motion:prev=(wrong,diff)
                    if count and (len(top)<5 or count>top[0][0]):
                        top.append((count,frame,a,b));top.sort(key=lambda x:(x[0],-x[1]));top=top[-5:]
                    if first is None and count:
                        p=int(np.flatnonzero(wrong)[0]);first={"frame":frame,"pixel":p,"reference":int(av[p]),"candidate":int(bv[p])}
                else:
                    av=np.frombuffer(a,dtype="<u4").reshape(N,11)
                    bv=np.frombuffer(b,dtype="<u4").reshape(N,11)
                    both=(av[:,0]==1)&(bv[:,0]==1)
                    same=both&np.all(av[:,HIT_ID]==bv[:,HIT_ID],axis=1)
                    wrong=np.any(av!=bv,axis=1)
                    da,db=av[:,6].view("<f4"),bv[:,6].view("<f4")
                    if not np.all(np.isfinite(da)) or not np.all(np.isfinite(db)):raise RuntimeError("nonfinite hit depth")
                    err=np.abs(da.astype(np.float64)-db.astype(np.float64))
                    se,be=err[same],err[both]
                    same_hist+=histogram(se);both_hist+=histogram(be)
                    rec={"frame":frame,"rays":N,"different_records":int(wrong.sum()),"presence_errors":int((av[:,0]!=bv[:,0]).sum()),
                         "both_hit":int(both.sum()),"same_hit":int(same.sum()),"both_hit_identity_errors":int((both&~same).sum()),
                         "material_errors_both_hit":int((both&(av[:,1]!=bv[:,1])).sum()),"axis_errors_both_hit":int((both&(av[:,2]!=bv[:,2])).sum()),
                         "cell_errors_both_hit":int((both&np.any(av[:,3:6]!=bv[:,3:6],axis=1)).sum()),
                         "shape_errors_both_hit":int((both&np.any(av[:,7:9]!=bv[:,7:9],axis=1)).sum()),
                         "depth_bit_errors_both_hit":int((both&(av[:,6]!=bv[:,6])).sum()),"step_errors":int((av[:,9]!=bv[:,9]).sum()),"shape_check_errors":int((av[:,10]!=bv[:,10]).sum()),
                         "same_hit_depth_abs_sum":float(se.sum()),"same_hit_depth_max":float(se.max(initial=0)),"both_hit_depth_abs_sum":float(be.sum()),"both_hit_depth_max":float(be.max(initial=0))}
                    if first is None and rec["different_records"]:
                        p=int(np.flatnonzero(wrong)[0]);first={"frame":frame,"pixel":p,"reference":av[p].tolist(),"candidate":bv[p].tolist()}
                rows.append(rec)
        if not rows:raise RuntimeError("empty stream")
        with (out/(kind+"-per-frame.csv")).open("w") as f:
            w=csv.DictWriter(f,fieldnames=list(rows[0]));w.writeheader();w.writerows(rows)
        sums={k:sum(row[k] for row in rows) for k in rows[0] if k!="frame" and not k.endswith("_max") and not k.endswith("_max_channel_error")}
        maxima={k:max(row[k] for row in rows) for k in rows[0] if k.endswith("_max") or k.endswith("_max_channel_error")}
        result.update(frames=len(rows),reference_sha256=a_hash.hexdigest(),candidate_sha256=b_hash.hexdigest(),first_difference=first,totals=sums,maxima=maxima)
        if kind=="rgb":
            result["mean_abs_rgb_channel_error"]=sums["rgb_abs_sum"]/(sums["pixels"]*3)
            result["rgb_rmse"]=math.sqrt(sums["rgb_square_sum"]/(sums["pixels"]*3))
            result["worst_frames"]=[{"frame":frame,"different_pixels":count} for count,frame,_,_ in reversed(top)]
            if motion and len(rows)>1:
                result["temporal_mean_abs_channel_error"]=sums["temporal_abs_sum"]/((len(rows)-1)*N*3)
            for count,frame,a,b in top:
                av,bv=rgb(np.frombuffer(a,dtype="<u2")),rgb(np.frombuffer(b,dtype="<u2"))
                prefix=out/("worst-%04d"%frame)
                png(prefix.with_name(prefix.name+"-reference.png"),av)
                png(prefix.with_name(prefix.name+"-candidate.png"),bv)
                png(prefix.with_name(prefix.name+"-difference4x.png"),np.minimum(np.abs(av-bv)*4,255))
        else:
            result.update(depth_histogram_upper_bounds=["0","1e-6","1e-5","1e-4","1e-3","1e-2","0.1","1","10",">10"],
                          same_hit_depth_histogram=same_hist.tolist(),both_hit_depth_histogram=both_hist.tolist(),
                          same_hit_mean_depth_error=sums["same_hit_depth_abs_sum"]/max(1,sums["same_hit"]),
                          both_hit_mean_depth_error=sums["both_hit_depth_abs_sum"]/max(1,sums["both_hit"]))
    except Exception as exc:
        result["error"]=repr(exc)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--reference",type=Path,required=True);p.add_argument("--candidate",type=Path,required=True)
    p.add_argument("--output",type=Path,required=True);p.add_argument("--smoke",action="store_true");p.add_argument("--motion",action="store_true")
    p.add_argument("--negative",choices=("pixel","hit"));p.add_argument("--timeout",type=float,default=900)
    a=p.parse_args();a.output.mkdir(parents=True,exist_ok=False)
    dirs=[a.output/name for name in ("reference","candidate")]
    for d in dirs:
        d.mkdir()
        for name in ("frames.rgb565","hits.u32le"):os.mkfifo(d/name)
    procs=[];logs=[]
    for exe,d in zip((a.reference,a.candidate),dirs):
        flags=[str(exe.resolve()),"--out",str(d),"--dump","--hits"]
        if a.smoke:flags.append("--smoke")
        if a.motion:flags.append("--motion")
        if a.negative and d.name=="candidate":flags.append("--negative-"+a.negative)
        stdout=(d/"run.stdout").open("wb");stderr=(d/"run.stderr").open("wb");logs.extend((stdout,stderr))
        procs.append(subprocess.Popen(flags,stdout=stdout,stderr=stderr))
    results={"rgb":{},"hits":{}}
    threads=[]
    for kind,name in (("rgb","frames.rgb565"),("hits","hits.u32le")):
        t=threading.Thread(target=drain,args=([d/name for d in dirs],kind,results[kind],a.output,a.motion),daemon=True);t.start();threads.append(t)
    timed=False
    try:
        codes=[p.wait(timeout=a.timeout) for p in procs]
    except subprocess.TimeoutExpired:
        timed=True
        for p in procs:
            if p.poll() is None:p.kill()
        codes=[p.wait() for p in procs]
    for t in threads:t.join(5)
    for f in logs:f.close()
    for d in dirs:
        for name in ("frames.rgb565","hits.u32le"):(d/name).unlink()
    complete=not timed and codes==[0,0] and not any(t.is_alive() for t in threads) and all("error" not in r and r.get("frames",0)>0 for r in results.values())
    identity=[];frames=0
    if complete:
        rows=[list(csv.DictReader((d/"frames.csv").open())) for d in dirs]
        frames=len(rows[0])
        if len(rows[1])!=frames or any(v["frames"]!=frames for v in results.values()):identity.append("frame count mismatch")
        for i,(a_row,b_row) in enumerate(zip(*rows)):
            for field in IDENTITY:
                if a_row[field]!=b_row[field]:identity.append({"frame":i,"field":field,"reference":a_row[field],"candidate":b_row[field]})
    valid=complete and not identity
    rp=results["rgb"].get("totals",{}).get("different_pixels",0);rh=results["hits"].get("totals",{}).get("different_records",0)
    detected=valid and ((a.negative=="pixel" and rp==1 and rh==0) or (a.negative=="hit" and rh==1 and rp==0))
    report={"approximate_only":True,"physical_run":False,"completed":valid,"exit_codes":codes,"timed_out":timed,"frames":frames,"motion":a.motion,
            "identity_mismatches":identity,"exact_equal":valid and rp==0 and rh==0,"negative_control":a.negative,"negative_detected":bool(detected),"streams":results,
            "note":"Concurrent correctness only; registered worst RGB frames and per-frame hit/depth distributions retained. Temporal errors are registered screen-pixel differences of consecutive frame changes, not optical perception."}
    (a.output/"comparison.json").write_text(json.dumps(report,indent=2)+"\n")
    print(json.dumps({"completed":valid,"frames":frames,"motion":a.motion,"different_pixels":rp,"different_records":rh,"negative_detected":bool(detected),
                      "hit_totals":results["hits"].get("totals",{}),"hit_maxima":results["hits"].get("maxima",{}),"rgb_worst":results["rgb"].get("worst_frames",[])}))
    return 0 if (detected if a.negative else valid) else 1

if __name__=="__main__":raise SystemExit(main())
