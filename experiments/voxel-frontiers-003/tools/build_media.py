#!/usr/bin/env python3
"""Create source-bound recordings, native atlases and usable input replays.

Every image originates from the C++ RGB565 renderer. Desktop-only conversion,
video encoding and staging allocations are excluded from firmware.
"""
from __future__ import annotations
import base64
import csv
import hashlib
import html
import json
import os
from pathlib import Path, PurePosixPath
import shutil
import statistics
import platform
import subprocess
import sys
import time
from PIL import Image, ImageDraw
from build import source_inputs, git_value, digest

ROOT=Path(__file__).resolve().parents[1]
NATIVE=ROOT/"build/native"
OUT=ROOT/"build/media"
COMMANDS=[]
RAY_REFERENCE="30e5e2ff0087b68e9b1b1d540323aeb16b867350"
RAY_INPUTS={"cavern/cavern.cpp","cavern/cavern.hpp","common/contracts.hpp","common/progress.hpp",
            "cavern/fixtures.hpp","cavern/compare_ray_setup.cpp","cavern/run_ray_setup_comparison.py",
            "vendor/visions/include/visions/compute.h"}
RAY_REFERENCE_INPUTS={"cavern/cavern.cpp","cavern/cavern.hpp","common/contracts.hpp","common/progress.hpp"}

def run(command, **kwargs):
    command=list(map(str,command));COMMANDS.append(command)
    print("+ "+" ".join(command),flush=True)
    subprocess.run(command,cwd=ROOT,check=True,**kwargs)

def copy(source,destination):
    destination.parent.mkdir(parents=True,exist_ok=True)
    shutil.copy2(source,destination)

def sources():
    result=source_inputs("host")
    for name in ("tools/build_media.py","tools/run_benchmarks.py","tools/benchmark_interleaved.cpp","sideworld/run_expeditions.py","sideworld/record_journeys.py","sideworld/compare_coverage.py","isometric/run_cache_benchmark.py","aviator/run_expedition_evidence.py","research/volumetric/render_review.py","cavern/inspect_target.py","aviator/run_stripe_comparison.py","cavern/run_ray_setup_comparison.py","tools/test_crown_compatibility.py"):
        result[name]=digest(ROOT/name)
    return result

def native_dependency():
    path=NATIVE/"build-receipt.json"
    receipt=json.loads(path.read_text())
    if receipt["commit"]!=git_value("rev-parse","HEAD") or receipt["target"]!="host":
        raise ValueError("Native evidence is not from this exact source commit")
    for name,sha in receipt["inputs"].items():
        if digest(ROOT/name)!=sha:raise ValueError("Native source changed: "+name)
    for name,sha in receipt["outputs"].items():
        if digest(NATIVE/name)!=sha:raise ValueError("Native output changed: "+name)
    copy(path,OUT/"evidence/native-build-receipt.json")
    return {"receipt_sha256":digest(path),"commit":receipt["commit"],"tree":receipt["tree"],
            "verified_outputs":len(receipt["outputs"])}

def verify_hash_map(values,base,label):
    if not isinstance(values,dict) or not values:raise ValueError(label+" has no bound files")
    for name,record in values.items():
        relative=PurePosixPath(name)
        if not name or chr(92) in name or ":" in name or relative.is_absolute() or ".." in relative.parts or relative.as_posix()!=name:
            raise ValueError(label+" contains unsafe path")
        path=base.joinpath(*relative.parts)
        expected=record.get("sha256") if isinstance(record,dict) else record
        if not path.is_file() or path.is_symlink() or digest(path)!=expected:
            raise ValueError(label+" changed: "+name)
        if isinstance(record,dict) and record.get("bytes")!=path.stat().st_size:
            raise ValueError(label+" byte count changed: "+name)
    return len(values)

