#!/usr/bin/env python3
"""One change from exact prepared-ray production source: frame-cached horizontal products."""
from pathlib import Path
import argparse,csv,difflib,hashlib,json,os,platform,re,statistics,subprocess,time
ROOT=Path(__file__).resolve().parents[2]
REPO=ROOT.parents[1]
BASE="738985df0dd2dbcb73e22ba2d0d1985ff9c7f600"
BASE_TREE="29cac65e708a6e7ce023f02482317ab1066135f0"
PREFIX="experiments/voxel-frontiers-003/"
def sha(data):return hashlib.sha256(data).hexdigest()
def git(*args):return subprocess.check_output(["git",*args],cwd=REPO)
def replace_once(text,before,after):
 assert text.count(before)==1,before
 return text.replace(before,after)
def materialize(out,variant):
 names=["cavern/cavern.cpp"]
 for folder in ["cavern","common"]:
  names+= [x[len(PREFIX):] for x in git("ls-tree","-r","--name-only",BASE,"--",PREFIX+folder).decode().splitlines() if Path(x).suffix in (".hpp",".h")]
 before={n:git("show",BASE+":"+PREFIX+n).decode() for n in names}
 after=dict(before)
 after["cavern/cavern.hpp"]=replace_once(after["cavern/cavern.hpp"],
  "  float x_=0,eye_=0,z_=0,sh_=0,ch_=0,sp_=0,cp_=0;",
  "  float x_=0,eye_=0,z_=0,sh_=0,ch_=0,sp_=0,cp_=0;\n  // Research-only immutable frame products; filled before any worker dispatch.\n  float horizontalX_[RenderWidth],horizontalZ_[RenderWidth];")
 after["cavern/cavern.cpp"]=replace_once(after["cavern/cavern.cpp"],
  " f.owner_=this;f.origin_=origin;f.x_=x;f.eye_=eye;f.z_=z;f.sh_=sh;f.ch_=ch;f.sp_=sp;f.cp_=cp;",
  " f.owner_=this;f.origin_=origin;f.x_=x;f.eye_=eye;f.z_=z;f.sh_=sh;f.ch_=ch;f.sp_=sp;f.cp_=cp;\n for(int px=0;px<RenderWidth;++px){const float u=(px+.5f-RenderWidth*.5f)/110.f;f.horizontalX_[px]=f.ch_*u;f.horizontalZ_[px]=f.sh_*u;}")
 after["cavern/cavern.cpp"]=replace_once(after["cavern/cavern.cpp"],
  "    const float u=(px+.5f-RenderWidth*.5f)/110.f,dx=f.sh_*forward+f.ch_*u,dz=f.ch_*forward-f.sh_*u;",
  "    const float dx=f.sh_*forward+f.horizontalX_[px],dz=f.ch_*forward-f.horizontalZ_[px];")
 if variant=="u-table":
  after=dict(before)
  insertion="""namespace {
constexpr auto prepareScreenU(){
 std::array<float,Cavern::RenderWidth> values{};
 for(int px=0;px<Cavern::RenderWidth;++px)values[px]=(px+.5f-Cavern::RenderWidth*.5f)/110.f;
 return values;
}
alignas(4) constexpr auto ScreenU=prepareScreenU();
}
"""
  after["cavern/cavern.cpp"]=replace_once(after["cavern/cavern.cpp"],"void Cavern::projectThrough(Projection& f,unsigned internalEnd){",insertion+"void Cavern::projectThrough(Projection& f,unsigned internalEnd){")
  after["cavern/cavern.cpp"]=replace_once(after["cavern/cavern.cpp"],
   "    const float u=(px+.5f-RenderWidth*.5f)/110.f,dx=f.sh_*forward+f.ch_*u,dz=f.ch_*forward-f.sh_*u;",
   "    const float u=ScreenU[px],dx=f.sh_*forward+f.ch_*u,dz=f.ch_*forward-f.sh_*u;")
 patch="".join("".join(difflib.unified_diff(before[n].splitlines(True),after[n].splitlines(True),fromfile="a/"+n,tofile="b/"+n)) for n in names if before[n]!=after[n])
 (out/"only-change.patch").write_text(patch)
 for label,values in [("reference",before),("candidate",after)]:
  for name,text in values.items():
   dest=out/label/name;dest.parent.mkdir(parents=True,exist_ok=True)
   # Separate type/implementation namespaces. The vendor executor interface is shared.
   dest.write_text(re.sub(r"\btangents\b",label+"_tangents",text))
 return {"variant":variant,"baseline_commit":BASE,"baseline_tree":BASE_TREE,
         "reference_inputs":{n:sha(s.encode()) for n,s in before.items()},
         "candidate_inputs":{n:sha(s.encode()) for n,s in after.items()},
         "only_change_patch_sha256":sha(patch.encode()),
         "changed_files":[n for n in names if before[n]!=after[n]],
         "arithmetic":("Identical float u expression and multiply/add association; two horizontal products reused across rows." if variant=="columns" else "Identical160 screen-X float expressions baked into a constexpr flash table; no multiply/add reassociation.")+" No quantization or relaxed FP flags."}
