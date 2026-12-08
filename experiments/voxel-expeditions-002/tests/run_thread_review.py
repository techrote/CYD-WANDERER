#!/usr/bin/env python3
"""Narrow actual-thread/TSan Engine witness; unsupported runtimes are inconclusive."""
from pathlib import Path
import argparse, hashlib, json, os, platform, shlex, subprocess, time
ROOT=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument("--cxx",default=os.environ.get("CXX","g++"))
parser.add_argument("--output",type=Path,default=ROOT/"build/thread-review")
parser.add_argument("--timeout",type=int,default=180)
parser.add_argument("--allow-unsupported",action="store_true",
                    help="Return success for an explicit unsupported TSan startup/toolchain, retaining INCONCLUSIVE in the receipt")
args=parser.parse_args()
if args.timeout<10:raise SystemExit("Timeout must allow the actual threaded witness to run")
out=args.output.resolve()
if out.exists() and any(out.iterdir()):raise SystemExit("Output must be empty; preserve previous thread/sanitizer evidence")
out.mkdir(parents=True,exist_ok=True)
cxx=shlex.split(args.cxx)
sources=["tests/thread_engine_test.cpp","common/engine.cpp","aviator/aviator.cpp","sideworld/sideworld.cpp","isometric/isometric.cpp"]
tracked=set(sources+["tests/run_thread_review.py"])
for directory in ("common","aviator","sideworld","isometric","vendor/visions/include"):
    tracked.update(str(p.relative_to(ROOT)) for p in (ROOT/directory).rglob("*")
                   if p.is_file() and p.suffix in (".hpp",".h"))
def hashes():return {p:hashlib.sha256((ROOT/p).read_bytes()).hexdigest() for p in sorted(tracked)}
initial=hashes();commands=[]
def execute(command,path,environment=None):
    command=list(map(str,command));commands.append(command)
    try:
        result=subprocess.run(command,cwd=ROOT,env=environment,stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT,timeout=args.timeout)
        data=result.stdout;code=result.returncode;timed_out=False
    except subprocess.TimeoutExpired as error:
        data=error.stdout or b"";code=None;timed_out=True
    path.write_bytes(data)
    return {"returncode":code,"timeout":timed_out,"log":path.name,
            "log_sha256":hashlib.sha256(data).hexdigest(),"text":data.decode(errors="replace")}
def parsed_pass(text):
    for line in reversed(text.splitlines()):
        if line.startswith("{"):
            try:
                value=json.loads(line)
                if value.get("result")=="PASS" and value.get("frame_pairs",0)>0 and value.get("second_thread_jobs",0)>0:return value
            except json.JSONDecodeError:pass
    return None
def compact(value):
    result={k:v for k,v in value.items() if k!="text"}
    if value["returncode"]!=0:result["diagnostic_excerpt"]=value["text"][-4000:]
    return result
report={"format":1,"result":"FAIL","source_sha256":initial,
        "commit":subprocess.check_output(["git","rev-parse","HEAD"],cwd=ROOT,text=True).strip(),
        "tree":subprocess.check_output(["git","rev-parse","HEAD^{tree}"],cwd=ROOT,text=True).strip(),
        "compiler":subprocess.check_output(cxx+["--version"],text=True).splitlines()[0],
        "host":platform.platform(),"architecture":platform.machine(),"commands":commands,
        "physical_operations":[],"physical_FreeRTOS_DMA":"NOT RUN",
        "scope":"Native std::thread concurrency in actual Engine and compiled cores; no claim about physical worker/DMA scheduling"}