def benchmark_dependencies(bench=ROOT/"build/benchmarks",mesa=ROOT/"build/mesa-cache"):
    """Reject a stale reused measurement directory before giving it new custody."""
    head=git_value("rev-parse","HEAD");tree=git_value("rev-parse","HEAD^{tree}")
    result={}
    cases=[
      ("phases",bench/"receipt.json","evidence/benchmarks/receipt.json","commit","source_sha256","result"),
      ("sideworld",bench/"sideworld-coverage/comparison.json","evidence/benchmarks/sideworld-coverage/comparison.json","git_head","source_sha256","status"),
      ("mesa",mesa/"benchmark.json","evidence/mesa-cache/benchmark.json","commit",None,"result")]
    for label,path,packaged,commit_key,source_key,status_key in cases:
        value=json.loads(path.read_text())
        if value.get(commit_key)!=head or value.get("tree")!=tree:
            raise ValueError(label+" benchmark is not from this exact source")
        if status_key and value.get(status_key)!="PASS":raise ValueError(label+" benchmark did not pass")
        if value.get("sources_unchanged") is not True or value.get("physical_operations")!=[]:
            raise ValueError(label+" benchmark scope or source-stability claim differs")
        sources=value.get(source_key) if source_key else value.get("source_inputs",{}).get("after")
        if label=="phases" and "tools/benchmark_interleaved.cpp" not in (sources or {}):
            raise ValueError("Phase benchmark omitted its compiled measurement source")
        inputs=verify_hash_map(sources,ROOT,label+" benchmark source")
        if label=="mesa" and value.get("runner_sha256")!=digest(ROOT/"isometric/run_cache_benchmark.py"):
            raise ValueError("Mesa benchmark runner differs")
        outputs=verify_hash_map(value.get("outputs"),path.parent,label+" benchmark output")
        result[label]={"path":packaged,"receipt_sha256":digest(path),"commit":head,"tree":tree,
                       "verified_inputs":inputs,"verified_outputs":outputs}
    return result

def ray_setup_dependency(base=ROOT/"build/ray-setup"):
    """Authenticate the separate frozen-reference producer before media custody."""
    path=base/"build-receipt.json";value=json.loads(path.read_text())
    head=git_value("rev-parse","HEAD");tree=git_value("rev-parse","HEAD^{tree}")
    if value.get("format")!=1 or value.get("target")!="cavern-ray-setup-comparison" or value.get("result")!="PASS":
        raise ValueError("Cave ray-setup producer did not pass")
    if value.get("commit")!=head or value.get("tree")!=tree or value.get("dirty") is not False:
        raise ValueError("Cave ray-setup producer is not this clean exact source")
    if value.get("physical_operations")!=[] or value.get("physical_fps")!="NOT MEASURED":
        raise ValueError("Cave ray-setup measurement exceeds its hosted boundary")
    inputs=value.get("inputs",{})
    if set(inputs)!=RAY_INPUTS or hashlib.sha256(json.dumps(inputs,sort_keys=True).encode()).hexdigest()!=value.get("source_sha256"):
        raise ValueError("Cave ray-setup candidate dependency inventory differs")
    count=verify_hash_map(inputs,ROOT,"cave ray-setup source")
    compute="vendor/visions/include/visions/compute.h"
    if digest(base/"candidate"/compute)!=inputs[compute]:
        raise ValueError("Materialized cave compute contract differs from source")
    if value.get("geometry_recipe")!="retained-003":raise ValueError("Cave comparator geometry recipe is not the fixed retained scene")
    reference=value.get("reference_inputs",{})
    if value.get("reference_commit")!=RAY_REFERENCE or set(reference)!=RAY_REFERENCE_INPUTS or value.get("reference_tree")!=git_value("rev-parse",RAY_REFERENCE+"^{tree}"):
        raise ValueError("Cave ray-setup frozen reference identity differs")
    for name,expected in reference.items():
        original=subprocess.check_output(["git","show",RAY_REFERENCE+":experiments/voxel-frontiers-003/"+name],cwd=ROOT)
        if hashlib.sha256(original).hexdigest()!=expected:raise ValueError("Cave ray-setup frozen reference blob differs: "+name)
    outputs=value.get("outputs",{})
    if not {"trials.csv","summary.json","result.json","source-identity.json"}<=set(outputs):raise ValueError("Cave ray-setup raw or summary evidence is absent")
    output_count=verify_hash_map(outputs,base,"cave ray-setup output")
    identity=json.loads((base/"source-identity.json").read_text())
    if identity.get("candidate_commit")!=head or identity.get("candidate_tree")!=tree or identity.get("dirty") is not False or identity.get("candidate_inputs")!=inputs or identity.get("reference_inputs")!=reference or identity.get("reference_commit")!=RAY_REFERENCE or identity.get("reference_tree")!=value["reference_tree"]:
        raise ValueError("Cave ray-setup materialized source identity differs")
    for name in ("summary.json","result.json"):
        result=json.loads((base/name).read_text())
        if result.get("result")!="PASS" or result.get("physical_fps")!="NOT MEASURED":raise ValueError("Cave ray-setup result failed or exceeds scope")
    return {"path":"evidence/ray-setup/build-receipt.json","receipt_sha256":digest(path),
            "commit":head,"tree":tree,"reference_commit":RAY_REFERENCE,
            "verified_inputs":count,"verified_outputs":output_count}