def percentile(values,q):
 values=sorted(values);return values[min(len(values)-1,int((len(values)-1)*q))]
def summarize(paths):
 rows=[r for p in paths for r in csv.DictReader(p.open())]
 data={}
 for variant in ("prepared-baseline","candidate"):
  subset=[r for r in rows if r["variant"]==variant]
  values=[int(r["projection_ns"])/1000 for r in subset]
  rgb=[int(r["rows_rgb565_ns"])/1000 for r in subset]
  data[variant]={"host_projection_us":{"p50":statistics.median(values),"p95":percentile(values,.95),"p99":percentile(values,.99)},
                 "host_rgb565_rows_us":{"p50":statistics.median(rgb),"p95":percentile(rgb,.95),"p99":percentile(rgb,.99)},"samples":len(values)}
 paired=[]
 for path in paths:
  groups={}
  for r in csv.DictReader(path.open()):
   key=(r["pose"],r["repeat"],r["hud_hidden"])
   groups.setdefault(key,{}).setdefault(r["variant"],[]).append(int(r["projection_ns"]))
  for key,g in groups.items():
   assert set(g)=={"prepared-baseline","candidate"} and all(len(v)==2 for v in g.values())
   paired.append({"run":path.parent.name,"pose":int(key[0]),"repeat":int(key[1]),"hud_hidden":bool(int(key[2])),
                  "baseline_ns":statistics.mean(g["prepared-baseline"]),"candidate_ns":statistics.mean(g["candidate"]),
                  "ratio":statistics.mean(g["candidate"])/statistics.mean(g["prepared-baseline"])})
 ratios=[r["ratio"] for r in paired]
 return {"variants":data,"paired_groups":len(paired),"median_candidate_over_prepared":statistics.median(ratios),
         "p05_ratio":percentile(ratios,.05),"p95_ratio":percentile(ratios,.95),"slower_pairs":sum(x>1 for x in ratios),
         "paired":paired}
