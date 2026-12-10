#!/usr/bin/env python3
"""Record the successful bounded cave witness; no alternate game logic."""
from pathlib import Path
import argparse, base64, hashlib, json, os, platform, shlex, shutil, subprocess, time
from PIL import Image, ImageDraw

ROOT=Path(__file__).resolve().parents[2]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument("--native",type=Path,default=ROOT/"build/native")
parser.add_argument("--output",type=Path,default=ROOT/"build/cave-review")
parser.add_argument("--print-png-base64",action="store_true")
args=parser.parse_args()
native=args.native.resolve();out=args.output.resolve()
out.mkdir(parents=True,exist_ok=True)
def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def git(*args):return subprocess.check_output(["git",*args],cwd=ROOT,text=True).strip()
commit=git("rev-parse","HEAD");tree=git("rev-parse","HEAD^{tree}")
build=native/"build-receipt.json"
bound=json.loads(build.read_text())
if bound["commit"]!=commit or bound["tree"]!=tree:
    raise RuntimeError("Recording requires the successful current-source native witness")
sources=["research/volumetric/cave.cpp","research/volumetric/cave.hpp",
         "research/volumetric/fixture.hpp","research/volumetric/test_cave.cpp",
         "research/volumetric/capture_cave.cpp","research/volumetric/render_review.py",
         "common/contracts.hpp","common/input.hpp"]
source_hashes={p:digest(ROOT/p) for p in sources}
for p in sources:
    if p.endswith(".py"):continue
    if bound["inputs"].get(p)!=source_hashes[p]:
        raise RuntimeError("Native receipt does not bind current source: "+p)
captures=native/"volumetric-test_cave-captures"
trace=captures/"cave-keyboard.csv"
log=native/"volumetric-test_cave.log"
def witnessed(path):
    key=str(path.relative_to(native))
    if bound["outputs"].get(key)!=digest(path):
        raise RuntimeError("Native output does not match build receipt: "+key)
witnessed(trace);witnessed(log)
records=[]
for line in log.read_text().splitlines():
    if line.startswith("{"):
        try:records.append(json.loads(line))
        except json.JSONDecodeError:pass
if not any(r.get("result")=="PASS" for r in records):
    raise RuntimeError("Cave native witness did not pass")
journey=next(r for r in records if r.get("case")=="ordinary-key-journey")
budget=next(r for r in records if r.get("case")=="bounded-ray-budget")
if not journey["complete"] or journey["collisions"]:
    raise RuntimeError("A complete unobstructed ordinary route is required")
shutil.copy2(trace,out/"cave-keyboard.csv")
phase_samples=captures/"cave-phase-samples.csv"
witnessed(phase_samples);shutil.copy2(phase_samples,out/phase_samples.name)
def inspected(count):
    candidates=list(captures.glob("cave-inspect-"+str(count)+"-*.ppm"))
    return sorted(candidates,key=lambda p:int(p.stem.split("-")[-1]))[0]
views=[("entry","Entry hall and low roof",captures/"cave-entry.ppm"),
       ("roof","Actual upward camera pitch",captures/"cave-roof.ppm"),
       ("beacon-one","Mineral nave and overhang",inspected(1)),
       ("beacon-two","Southern return gallery",inspected(2))]
atlas=Image.new("RGB",(640,528),(9,15,25));draw=ImageDraw.Draw(atlas)
pngs=[]
for index,(name,title,ppm) in enumerate(views):
    witnessed(ppm)
    with Image.open(ppm) as raw:
        if raw.size!=(320,240):raise RuntimeError("Unexpected native frame dimensions")
        pixels=raw.convert("RGB")
    png=out/("cave-"+name+".png");pixels.save(png)
    column=index%2;row=index//2
    atlas.paste(pixels,(column*320,row*264+24))
    draw.text((column*320+8,row*264+7),title,fill=(225,240,235))
    pngs.append(png)
atlas.save(out/"cave-atlas.png")
cxx=shlex.split(os.environ.get("CXX","g++"))
compiler=subprocess.check_output(cxx+["--version"],text=True).splitlines()[0]
executable=out/("cave-capture.exe" if os.name=="nt" else "cave-capture")
compile_command=cxx+["-std=c++17","-O2","-Wall","-Wextra","-Wpedantic",
                    "-fno-fast-math","-ffp-contract=off",
                    "research/volumetric/capture_cave.cpp","research/volumetric/cave.cpp",
                    "-o",str(executable)]
