#!/usr/bin/env python3
"""Scalar DDA alone, against exact 020 arithmetic source, with current 019-derived renderer."""
from pathlib import Path
import argparse,csv,filecmp,hashlib,json,statistics,subprocess
ROOT=Path(__file__).resolve().parents[1]
BASE="48fdff4c3bc529afeb9d74f1168ceed9289370ca"
FLAGS=["-std=c++17","-O2","-fno-fast-math","-ffp-contract=off","-pthread","-DCAVERN_NIGHT_FOREST=1","-DCAVERN_NIGHTWOOD_LONG=1","-DCAVERN_SHAPE_LAB=1","-DCAVERN_CRYSTAL_RUN=1"]
def git(root,*args):return subprocess.check_output(["git","-C",str(root),*args],text=True).strip()
def digest(p):
 with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument("--baseline",type=Path,required=True);p.add_argument("--out",type=Path,required=True);a=p.parse_args()
 old=a.baseline.resolve()/"experiments/voxel-frontiers-003"
 assert git(old,"rev-parse","HEAD")==BASE and not git(ROOT,"status","--porcelain")
 out=a.out.resolve();out.mkdir(parents=True,exist_ok=False)
 driver=ROOT/"tests/crystal_utable_exact.cpp"
 commands=[];variants={}
 def run(name,cmd):
  cmd=list(map(str,cmd));commands.append(cmd)
  r=subprocess.run(cmd,capture_output=True,text=True)
  (out/(name+".log")).write_text(r.stdout+r.stderr)
  print(name,r.stdout,r.stderr,flush=True)
  assert r.returncode==0,(name,r.returncode)
 for name,src,flags in [("baseline",old,[]),("scalar",ROOT,["-DCAVERN_SCALAR_DDA=1"])]:
  b=out/name;variants[name]=b
  run(name+"-compile",["g++",*FLAGS,*flags,"-I"+str(src),"-I"+str(src/"vendor/visions/include"),driver,src/"cavern/cavern.cpp","-o",b])
  run(name+"-exact",[b,"exact",out/(name+".bin")])
 assert filecmp.cmp(out/"baseline.bin",out/"scalar.bin",shallow=False)
 raw={n:{"sha256":digest(out/(n+".bin")),"bytes":(out/(n+".bin")).stat().st_size} for n in variants}
 samples={};orders=[("baseline","scalar","scalar","baseline"),("scalar","baseline","baseline","scalar")]
 for group,order in enumerate(orders):
  for i,n in enumerate(order):
   path=out/("bench-%d-%d-%s.csv"%(group,i,n))
   run("bench-%d-%d"%(group,i),[variants[n],"bench",path])
   with path.open() as f:samples[group,i]={(int(c),int(r)):int(t) for c,r,t in csv.reader(f)}
 ratios=[];dist={"baseline":[],"scalar":[]}
 for group,order in enumerate(orders):
  keys=set(samples[group,0]);assert all(set(samples[group,i])==keys for i in range(4))
  for k in sorted(keys):
   vals={n:[samples[group,i][k] for i,v in enumerate(order) if v==n] for n in dist}
   for n in dist:dist[n]+=vals[n]
   ratios.append(statistics.mean(vals["scalar"])/statistics.mean(vals["baseline"]))
 def pct(v,q):
  x=sorted(v);return x[int((len(x)-1)*q)]
 result={"result":"PASS","source":git(ROOT,"rev-parse","HEAD"),"tree":git(ROOT,"rev-parse","HEAD^{tree}"),"baseline":BASE,"raw_exact_transcripts":raw,"byte_identical":True,"physical_status":"PHYSICAL NOT RUN","paired_host_projection":{"groups":len(ratios),"median_scalar_over_baseline":statistics.median(ratios),"slower_groups":sum(r>1 for r in ratios),"distributions_ns":{n:{"p50":statistics.median(v),"p95":pct(v,.95),"p99":pct(v,.99)} for n,v in dist.items()}},"compiler":subprocess.check_output(["g++","--version"],text=True).splitlines()[0],"commands":commands}
 (out/"RESULT.json").write_text(json.dumps(result,indent=2)+"\n")
 print(json.dumps({k:v for k,v in result.items() if k!="commands"},indent=2))
 for n in variants:(out/(n+".bin")).unlink()
if __name__=="__main__":main()