def main():
 p=argparse.ArgumentParser();p.add_argument("--output",type=Path,default=ROOT/"build/prepared-columns-001")
 p.add_argument("--cxx",default=os.environ.get("CXX","g++"));p.add_argument("--repeats",type=int,default=8)
 p.add_argument("--target-compiler",type=Path);p.add_argument("--variant",choices=["columns","u-table"],default="columns");a=p.parse_args()
 assert a.repeats>=4
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=False)
 assert git("rev-parse",BASE+"^{tree}").decode().strip()==BASE_TREE
 identity=materialize(out,a.variant);(out/"source-identity.json").write_text(json.dumps(identity,indent=2)+"\n")
 driver=Path(__file__).parent/"compare.cpp";(out/"compare.cpp").write_bytes(driver.read_bytes())
 report={"result":"RUNNING","source_identity":identity,"driver_sha256":sha(driver.read_bytes()),"runner_sha256":sha(Path(__file__).read_bytes()),
         "research_commit":git("rev-parse","HEAD").decode().strip(),"research_dirty":bool(git("status","--porcelain").strip()),
         "compiler":subprocess.check_output([a.cxx,"--version"],text=True).splitlines()[0],"host":platform.platform(),
         "physical":"PHYSICAL NOT RUN","commands":[],"replicas":[]}
 def run(args,label,cwd=out):
  result=subprocess.run(list(map(str,args)),cwd=cwd,capture_output=True,text=True)
  (out/(label+".stdout")).write_text(result.stdout);(out/(label+".stderr")).write_text(result.stderr)
  report["commands"].append({"argv":list(map(str,args)),"cwd":str(cwd),"exit":result.returncode})
  if result.returncode:raise RuntimeError(label+"\n"+result.stdout[-2000:]+result.stderr[-4000:])
  return result.stdout
 try:
  flags=["-std=c++17","-O2","-fno-fast-math","-ffp-contract=off","-pthread","-Wall","-Wextra",
         "-I"+str(ROOT/"vendor/visions/include")]
  for replica in range(3):
   # Alternating object order checks sensitivity to process/link placement.
   names=["reference","candidate"] if replica%2==0 else ["candidate","reference"]
   binary=out/("compare-"+str(replica))
   run([a.cxx,*flags,"compare.cpp",*[x+"/cavern/cavern.cpp" for x in names],"-o",binary],"compile-"+str(replica))
   folder=out/("replica-"+str(replica));folder.mkdir()
   result=json.loads(run([binary,folder,a.repeats],"run-"+str(replica)).strip().splitlines()[-1])
   assert result["result"]=="PASS";report["replicas"].append(result)
  report["performance"]=summarize([out/("replica-"+str(i))/"trials.csv" for i in range(3)])
  assert len(set(r["frame_identity"] for r in report["replicas"]))==1
  poses={int(r["pose"]):r for r in csv.DictReader((out/"replica-0/poses.csv").open())}
  measured={int(r["pose"]) for r in csv.DictReader((out/"replica-0/trials.csv").open())}
  required=["camp","close-blue-wall","grazing-angle","long-view","ladder-connector",
            "restoring-room","restored-room-import","moving-turn","wall-grazing-turn"]
  coverage={label:{"correctness_pose_ids":[i for i,r in poses.items() if r["label"]==label],
                   "timed_pose_ids":[i for i,r in poses.items() if r["label"]==label and i in measured]}
            for label in required}
  assert all(v["timed_pose_ids"]==v["correctness_pose_ids"] and v["timed_pose_ids"] for v in coverage.values())
  for replica in range(3):
   rows=list(csv.DictReader((out/("replica-"+str(replica))/"trials.csv").open()))
   assert {int(r["pose"]) for r in rows}==measured
   assert all({int(r["hud_hidden"]) for r in rows if int(r["pose"])==i}=={0,1} for i in measured)
  report["measurement_coverage"]={"required_labels":coverage,"hud_states":["on","off"],
                                  "timed_poses":len(measured),"correctness_poses":len(poses)}
  if a.target_compiler:
   compiler=a.target_compiler.resolve()
   target={"compiler":subprocess.check_output([compiler,"--version"],text=True).splitlines()[0],"variants":{}}
   for label in ("reference","candidate"):
    obj=out/(label+"-xtensa.o")
    run([compiler,"-std=gnu++17","-O2","-fno-fast-math","-ffp-contract=off","-fno-exceptions","-fno-rtti","-mlongcalls",
         "-fstack-usage","-I"+str(ROOT/"vendor/visions/include"),"-c",label+"/cavern/cavern.cpp","-o",obj],label+"-xtensa")
    su=out/(label+"-xtensa.su")
    target["variants"][label]={"object_bytes":obj.stat().st_size,"object_sha256":sha(obj.read_bytes()),
      "stack_frames":[l for l in su.read_text().splitlines() if any(x in l for x in ("prepare(","startProjection(","projectThrough("))]}
   size_source=out/"target-sizes.cpp"
   size_source.write_text('#include "reference/cavern/session.hpp"\n#include "candidate/cavern/session.hpp"\nextern "C" const unsigned sizes[]={sizeof(reference_tangents::cavern::Cavern::Projection),sizeof(candidate_tangents::cavern::Cavern::Projection),sizeof(reference_tangents::cavern::Session),sizeof(candidate_tangents::cavern::Session),sizeof(reference_tangents::cavern::Cavern),sizeof(candidate_tangents::cavern::Cavern)};\n')
   size_object=out/"target-sizes.o"
   run([compiler,"-std=gnu++17","-O2","-I"+str(ROOT/"vendor/visions/include"),"-c",size_source,"-o",size_object],"target-sizes")
   objcopy=compiler.parent/"xtensa-esp32-elf-objcopy"
   size_bytes=out/"target-sizes.bin"
   run([objcopy,"-j",".rodata","-O","binary",size_object,size_bytes],"target-sizes-readback")
   import struct
   target["sizeof_from_compiled_object"]=dict(zip(["reference_projection","candidate_projection","reference_session","candidate_session","reference_cavern","candidate_cavern"],struct.unpack("<6I",size_bytes.read_bytes())))
   objdump=compiler.parent/"xtensa-esp32-elf-objdump"
   symbols=run([objdump,"-t",out/"candidate-xtensa.o"],"candidate-symbols")
   target["screen_u_symbols"]=[l for l in symbols.splitlines() if "ScreenU" in l]
   report["target_objects"]=target
  report["result"]="PASS"
 except Exception as e:report["error"]=str(e);report["result"]="FAIL";raise
 finally:
  report["utc"]=time.strftime("%Y-%m-%dT%H:%M:%SZ",time.gmtime())
  report["boundary"]="Hosted exact prepared-ray comparison. No SPI DMA, board cycles, physical input age, board FPS or physical stack highwater measured."
  report["resource_note"]=("Two 160-float arrays add1280B per caller-owned Projection; no framebuffer/world duplication." if a.variant=="columns" else "One160-float constexpr table adds640B flash; no Projection/Session/world/framebuffer size change.")+" Actual target .su is a per-function estimate, not transitive peak stack. Normal firmware source is untouched."
  (out/"RESULT.json").write_text(json.dumps(report,indent=2)+"\n")
 print(json.dumps({"result":report["result"],"replicas":report["replicas"],"performance":{k:v for k,v in report["performance"].items() if k!="paired"}},indent=2))
if __name__=="__main__":main()