print("+ "+shlex.join(compile_command),flush=True)
subprocess.run(compile_command,cwd=ROOT,check=True)
ffmpeg=shutil.which("ffmpeg")
if not ffmpeg:raise RuntimeError("ffmpeg is required for actual native motion recording")
replay_command=[str(executable),str(trace),str(out/"frames.jsonl")]
video_command=[ffmpeg,"-hide_banner","-loglevel","error","-y","-f","rawvideo",
               "-pixel_format","rgb24","-video_size","320x240","-framerate","10",
               "-i","-","-an","-c:v","libx264","-crf","18","-pix_fmt","yuv420p",
               "-movflags","+faststart",str(out/"cave-ordinary-route.mp4")]
with (out/"replay.log").open("w") as replay_log:
    replay=subprocess.Popen(replay_command,cwd=ROOT,stdout=subprocess.PIPE,stderr=replay_log)
    encoder=subprocess.Popen(video_command,stdin=replay.stdout,stderr=subprocess.PIPE)
    replay.stdout.close()
    _,errors=encoder.communicate()
    replay_code=replay.wait()
if replay_code or encoder.returncode:
    raise RuntimeError("Native replay/encoder failed: "+str(replay_code)+"/"+
                       str(encoder.returncode)+" "+errors.decode(errors="replace"))
replay_receipt=json.loads((out/"replay.log").read_text().splitlines()[-1])
if replay_receipt.get("result")!="PASS" or replay_receipt["ticks"]!=journey["ticks"]:
    raise RuntimeError("Recording route differs from the qualified native journey")
frames=[json.loads(line) for line in (out/"frames.jsonl").read_text().splitlines()]
if len(frames)!=replay_receipt["frames"] or frames[-1]["tick"]!=journey["ticks"]:
    raise RuntimeError("Incomplete native frame stream")
after={p:digest(ROOT/p) for p in sources}
if source_hashes!=after:raise RuntimeError("Source changed during recording")
receipt={"format":1,"result":"PASS","commit":commit,"tree":tree,
         "source_sha256":source_hashes,"native_build_receipt_sha256":digest(build),
         "native_trace_sha256":digest(trace),"native_test_log_sha256":digest(log),
         "native_phase_samples_sha256":digest(phase_samples),
         "compiler":compiler,"host":platform.platform(),"utc":time.strftime("%Y-%m-%dT%H:%M:%SZ",time.gmtime()),
         "commands":[compile_command,replay_command,video_command],
         "journey":journey,"native_budget":budget,"recording":replay_receipt,
         "frame_steps":{"min":min(f["dda_steps"] for f in frames),
                        "max":max(f["dda_steps"] for f in frames),
                        "max_ray_steps":max(f["max_ray_steps"] for f in frames)},
         "representation":{"occupancy":"20x20x8 four-bit actual 3D materials",
                           "occupancy_bytes":1600,"indexed_bytes":19200,
                           "source_image":[160,120],"display_image":[320,240],
                           "palette_bytes":512},
         "scope":"Native geometry, ordinary key traversal and actual RGB565-derived viewing artifacts",
         "qualification":"GO for bounded native research prototype; target display and firmware NOT QUALIFIED",
         "timing_scope":"10 Hz samples of fixed 60 Hz simulation; host work excludes LCD/DMA",
         "physical_operations":[],"physical_acceptance":"NOT RUN",
         "outputs":{str(p.relative_to(out)):{"bytes":p.stat().st_size,"sha256":digest(p)}
                    for p in sorted(out.iterdir()) if p.is_file() and p.name!="research-receipt.json"}}
(out/"research-receipt.json").write_text(json.dumps(receipt,indent=2)+"\n")
print(json.dumps({"result":"PASS","receipt":str(out/"research-receipt.json"),
                  "journey":journey,"recording":replay_receipt,
                  "mode_bytes":budget["mode_bytes"],"occupancy_bytes":1600,
                  "physical_acceptance":"NOT RUN"}))
if args.print_png_base64:
    for png in pngs:
        print("CAVE_REVIEW_PNG "+json.dumps({"name":png.name,"sha256":digest(png),
              "width":320,"height":240,"base64":base64.b64encode(png.read_bytes()).decode()}))