flags=["-std=c++17","-Wall","-Wextra","-Wpedantic","-fno-fast-math","-ffp-contract=off","-pthread","-Ivendor/visions/include"]
exit_code=1
try:
    native=out/"thread-native"
    native_build=execute(cxx+flags+["-O2",*sources,"-o",native],out/"native-build.log")
    report["native_build"]=compact(native_build)
    if native_build["returncode"]!=0:raise RuntimeError("Native actual-thread witness did not compile")
    native_run=execute([native],out/"native.log")
    native_result=parsed_pass(native_run["text"]);report["native_run"]={**compact(native_run),"result":native_result}
    if native_run["returncode"]!=0 or not native_result:raise RuntimeError("Native actual-thread witness failed")
    tsan=out/"thread-tsan"
    tsan_build=execute(cxx+flags+["-O1","-g","-fsanitize=thread","-fno-omit-frame-pointer",*sources,"-o",tsan],out/"tsan-build.log")
    report["tsan_build"]=compact(tsan_build)
    if tsan_build["returncode"]!=0:
        unsupported=any(s in tsan_build["text"] for s in
            ("cannot find -ltsan","unrecognized command-line option","unsupported option '-fsanitize=thread'",
             "unsupported argument 'thread' to option '-fsanitize='"))
        if not unsupported:raise RuntimeError("TSan instrumented build failed")
        report["tsan"]={"result":"UNSUPPORTED_TOOLCHAIN","witness_started":False,
                        "reason":"Compiler/runtime library cannot build ThreadSanitizer"}
        report["result"]="INCONCLUSIVE";exit_code=0 if args.allow_unsupported else 2
    else:
        environment=os.environ.copy();environment["TSAN_OPTIONS"]="halt_on_error=1:exitcode=66"
        tsan_run=execute([tsan],out/"tsan.log",environment)
        result=parsed_pass(tsan_run["text"])
        started="THREAD_ENGINE_BEGIN" in tsan_run["text"]
        warning="WARNING: ThreadSanitizer:" in tsan_run["text"] or "ThreadSanitizer: data race" in tsan_run["text"]
        unsupported=(not started and any(s in tsan_run["text"] for s in
            ("FATAL: ThreadSanitizer: unexpected memory mapping",
             "FATAL: ThreadSanitizer can not mmap the shadow memory",
             "FATAL: ThreadSanitizer: unsupported")))
        report["tsan"]={**compact(tsan_run),"witness_started":started,"witness":result}
        if tsan_run["timeout"]:raise RuntimeError("Threaded sanitizer witness timed out; no race-free claim")
        if warning:
            report["tsan"]["result"]="RACE_OR_SANITIZER_WARNING"
            raise RuntimeError("ThreadSanitizer reported a concurrency defect")
        if tsan_run["returncode"]==0 and result:
            for key in ("scenes","frame_pairs","joined_jobs","second_thread_jobs","pixel_hash"):
                if result[key]!=native_result[key]:raise RuntimeError("Instrumented/native threaded witness differs: "+key)
            report["tsan"]["result"]="PASS";report["result"]="PASS";exit_code=0
        elif unsupported:
            report["tsan"]["result"]="UNSUPPORTED_RUNTIME"
            report["tsan"]["reason"]="TSan failed before main with an explicit unsupported address-space/runtime signature"
            report["result"]="INCONCLUSIVE";exit_code=0 if args.allow_unsupported else 2
        else:
            report["tsan"]["result"]="FAIL"
            raise RuntimeError("TSan witness failed without a recognized unsupported-runtime startup signature")
    if hashes()!=initial:raise RuntimeError("Source changed during thread qualification")
except Exception as error:
    report["result"]="FAIL";report["error"]=str(error);exit_code=1
finally:
    report["commands"]=commands;report["utc"]=time.strftime("%Y-%m-%dT%H:%M:%SZ",time.gmtime())
    report["unsupported_runtime_accepted_as_process_exit_only"]=bool(report["result"]=="INCONCLUSIVE" and args.allow_unsupported)
    report["outputs"]={p.name:{"bytes":p.stat().st_size,"sha256":hashlib.sha256(p.read_bytes()).hexdigest()}
                       for p in out.iterdir() if p.is_file() and p.name!="receipt.json"}
    (out/"receipt.json").write_text(json.dumps(report,indent=2)+"\n")
    print("THREAD_REVIEW_RECEIPT "+json.dumps(report))
raise SystemExit(exit_code)