def encode(command,video,fps,input_kind,log):
    video.parent.mkdir(parents=True,exist_ok=True)
    encoder=["ffmpeg","-y","-loglevel","error"]
    if input_kind=="ppm":
        encoder+=["-f","image2pipe","-framerate",str(fps),"-vcodec","ppm","-i","pipe:0"]
    else:
        encoder+=["-f","rawvideo","-pixel_format","rgb24","-video_size","320x240","-framerate",str(fps),"-i","pipe:0"]
    encoder+=["-an","-c:v","libx264","-preset","medium","-crf","16","-pix_fmt","yuv420p",str(video)]
    COMMANDS.extend([list(map(str,command)),encoder])
    with log.open("w") as stderr,video.with_suffix(".encoder.log").open("w") as encoding:
        producer=subprocess.Popen(list(map(str,command)),cwd=ROOT,stdout=subprocess.PIPE,stderr=stderr)
        consumer=subprocess.Popen(encoder,stdin=producer.stdout,stdout=subprocess.DEVNULL,stderr=encoding)
        producer.stdout.close()
        result=consumer.wait()
        if result:producer.terminate()
        produced=producer.wait()
    if result or produced:raise RuntimeError("Actual recording/encoder failed: "+str(log))
    if video.stat().st_size==0:raise ValueError("Empty recording")
    info=subprocess.check_output(["ffprobe","-v","error","-select_streams","v:0","-show_entries",
          "stream=width,height,nb_frames,r_frame_rate,duration","-of","json",str(video)],text=True)
    details=json.loads(info)
    if any(s["width"]!=320 or s["height"]!=240 for s in details["streams"]):raise ValueError("Recording size changed")
    video.with_suffix(".video.json").write_text(json.dumps({"source":"actual C++ RGB565 rows",
          "encoding":"H.264 yuv420p lossy display copy; PNG and frame hashes retain source evidence",
          "simulation_hz":60,"capture_fps":fps,"stream":details,"producer_log":log.name},indent=2)+"\n")

def png(source,destination):
    with Image.open(source) as frame:
        if frame.size!=(320,240):raise ValueError("Non-native frame dimensions")
        destination.parent.mkdir(parents=True,exist_ok=True);frame.save(destination)

