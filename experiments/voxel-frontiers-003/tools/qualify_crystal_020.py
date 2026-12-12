#!/usr/bin/env python3
"""Exact 019 and 020 arithmetic/table comparisons; no hardware operations."""
from pathlib import Path
import argparse,csv,filecmp,hashlib,json,statistics,subprocess
ROOT=Path(__file__).resolve().parents[1]
REPO=ROOT.parents[1]
BASE="a520dca4b557bf50dd44d850d75056fd7c9d475e"
DEFINES=["-DCAVERN_NIGHT_FOREST=1","-DCAVERN_NIGHTWOOD_LONG=1","-DCAVERN_SHAPE_LAB=1","-DCAVERN_CRYSTAL_RUN=1"]
TABLE=["-DCAVERN_PREPARED_U_TABLE=1"]
FLAGS=["-std=c++17","-O2","-fno-fast-math","-ffp-contract=off","-pthread"]
def git(root,*args):
 return subprocess.check_output(["git","-C",str(root),*args],text=True).strip()
def sha(p):
 with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument("--baseline",type=Path,required=True);p.add_argument("--out",type=Path,required=True);a=p.parse_args()
 out=a.out.resolve();out.mkdir(parents=True,exist_ok=False)
 old=a.baseline.resolve()/"experiments/voxel-frontiers-003"
 assert git(old,"rev-parse","HEAD")==BASE
 assert not git(ROOT,"status","--porcelain")
 commands=[]
 def compile(name,root,driver,flags,extra=()):
  binary=out/name
  cmd=["g++",*FLAGS,*flags,"-I"+str(root),"-I"+str(root/"vendor/visions/include"),str(driver),str(root/"cavern/cavern.cpp"),*map(str,extra),"-o",str(binary)]
  commands.append(cmd)
  with (out/(name+".compile.log")).open("w") as log:subprocess.run(cmd,check=True,stdout=log,stderr=subprocess.STDOUT)
  return binary
 def run(name,cmd):
  commands.append(list(map(str,cmd)))
  r=subprocess.run(list(map(str,cmd)),capture_output=True,text=True)
  (out/(name+".log")).write_text(r.stdout+r.stderr)
  print(name,r.stdout,r.stderr,flush=True)
  return r.returncode
 driver=ROOT/"tests/crystal_utable_exact.cpp"
 variants={}
 for name,root,flags in [("019",old,DEFINES),("020-off",ROOT,DEFINES),("020-table",ROOT,DEFINES+TABLE)]:
  b=compile(name,root,driver,flags);variants[name]=b
  assert run(name+"-exact",[b,"exact",out/(name+".bin")])==0
 baseline=out/"019.bin"
 raw={n:{"sha256":sha(out/(n+".bin")),"bytes":(out/(n+".bin")).stat().st_size} for n in variants}
 for name in ("020-off","020-table"):
  assert filecmp.cmp(baseline,out/(name+".bin"),shallow=False),name+" differs from actual 019"
 # Independent old source must reproduce the save failure before the fix.
 save=ROOT/"tests/crystal_save_contract.cpp"
 oldsave=compile("019-save",old,save,DEFINES)
 assert run("019-save-reproducer",[oldsave])!=0
 # The current variants must round-trip CRY1 and the ordinary CAV3 contract.
 for name,flags in [("crystal-off",DEFINES),("crystal-table",DEFINES+TABLE),("roofed",[])]:
  b=compile(name+"-save",ROOT,save,flags)
  assert run(name+"-save",[b])==0
 for name,flags in [("off",DEFINES),("table",DEFINES+TABLE)]:
  for source,extra in [("cavern_crystal_run",[]),("cavern_interlace",[ROOT/"vendor/visions/src/pipeline.cpp"])]:
   b=compile(name+"-"+source,ROOT,ROOT/"tests"/(source+".cpp"),flags,extra)
   assert run(name+"-"+source,[b])==0
 # Actual adapter transport regression from 019 (no physical LCD).
 b=out/"window-sink"
 cmd=["g++",*FLAGS,"-DARDUINO_ARCH_ESP32=1","-I.","-Itests/cavern_window_mocks","-Ivendor/visions/include","tests/cavern_window_sink.cpp",*["vendor/visions/src/"+n+".cpp" for n in ("esp32","byte_order","pipeline")],"-o",str(b)]
 commands.append(cmd)
 with (out/"window-sink.compile.log").open("w") as log:subprocess.run(cmd,cwd=ROOT,check=True,stdout=log,stderr=subprocess.STDOUT)
 assert run("window-sink",[b])==0
 # Existing CAV3 NVS transport remains unchanged; do not enable it for Crystal.
 b=compile("roofed-nvs",ROOT,ROOT/"tests/cavern_progress_test.cpp",["-I"+str(ROOT/"tests/cavern_esp32_mocks")])
 assert run("roofed-nvs",[b])==0
 # Compare serial full-frame preparation only. Process order is rotated;
 # these are host elapsed observations, not ESP32 timing.
 samples={};orders=[("020-off","020-table","020-table","020-off"),("020-table","020-off","020-off","020-table")]
 for group,order in enumerate(orders):
  for i,name in enumerate(order):
   path=out/("bench-%d-%d-%s.csv"%(group,i,name))
   assert run("bench-%d-%d"%(group,i),[variants[name],"bench",path])==0
   with path.open() as f:
    rows={(int(c),int(r)):int(t) for c,r,t in csv.reader(f)}
   samples[group,i]=rows
 ratios=[];distributions={"020-off":[],"020-table":[]}
 for group,order in enumerate(orders):
  keys=set(samples[group,0])
  assert all(set(samples[group,i])==keys for i in range(4))
  for key in sorted(keys):
   vals={n:[samples[group,i][key] for i,v in enumerate(order) if v==n] for n in distributions}
   for n in distributions:distributions[n]+=vals[n]
   ratios.append(statistics.mean(vals["020-table"])/statistics.mean(vals["020-off"]))
 def pct(v,q):
  x=sorted(v);return x[int((len(x)-1)*q)]
 report={"result":"PASS","source":git(ROOT,"rev-parse","HEAD"),"tree":git(ROOT,"rev-parse","HEAD^{tree}"),"baseline":BASE,"raw_exact_transcripts":raw,"byte_identical":True,"physical_status":"PHYSICAL NOT RUN","paired_host_projection":{"groups":len(ratios),"median_table_over_arithmetic":statistics.median(ratios),"slower_groups":sum(r>1 for r in ratios),"distributions_ns":{n:{"p50":statistics.median(v),"p95":pct(v,.95),"p99":pct(v,.99)} for n,v in distributions.items()}},"commands":commands,"compiler":subprocess.check_output(["g++","--version"],text=True).splitlines()[0]}
 (out/"RESULT.json").write_text(json.dumps(report,indent=2)+"\n")
 print(json.dumps({k:v for k,v in report.items() if k!="commands"},indent=2))
 # Keep the raw timing/log/hash evidence rather than uploading 200 MB of redundant frame files.
 for n in variants:(out/(n+".bin")).unlink()
if __name__=="__main__":main()
