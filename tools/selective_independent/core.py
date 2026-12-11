#!/usr/bin/env python3
"""Independent consumer build, final-pixel and concurrent ownership qualification."""
from pathlib import Path
import argparse, hashlib, json, os, platform, shutil, subprocess, time
BASE="d830740d24ecd5405d8491469dba0b25e634b03a"
BASE_TREE="53878ffbd48dfea922ca06c543ccde8edd56f0fb"
HERE=Path(__file__).resolve().parent
REPO=HERE.parents[1]
PREFIX=Path("experiments/voxel-frontiers-003")
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def git(*args):return subprocess.check_output(["git",*args],cwd=REPO,text=True).strip()
def main():
 p=argparse.ArgumentParser();p.add_argument("--candidate",required=True);p.add_argument("--candidate-tree",required=True)
 p.add_argument("--output",type=Path,default=Path("qualification/independent-core"))
 p.add_argument("--cxx",default=os.environ.get("CXX","g++"))
 p.add_argument("--skip-campaigns",action="store_true",help="Local focused readback only; full CI omits this flag")
 a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=False)
 report={"result":"RUNNING","classification":"native witness","physical":"PHYSICAL NOT RUN",
         "qualification_commit":git("rev-parse","HEAD"),"qualification_tree":git("rev-parse","HEAD^{tree}"),"qualification_dirty":bool(git("status","--porcelain")),"runner_sha256":sha(Path(__file__)),
         "event":os.environ.get("GITHUB_EVENT_NAME","local"),"run_id":os.environ.get("GITHUB_RUN_ID"),
         "compiler":subprocess.check_output([a.cxx,"--version"],text=True).splitlines()[0],
         "host":platform.platform(),"commands":[],"sources":{},"witness_sha256":sha(HERE/"frames.cpp"),
         "skip_campaigns":a.skip_campaigns}
 def run(label,args,cwd,env=None):
  start=time.monotonic();log=out/(label+".log")
  with log.open("w") as f:
   r=subprocess.run(list(map(str,args)),cwd=cwd,env=env,stdout=f,stderr=subprocess.STDOUT)
  report["commands"].append({"label":label,"argv":list(map(str,args)),"cwd":str(cwd),"exit":r.returncode,
                              "host_elapsed_seconds":time.monotonic()-start,"log_sha256":sha(log)})
  print(label, "PASS" if r.returncode==0 else "FAIL", flush=True)
  if r.returncode:
   print(log.read_text()[-5000:])
   raise RuntimeError(label+" failed")
 def preserve(label,root):
  if not root.exists():return
  for path in root.rglob("*"):
   if path.is_file() and path.suffix in (".json",".log",".csv",".stdout",".stderr",".su"):
    target=out/"receipts"/label/path.relative_to(root);target.parent.mkdir(parents=True,exist_ok=True)
    shutil.copy2(path,target)
 worktrees={}
 try:
  for label,commit,tree in (("baseline",BASE,BASE_TREE),("candidate",a.candidate,a.candidate_tree)):
   assert len(commit)==40 and all(x in "0123456789abcdef" for x in commit)
   try:actual=git("rev-parse",commit+"^{tree}")
   except subprocess.CalledProcessError:
    run("fetch-"+label,["git","fetch","--no-tags","origin",commit],REPO);actual=git("rev-parse",commit+"^{tree}")
   assert actual==tree
   worktree=out/"worktrees"/label;worktree.parent.mkdir(exist_ok=True)
   run("checkout-"+label,["git","worktree","add","--detach",worktree,commit],REPO)
   worktrees[label]=worktree;root=worktree/PREFIX
   report["sources"][label]={"commit":commit,"tree":tree}
   if not a.skip_campaigns:
    run(label+"-host",[os.sys.executable,"tools/build.py","host","--cxx",a.cxx],root)
    run(label+"-adapter",[os.sys.executable,"tools/test_cavern_adapter.py","--cxx",a.cxx],root)
    run(label+"-crown",[os.sys.executable,"tools/test_crown_compatibility.py"],root)
    run(label+"-prepared-ray",[os.sys.executable,"cavern/run_ray_setup_comparison.py","--cxx",a.cxx],root)
   binary=out/(label+"-frames")
   command=[a.cxx,"-std=c++17","-O2","-Wall","-Wextra","-fno-fast-math","-ffp-contract=off",
            "-pthread","-I"+str(root),"-I"+str(root/"vendor/visions/include"),
            "-DCANDIDATE_PATH="+str(int(label=="candidate")),str(HERE/"frames.cpp"),str(root/"cavern/cavern.cpp"),"-o",str(binary)]
   run(label+"-frames-compile",command,root)
   run(label+"-frames-run",[binary,out/(label+".rgb565-rays-journal.bin")],root)
   report["sources"][label]["witness_binary_sha256"]=sha(binary)
  left=out/"baseline.rgb565-rays-journal.bin";right=out/"candidate.rgb565-rays-journal.bin"
  assert left.stat().st_size==right.stat().st_size
  with left.open("rb") as x,right.open("rb") as y:
   while True:
    ax=x.read(1024*1024);ay=y.read(1024*1024)
    assert ax==ay,"Independent final RGB565/ray/journal byte mismatch"
    if not ax:break
  report["transcript"]={"bytes":left.stat().st_size,"sha256":sha(left),"byte_for_byte_equal":True}
  candidate=worktrees["candidate"]/PREFIX
  if not a.skip_campaigns:
   run("candidate-adapter-asan-ubsan-lsan",[os.sys.executable,"tools/test_cavern_adapter.py","--sanitize","--cxx",a.cxx],candidate)
   run("candidate-real-threads-tsan",[os.sys.executable,"tests/run_thread_review.py","--cxx",a.cxx],candidate)
   tsan=out/"candidate-frames-tsan"
   command=[a.cxx,"-std=c++17","-O1","-g","-fno-omit-frame-pointer","-fsanitize=thread",
            "-fno-fast-math","-ffp-contract=off","-pthread","-I"+str(candidate),"-I"+str(candidate/"vendor/visions/include"),
            "-DCANDIDATE_PATH=1",str(HERE/"frames.cpp"),str(candidate/"cavern/cavern.cpp"),"-o",str(tsan)]
   run("candidate-independent-tsan-compile",command,candidate)
   run("candidate-independent-tsan-run",[tsan,out/"candidate-tsan.rgb565-rays-journal.bin"],candidate)
   assert sha(out/"candidate-tsan.rgb565-rays-journal.bin")==sha(left),"Sanitized output differs"
  report["result"]="PASS"
 except Exception as error:
  report["result"]="FAIL";report["error"]=str(error);raise
 finally:
  for label,root in worktrees.items():preserve(label,root/PREFIX/"build")
  report["utc"]=time.strftime("%Y-%m-%dT%H:%M:%SZ",time.gmtime())
  (out/"RESULT.json").write_text(json.dumps(report,indent=2)+"\n")
 print(json.dumps({k:report[k] for k in ("result","sources","transcript","physical")},indent=2))
if __name__=="__main__":main()