def atlas():
    frames=[]
    for mode,count in ((0,8),(1,9),(2,4)):
        for scene in range(count):
            source=NATIVE/"lab"/f"mode{mode}-scene{scene}.ppm"
            png(source,OUT/"atlas"/(source.stem+".png"))
            frames.append((f"MODE {mode} / SCENE {scene}",source))
    sheet=Image.new("RGB",(1280,260*((len(frames)+3)//4)),(8,17,28));draw=ImageDraw.Draw(sheet)
    for i,(label,path) in enumerate(frames):
        x=(i%4)*320;y=(i//4)*260
        with Image.open(path) as frame:sheet.paste(frame,(x,y+20))
        draw.text((x+6,y+5),label,fill=(220,238,232))
    sheet.save(OUT/"atlas/native-atlas.png")
    for mode in (0,1,2):
        selected=[p for label,p in frames if p.name.startswith(f"mode{mode}-")]
        rows=(len(selected)+2)//3
        sheet=Image.new("RGB",(960,260*rows),(8,17,28));draw=ImageDraw.Draw(sheet)
        for i,path in enumerate(selected):
            x=(i%3)*320;y=(i//3)*260
            with Image.open(path) as frame:sheet.paste(frame,(x,y+20))
            draw.text((x+6,y+5),path.stem,fill=(220,238,232))
        sheet.save(OUT/"atlas"/f"mode{mode}-atlas.png")

def input_json(path,mode,scene,kind):
    with path.open(newline="") as stream:rows=list(csv.DictReader(stream))
    events=[];ticks=0;previous=[False]*10
    if kind=="keys":
        for ticks,row in enumerate(rows):
            x=float(row.get("input_x",row.get("x",0)));y=float(row.get("input_y",row.get("y",0)))
            throttle=float(row.get("throttle",0));held=int(row["held"]);pressed=int(row["pressed"]);bits=held|pressed
            next_keys=[x<0,x>0,y>0,y<0,bool(bits&1),bool(bits&2),bool(held&4),bool(bits&8),throttle>0,throttle<0]
            for key,down in enumerate(next_keys):
                if down!=previous[key]:events.append({"at":ticks,"type":"key","key":key,"down":int(down)})
            previous=next_keys
        ticks=len(rows)
    else:
        for row in rows:
            event=row.get("event",row.get("kind"))
            if event=="prepare":events.append({"at":ticks,"type":"frame","alpha":1})
            elif event in ("advance","tick") or ("down" in row and int(row["down"])<0):ticks+=1
            else:
                events.append({"at":ticks,"type":"pointer","down":int(row["down"]),
                               "x":int(row["x"]),"y":int(row["y"]),"valid":int(row.get("valid",1))})
    if ticks<1 or ticks>216000 or len(events)>50000:raise ValueError("Replay exceeds evaluator capacity")
    data={"format":"CYD-VOXEL-EXPEDITIONS-002-INPUT","version":1,"mode":mode,"scene":scene,
          "seed":103 if mode==2 else 0x12345678,"quality":1,"calm":False,"guidance":True,
          "events":events,"ticks":ticks,"source_trace_sha256":digest(path),
          "scope":"ordinary control events; no pose/progress setter; accelerated witness timing is not human play duration"}
    # Sideworld Status exposes its side-on vertical coordinate as z=-y.
    # Preserve that actual status contract; a fabricated z=0 breaks exact replay.
    if kind=="keys" and mode in (1,2):
        last=rows[-1]
        data["final"]={"x":round(float(last["player_x"] if mode==1 else last["x"]),6),
                       "y":round(float(last["player_y"] if mode==1 else last["height"]),6),
                       "z":round(-float(last["player_y"]),6) if mode==1 else round(float(last["z"]),6),
                       "ticks":ticks,"collected":int(last["collected"] if mode==1 else last["relays"]),
                       "complete":bool(int(last["complete"]))}
    target=OUT/"replays"/f"mode{mode}-{path.stem}.json";target.parent.mkdir(parents=True,exist_ok=True)
    target.write_text(json.dumps(data,separators=(",",":"))+"\n")
    return {"file":str(target.relative_to(OUT)),"mode":mode,"scene":scene,"ticks":ticks,"events":len(events)}


def recording_title(folder,path):
    """Readable product captions distinguish complete journeys from excerpts."""
    names={
      "flight":{"3":"Basalt Crown","4":"Lantern Archipelago","5":"Aurora Escarpment","6":"Cinder Transit Works","7":"Summit of Quiet"},
      "sideworld":{"3":"Glass Strata","7":"Lantern Engine Vault"},
      "mesa":{"1":"Copper Delta","3":"Signal Foundry"}}
    stem=path.stem
    if folder=="frontiers":
        return {"sideworld-0":"Tideworks Return — complete high bridge return",
                "sideworld-1":"Tideworks Return — complete lower service return",
                "cavern-0":"The Roofed Atlas — upper-first journey with ordinary look-arounds",
                "cavern-1":"The Roofed Atlas — complete lower-first journey",
                "cavern-2":"The Roofed Atlas — Crown Return through the upper rainwell"}.get(path.parent.name,stem)
    if folder=="flight" and stem.startswith("aviator-"):
        _,scene,kind=stem.split("-",2)
        label={"keys":"complete keyboard flight","pointer":"complete single-contact flight",
               "slow":"slow-turn probe","pitch":"pitch probe","idle":"stationary hover probe"}.get(kind,kind)
        return names[folder].get(scene,scene)+" — "+label
    if folder=="sideworld":
        if stem=="slow-motion":return "Precision walking — five-second camera probe"
        if stem.startswith("scene-"):
            _,scene,kind=stem.split("-",2)
            label={"journey":"complete keyboard journey","motion":"traversal excerpt"}.get(kind,kind)
            return names[folder].get(scene,scene)+" — "+label
    if folder=="mesa" and stem.startswith("mesa-"):
        scene=stem.split("-",1)[1]
        return names[folder].get(scene,scene)+" — rover route"
    if folder=="cave":return "Roofed cave — bounded native research journey"
    return stem.replace("-"," ")


def gallery(replays):
    parts=['<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Frontier field recordings</title><style>body{max-width:1080px;margin:auto;padding:24px;background:#0b1620;color:#dcebe8;font:16px/1.6 system-ui}a{color:#8ee7ca}h2{margin-top:3rem}img{max-width:100%;height:auto;image-rendering:pixelated}video{width:640px;max-width:100%;background:#000}figure{margin:24px 0;padding:16px;border:1px solid #29424b}small{color:#a2b6bb}li{margin:.5rem 0}</style><body><a href="../index.html">Return to Frontier Lab</a><h1>Field recordings &amp; route library</h1><p>Every frame below comes from the actual C++ RGB565 renderer. Complete journeys use ordinary keyboard or single-contact input. These native recordings run at a declared capture cadence; they do not measure physical CYD display performance.</p><p>PNG atlases preserve native pixels. MP4 and GIF copies are compressed previews. Exact source, frame hashes, raw control traces and producer commands accompany each set.</p><h2>Twenty-one authored scenes</h2><a href="atlas/native-atlas.png"><img src="atlas/native-atlas.png" alt="Native 320 by 240 opening captures of all twenty-one scenes"></a>']
    for folder,title,scope in [("flight","Voxel Aviator","Five full flights, optional single-contact run, stationary and slow-motion probes."),("sideworld","Voxel Sideworld","Two complete journeys, shorter traversal excerpts, actual ceilings and shafts, and a slow camera/parallax probe. The captions distinguish each recording."),("mesa","Relay Mesa","Connected terrace expeditions and visible-top navigation."),("frontiers","Tideworks Return and The Roofed Atlas","Complete ordinary-input journeys with deliberately recorded cave look-arounds. The cave also has a separately packaged optional CYD research image; physical timing and owner acceptance remain unrun."),("cave","Retained roofed voxel research","Bounded native geometry prototype. Separate from the three firmware games; target and physical acceptance remain unqualified.")]:
        parts.append("<h2>"+title+"</h2><p>"+scope+"</p>")
        for path in sorted((OUT/folder).rglob("*.mp4")):
            rel=html.escape(path.relative_to(OUT).as_posix(),quote=True)
            final=''
            if folder=="frontiers":
                views=sorted(path.parent.glob("view-*.png"),key=lambda p:int(p.stem.split("-")[-1]))
                if views:
                    native=html.escape(views[-1].relative_to(OUT).as_posix(),quote=True)
                    final='<p>Actual final 320×240 frame:</p><a href="'+native+'"><img width="320" height="240" src="'+native+'" alt="Completed journey in the native C++ renderer"></a>'
            parts.append('<figure><figcaption>'+html.escape(recording_title(folder,path))+'</figcaption><video controls preload="none" src="'+rel+'"></video><p><a href="'+rel+'">Open recording</a></p>'+final+'</figure>')
        atlases=[p for p in (OUT/folder).rglob("*.png") if "atlas" in p.name or "contact" in p.name]
        for path in sorted(atlases):
            rel=html.escape(path.relative_to(OUT).as_posix(),quote=True)
            label=(path.parent.name+" — "+path.stem) if folder=="frontiers" else path.stem
            parts.append('<p><a href="'+rel+'">'+html.escape(label)+'</a></p>')
    parts.append('<h2>Play these routes in the live core</h2><p>Save a JSON replay below, return to the lab, choose Load replay, and select it. Playback uses the actual game controllers at 60 simulation ticks per second. Pause or stop at any time. The files contain input events, never a position or progress setter.</p><ul>')
    for item in replays:
        rel=html.escape(item["file"],quote=True)
        parts.append('<li><a download href="'+rel+'">'+html.escape(Path(item["file"]).stem)+'</a> — '+str(item["ticks"])+' fixed ticks, '+str(item["events"])+' input/presentation events</li>')
    parts.append('</ul><h2>Matched renderer experiment</h2><p>The Roofed Atlas frame-setup comparison preserves the same RGB565 pixels, simulation state and ray work on the retained 003 geometry and palette against a frozen source reference. Normal gameplay and the route films use the warmer lower-floor palette. The new Crown Return is independently traversed in the game routes; its additional geometry is not included in this controlled legacy-scene speed comparison. These hosted timings include adverse samples and establish no physical CYD frame rate. <a href="evidence/ray-setup/summary.json">Measured summary</a> · <a href="evidence/ray-setup/trials.csv">Every paired sample</a> · <a href="evidence/ray-setup/build-receipt.json">Exact comparison inputs</a></p><p><a href="build-receipt.json">Exact-source media receipt</a> · <a href="../SOURCE.json">Package source identity</a></p></body></html>')
    (OUT/"index.html").write_text("\n".join(parts)+"\n")


def main():
    if OUT.exists():raise SystemExit("Use a fresh build/media directory; previous evidence is not overwritten")
    OUT.mkdir(parents=True)
    initial=sources()
    dependency=native_dependency()
    crown=ROOT/"build/crown-compatibility";compat=json.loads((crown/"receipt.json").read_text())
    if compat.get("result")!="PASS" or compat.get("candidate_commit")!=git_value("rev-parse","HEAD") or compat.get("candidate_tree")!=git_value("rev-parse","HEAD^{tree}") or compat.get("dirty") is not False:
        raise ValueError("Crown compatibility producer is not the exact clean candidate")
    if compat.get("reference_commit")!="e4c1ebc0b7634cd96e2f226e806f2dc767860263" or compat.get("journals_sha256")!=digest(crown/"final003-journals.bin") or compat.get("runner_sha256")!=digest(ROOT/"tools/test_crown_compatibility.py"):
        raise ValueError("Crown compatibility source or genuine prior journals changed")
    verify_hash_map(compat["candidate_inputs"],ROOT,"Crown current input")
    if compat["results"]["reference"]!=compat["results"]["candidate"] or compat["results"]["reference"].get("result")!="PASS":
        raise ValueError("Crown compatibility populations disagree")
    for name in ("receipt.json","final003-journals.bin","reference.log","candidate.log","driver.cpp"):
        copy(crown/name,OUT/"evidence/crown-compatibility"/name)
    measurements=benchmark_dependencies()
    ray_dependency=ray_setup_dependency()
    ray=ROOT/"build/ray-setup"
    ray_receipt=json.loads((ray/"build-receipt.json").read_text())
    for name in [*ray_receipt["outputs"],"build-receipt.json"]:
        copy(ray/name,OUT/"evidence/ray-setup"/name)
    atlas()
    # Exact witness outputs and raw inputs remain separately inspectable.
    for folder in sorted(NATIVE.glob("*-captures")):
        for path in sorted(folder.glob("*")):
            if path.suffix in (".json",".csv",".jsonl"):
                copy(path,OUT/"evidence"/folder.name/path.name)
    for path in sorted(NATIVE.glob("*.log")):copy(path,OUT/"evidence/native-logs"/path.name)
    for path in sorted((ROOT/"build/benchmarks").rglob("*")):
        if path.is_file() and path.suffix in (".json",".csv",".md",".log",".patch"):copy(path,OUT/"evidence/benchmarks"/path.relative_to(ROOT/"build/benchmarks"))
    for path in sorted((ROOT/"build/mesa-cache").rglob("*")):
        if path.is_file() and path.suffix in (".json",".csv",".md",".log",".patch"):copy(path,OUT/"evidence/mesa-cache"/path.name)
    # Sideworld keeps raw PPMs, so the original native receipt still verifies.
    side=NATIVE/"sideworld-qualify_expeditions-captures"
    try:
        run([sys.executable,"sideworld/run_expeditions.py","--existing","--keep-raw","--output",side])
    finally:
        # Preserve complete-journey producer receipts and diagnostic logs even
        # when generation fails. No successful media receipt is written on failure.
        for path in sorted(side.rglob("*")):
            if path.is_file() and path.suffix in (".png",".gif",".mp4",".json",".csv",".zip",".log"):
                copy(path,OUT/"sideworld"/path.relative_to(side))
    flight=OUT/"flight"
    run([sys.executable,"aviator/run_expedition_evidence.py","--output",flight,"--emit-previews"])
    # Research executables are build intermediates; their compiled inputs and
    # command lines remain in the producer receipt and native artifact.
    shutil.rmtree(flight/"bin")
    for scene in (3,7):
        run(["ffmpeg","-y","-loglevel","error","-sseof","-10","-i",flight/f"aviator-{scene}-keys.mp4",
             "-filter_complex","fps=30,split[a][b];[a]palettegen=stats_mode=full[p];[b][p]paletteuse=dither=none",
             "-loop","0",flight/f"aviator-{scene}-approach.gif"])
    mesa=OUT/"mesa";mesa.mkdir()
    executable=ROOT/"build/record-mesa"
    run(["g++","-std=c++17","-O2","-fno-fast-math","-ffp-contract=off",
         "isometric/capture_expedition.cpp","isometric/isometric.cpp","-o",executable])
    for scene in (1,3):
        trace=NATIVE/f"isometric-test_expedition-captures/mesa-{scene}-keyboard.csv"
        encode([executable,scene,trace,mesa/f"mesa-{scene}-frames.jsonl"],
               mesa/f"mesa-{scene}.mp4",10,"rgb",mesa/f"mesa-{scene}.log")
    run([sys.executable,"research/volumetric/render_review.py","--native",NATIVE,"--output",OUT/"cave","--print-png-base64"])
    # New complete journeys use production input dispatch, including ordinary
    # stationary look-arounds so the genuine cave volume is visible in context.
    executable=ROOT/"build/record-frontiers"
    run(["g++","-std=c++17","-O2","-pthread","-fno-fast-math","-ffp-contract=off","-DTANGENT_ONLY=1","-I.","-Ivendor/visions/include",
         "cavern/record_frontiers.cpp","cavern/cavern.cpp","common/engine.cpp","sideworld/sideworld.cpp","-o",executable])
    for app in ("sideworld","cavern"):
        for alternate in ((0,1,2) if app=="cavern" else (0,1)):
            folder=OUT/"frontiers"/(app+"-"+str(alternate));folder.mkdir(parents=True)
            encode([executable,app,alternate,folder],folder/"complete-journey.mp4",15,"rgb",folder/"producer.log")
            images=[]
            for raw in sorted(folder.glob("view-*.ppm"),key=lambda p:int(p.stem.split("-")[-1])):
                target=raw.with_suffix(".png");png(raw,target);images.append(target);raw.unlink()
            sheet=Image.new("RGB",(960,260*((len(images)+2)//3)),(8,17,28));draw=ImageDraw.Draw(sheet)
            for i,path in enumerate(images):
                x=(i%3)*320;y=(i//3)*260
                with Image.open(path) as im:sheet.paste(im,(x,y+20))
                draw.text((x+5,y+4),app+" / "+path.stem,fill=(220,238,232))
            sheet.save(folder/"contact-sheet.png")
            frame_rows=list(csv.DictReader((folder/"frame-phases.csv").open()));tick_rows=list(csv.DictReader((folder/"tick-phases.csv").open()))
            def summary(values):
                values=sorted(values);return {"count":len(values),"p50":statistics.median(values),"p95":values[min(len(values)-1,int(len(values)*.95))],"p99":values[min(len(values)-1,int(len(values)*.99))]}
            measured={"scope":"Shared hosted native CPU only; prepare/rows exclude encoding, hashing, display transfer and worker sync; no physical FPS claim","host":platform.platform(),"tick_us":summary([float(r["tick_us"]) for r in tick_rows]),"frame_cohorts":{}}
            for cohort in ("moving","stationary"):
                selected=[r for r in frame_rows if (float(r["travel_cells"])>0)==(cohort=="moving")]
                if selected:measured["frame_cohorts"][cohort]={phase:summary([float(r[phase]) for r in selected]) for phase in ("prepare_us","rows_us")}
            (folder/"host-timings.json").write_text(json.dumps(measured,indent=2)+"\n")
    target=ROOT/"build/cavern-target";target_receipt=json.loads((target/"receipt.json").read_text())
    if target_receipt.get("commit")!=git_value("rev-parse","HEAD") or target_receipt.get("tree")!=git_value("rev-parse","HEAD^{tree}") or target_receipt.get("status")!="PASS":raise ValueError("Cave target-object receipt is stale")
    verify_hash_map(target_receipt["inputs"],ROOT,"cave target input");verify_hash_map(target_receipt["outputs"],target,"cave target output")
    for path in sorted(target.iterdir()):
        if path.is_file():copy(path,OUT/"evidence/cavern-target"/path.name)
    stripe=ROOT/"build/stripe-comparison"
    stripe_report=json.loads((stripe/"report.json").read_text())
    if stripe_report.get("candidate_commit")!=git_value("rev-parse","HEAD") or stripe_report.get("status")!="PASS" or stripe_report.get("raw_csv_sha256")!=digest(stripe/"abba.csv"):raise ValueError("Aviator comparator is not exact-source qualified")
    for name,value in stripe_report["source_inputs"].items():
        if name.startswith("candidate/") and digest(ROOT/name.removeprefix("candidate/"))!=value:raise ValueError("Aviator comparator input changed")
    for path in sorted(stripe.glob("*")):
        if path.suffix in (".json",".csv",".log"):copy(path,OUT/"evidence/stripe-comparison"/path.name)
    replays=[]
    for name in ("tideworks-bridge-return","tideworks-lower-return"):
        replays.append(input_json(NATIVE/"sideworld-test_frontier-captures"/(name+"-keys.csv"),1,8,"keys"))
    for scene in range(3,8):
        replays.append(input_json(NATIVE/f"aviator-test_expedition-captures/sector-{scene}-keys.csv",0,scene,"keys"))
        replays.append(input_json(NATIVE/f"aviator-test_touch_expedition-captures/sector-{scene}-pointer.csv",0,scene,"pointer"))
        for variant in ("","-exploration"):
            replays.append(input_json(side/f"scene-{scene}{variant}-keys.csv",1,scene,"keys"))
            replays.append(input_json(side/f"scene-{scene}{variant}-pointer.csv",1,scene,"pointer"))
    for kind in ("keys","pointer"):replays.append(input_json(side/f"scene-6-high-road-{kind}.csv",1,6,kind))
    for scene in range(4):
        for kind in ("keyboard","pointer"):
            replays.append(input_json(NATIVE/f"isometric-test_expedition-captures/mesa-{scene}-{kind}.csv",2,scene,"keys" if kind=="keyboard" else kind))
    (OUT/"replays/INDEX.json").write_text(json.dumps(replays,indent=2)+"\n")
    # The packaged gallery uses PNG/MP4; raw source frames are in native artifact.
    for path in flight.glob("*.ppm"):path.unlink()
    gallery(replays)
    if sources()!=initial:raise ValueError("Source changed during evidence generation")
    outputs={p.relative_to(OUT).as_posix():digest(p) for p in sorted(OUT.rglob("*")) if p.is_file()}
    receipt={"format":1,"target":"media","commit":git_value("rev-parse","HEAD"),"tree":git_value("rev-parse","HEAD^{tree}"),
        "dirty":bool(git_value("status","--porcelain","--",".")),"inputs":initial,
        "source_sha256":hashlib.sha256(json.dumps(initial,sort_keys=True).encode()).hexdigest(),"outputs":outputs,
        "compiler":subprocess.check_output(["g++","--version"],text=True).splitlines()[0],"commands":COMMANDS,
        "dependency":dependency,"benchmark_dependencies":measurements,"ray_setup_dependency":ray_dependency,
        "utc":time.strftime("%Y-%m-%dT%H:%M:%SZ",time.gmtime()),"physical_operations":[]}
    (OUT/"build-receipt.json").write_text(json.dumps(receipt,indent=2)+"\n")
    print(json.dumps({"source":receipt["commit"],"files":len(outputs),"replays":len(replays),
         "videos":len(list(OUT.rglob("*.mp4"))),"source_bound":True,"physical":"NOT RUN"}))

if __name__=="__main__":main()
