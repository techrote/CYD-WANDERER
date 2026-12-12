#!/usr/bin/env python3
"""Make an offline registered RGB565 viewer from actual host-rendered frames."""
import argparse
import base64
import csv
import hashlib
import io
import json
from pathlib import Path
import numpy as np
from PIL import Image

def digest(data):
    return hashlib.sha256(data).hexdigest()

def png(array):
    out = io.BytesIO()
    Image.fromarray(array).save(out, format="PNG", optimize=True)
    return "data:image/png;base64,"+base64.b64encode(out.getvalue()).decode()

def rgb(frame):
    x = frame.astype(np.uint32)
    return np.stack((((x>>11)&31)*255//31, ((x>>5)&63)*255//63, (x&31)*255//31),axis=-1).astype(np.uint8)

def pair(reference, candidate, metadata, name):
    different = reference != candidate
    a, b = rgb(reference), rgb(candidate)
    delta = np.abs(a.astype(np.int16)-b.astype(np.int16))
    mask = np.zeros((240,320,3),dtype=np.uint8)
    mask[different] = (255,45,193)
    return {"name":name, "metadata":metadata, "reference":png(a), "candidate":png(b),
            "difference":png(mask), "changed":int(different.sum()), "samples":76800,
            "max_channel_error_8bit":int(delta.max()),
            "reference_rgb565_sha256":digest(reference.astype('<u2').tobytes()),
            "candidate_rgb565_sha256":digest(candidate.astype('<u2').tobytes())}

def read_frames(folder):
    data = (folder/"frames.rgb565").read_bytes()
    if len(data) % (320*240*2):
        raise ValueError("Not a whole number of native RGB565 frames: "+str(folder))
    frames = np.frombuffer(data,dtype='<u2').reshape(-1,240,320)
    rows = list(csv.DictReader((folder/"frames.csv").open()))
    if len(rows) != len(frames):
        raise ValueError("CSV and frame count differ: "+str(folder))
    return frames, rows, {"rgb565_sha256":digest(data), "frames":len(frames),
                         "csv_sha256":digest((folder/"frames.csv").read_bytes())}

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--reference",type=Path,required=True)
    p.add_argument("--candidate",type=Path,required=True)
    p.add_argument("--worst-reference",type=Path,required=True)
    p.add_argument("--worst-candidate",type=Path,required=True)
    p.add_argument("--max-depth-reference",type=Path,required=True)
    p.add_argument("--max-depth-candidate",type=Path,required=True)
    p.add_argument("--benchmark-reference",type=Path,required=True)
    p.add_argument("--benchmark-candidate",type=Path,required=True)
    p.add_argument("--atlas-captures",type=Path,required=True)
    p.add_argument("--atlas-benchmark-reference",type=Path,required=True)
    p.add_argument("--atlas-benchmark-candidate",type=Path,required=True)
    p.add_argument("--video",type=Path,required=True)
    p.add_argument("--out",type=Path,required=True)
    args=p.parse_args()
    reference, rows, ar=read_frames(args.reference)
    candidate, cr, br=read_frames(args.candidate)
    if len(reference) != len(candidate):raise ValueError("Paired frame counts differ")
    cases=[]
    for a,b,ra,rb in zip(reference,candidate,rows,cr):
        for key in ("name","state","scene_hash","save_hash"):
            if ra[key] != rb[key]:raise ValueError("Unregistered pair: "+key)
        metadata={key:ra.get(key) for key in ("case","scene","fixture","geometry","range","hud","ticks")}
        cases.append(pair(a,b,metadata,ra['name']))
    benchmark_reference={int(r['case']):r for r in csv.DictReader(args.benchmark_reference.open())}
    benchmark_candidate={int(r['case']):r for r in csv.DictReader(args.benchmark_candidate.open())}
    stress_sources={}
    for name, ref_folder, candidate_folder, number, changed, note in (
        ('worst_yaw',args.worst_reference,args.worst_candidate,734,307,
         'Yaw pi/4 silhouette stress: 217 hit metadata differences. The depth audit below compares actual selected surfaces.'),
        ('max_depth',args.max_depth_reference,args.max_depth_candidate,800,7,
         'Maximum campaign depth difference, on the original high-speed route after 90 setup ticks. The camera, state, save, RGB and selected-hit hashes match benchmark case 800.')
    ):
        wa,wr,war=read_frames(ref_folder)
        wb,wbr,wbrc=read_frames(candidate_folder)
        if len(wa)!=1 or len(wb)!=1:raise ValueError('Stress capture must contain one frame')
        for key in ('state_hash','scene_hash','save_hash','x','feet','z','heading','pitch','speed'):
            if wr[0][key]!=wbr[0][key]:raise ValueError('Unregistered stress pair: '+key)
        registration=json.loads((candidate_folder/'benchmark-registration.json').read_text())
        for arm,row,benchmark in (('reference',wr[0],benchmark_reference[number]),('mesh',wbr[0],benchmark_candidate[number])):
            proof=registration[arm]
            if proof['benchmark_case']!=number or not all(proof['field_equality'].values()):
                raise ValueError('Stress capture does not match benchmark')
            for capture_key,benchmark_key in (('state_hash','state'),('scene_hash','scene_hash'),('save_hash','save_hash'),
                                               ('rgb_hash','rgb_hash'),('tick','ticks'),('actual_hit_hash','actual_hit_hash'),('oracle_hit_hash','oracle_hit_hash')):
                if row[capture_key]!=benchmark[benchmark_key]:
                    raise ValueError('Independent stress registration failed: '+capture_key)
        metadata={'case':number,'note':note,'pose':{k:wr[0][k] for k in ('x','feet','z','heading','pitch','speed')},
                  'state_hash':wr[0]['state_hash'],'scene_hash':wr[0]['scene_hash'],'save_hash':wr[0]['save_hash']}
        item=pair(wa[0],wb[0],metadata,'Worst yaw: case 734' if number==734 else 'Maximum depth error: case 800')
        if item['changed']!=changed:raise ValueError('Unexpected registered RGB result')
        da=np.fromfile(ref_folder/'depth.f32',dtype='<f4').reshape(240,320)
        db=np.fromfile(candidate_folder/'depth.f32',dtype='<f4').reshape(240,320)
        if not np.isfinite(da).all() or not np.isfinite(db).all():raise ValueError('Nonfinite depth capture')
        depth_delta=np.abs(da-db)
        metadata['depth_changed_above_0_0005_cell']=int((depth_delta>.0005).sum())
        metadata['maximum_depth_difference_cells']=float(depth_delta.max())
        grey=lambda d:np.repeat(np.clip(d*255/128,0,255).astype(np.uint8)[...,None],3,axis=-1)
        depth_mask=np.zeros((240,320,3),dtype=np.uint8);depth_mask[depth_delta>.0005]=(255,45,193)
        item['depth_panel']=png(np.concatenate((grey(da),grey(db),depth_mask),axis=1))
        cases.append(item)
        stress_sources[name]={'reference':war,'candidate':wbrc,'benchmark_registration':registration,
                             'reference_depth_sha256':digest((ref_folder/'depth.f32').read_bytes()),
                             'candidate_depth_sha256':digest((candidate_folder/'depth.f32').read_bytes())}
    atlas_reference={int(r['case']):r for r in csv.DictReader(args.atlas_benchmark_reference.open())}
    atlas_candidate={int(r['case']):r for r in csv.DictReader(args.atlas_benchmark_candidate.open())}
    atlas_sources={}
    for number,label,expected in ((18,'spawn',0),(66,'upper overlap',0),(138,'steep pitch',0),(182,'yaw boundary',58)):
        aa,arr,aar=read_frames(args.atlas_captures/f'case-{number:03d}-original')
        ab,abr,abrp=read_frames(args.atlas_captures/f'case-{number:03d}-mesh')
        if len(aa)!=1 or len(ab)!=1:raise ValueError('Atlas capture must contain one frame')
        for row,benchmark in ((arr[0],atlas_reference[number]),(abr[0],atlas_candidate[number])):
            for key in ('case','name','scene','fixture','geometry','range','hud','ticks','state','scene_hash','save_hash','rgb_hash','actual_hit_hash','oracle_hit_hash'):
                if row[key]!=benchmark[key]:raise ValueError('Atlas benchmark registration failed: '+key)
        for key in ('case','name','scene','fixture','geometry','range','hud','ticks','state','scene_hash','save_hash'):
            if arr[0][key]!=abr[0][key]:raise ValueError('Unregistered Atlas pair: '+key)
        row=atlas_candidate[number]
        metadata={key:row[key] for key in ('case','scene','fixture','geometry','range','hud','ticks')}
        metadata.update({'hit_metadata_differences':int(row['hit_mismatches']),
                         'maximum_depth_difference_cells':float(row['max_depth_error']),
                         'note':'Actual Roofed Atlas scene; both capture arms join the frozen full Atlas benchmark.'})
        item=pair(aa[0],ab[0],metadata,f'Atlas {label}: case {number}')
        if item['changed']!=expected:raise ValueError('Unexpected Atlas RGB result')
        cases.append(item);atlas_sources[str(number)]={'reference':aar,'candidate':abrp}
    sources={"reference":ar,"candidate":br,"stress_captures":stress_sources,"atlas_captures":atlas_sources,
             "full_benchmark_reference_csv_sha256":digest(args.benchmark_reference.read_bytes()),
             "full_benchmark_candidate_csv_sha256":digest(args.benchmark_candidate.read_bytes()),
             "atlas_benchmark_reference_csv_sha256":digest(args.atlas_benchmark_reference.read_bytes()),
             "atlas_benchmark_candidate_csv_sha256":digest(args.atlas_benchmark_candidate.read_bytes()),
             "video_sha256":digest(args.video.read_bytes()),
             "candidate_capture_equivalent_public_source":"c62a30a70f0056e81139533f0137b473a11d7735",
             "final_joined_source_with_qualified_equal_output":"f0a900e203e4637c278364235f9fdef39a9852ea",
             "capture_kind":"Host output, fresh native RGB565, no board/emulator FPS claim",
             "video_playback":"10 frames/s illustrative playback; not rendering performance"}
    data=json.dumps({"cases":cases,"sources":sources},separators=(',',':')).replace('</','<\\/')
    video="data:video/mp4;base64,"+base64.b64encode(args.video.read_bytes()).decode()
    html=HTML.replace("__DATA__",data).replace("__VIDEO__",video)
    args.out.parent.mkdir(parents=True,exist_ok=True)
    args.out.write_text(html)
    (args.out.with_suffix('.manifest.json')).write_text(json.dumps({"sources":sources,
        "cases":[{k:v for k,v in c.items() if k not in ('reference','candidate','difference','depth_panel')} for c in cases],
        "viewer_sha256":digest(html.encode()),"physical_operations":[]},indent=2)+"\n")
    print(json.dumps({"cases":len(cases),"viewer_bytes":args.out.stat().st_size,
                      "worst_rgb_changed_pixels":max(c['changed'] for c in cases),"physical_run":False}))

HTML = r'''<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Roofed Lab 001 — native pixel review</title>
<style>
:root{color-scheme:dark;font:16px/1.5 system-ui,sans-serif;background:#0c141d;color:#ecf1f5}
*{box-sizing:border-box}body{max-width:1140px;margin:auto;padding:28px}h1{font-size:clamp(25px,4vw,39px);line-height:1.15;margin:.4em 0}
h2{font-size:23px;margin:1.6em 0 .6em}p{max-width:83ch;color:#c4d1dc}a{color:#7dd8ea}.eyebrow{color:#7dd8ea;font-size:13px;letter-spacing:.1em}
.notice{background:#142532;border-left:4px solid #69cbda;padding:12px 16px;max-width:none}.controls{display:flex;gap:12px;flex-wrap:wrap;align-items:center;margin:20px 0 12px}
select,button{font:inherit;border:1px solid #405461;border-radius:6px;padding:9px 12px;background:#182633;color:#ecf1f5}select{max-width:100%;flex:1;min-width:220px}button[aria-pressed=true]{background:#27586b;border-color:#7dd8ea}
.stage{display:grid;grid-template-columns:minmax(0,2fr) minmax(240px,1fr);gap:22px;align-items:start}.viewport{position:relative;width:100%;aspect-ratio:4/3;background:#000;border:1px solid #526673;overflow:hidden}
.viewport img{position:absolute;inset:0;width:100%;height:100%;image-rendering:pixelated}.front{clip-path:inset(0 50% 0 0)}.divider{position:absolute;top:0;bottom:0;left:50%;border-left:2px solid #fff;pointer-events:none}
.labels{display:flex;justify-content:space-between;color:#a8c1d3;font-size:13px;margin:6px 0}input[type=range]{width:100%;accent-color:#73d8e3}aside{background:#13202c;border:1px solid #304756;border-radius:9px;padding:16px}aside p{margin:.4em 0}
.number{font-size:30px;color:#7dd8ea;font-weight:650}.small{font-size:13px;color:#adc0cf}.metadata{font:12px/1.6 ui-monospace,monospace;overflow-wrap:anywhere;white-space:pre-wrap;color:#becbd6}video{width:100%;background:#000;border:1px solid #304756}
details{margin:18px 0;padding:12px;border:1px solid #304756;border-radius:7px}summary{cursor:pointer;color:#9ee1ec}.facts{display:grid;grid-template-columns:repeat(3,1fr);gap:14px}.fact{padding:16px;background:#13202c;border-radius:7px}.fact strong{display:block;color:#a4e4ec}
.depth-panel{width:100%;image-rendering:pixelated;border:1px solid #304756}.depth-labels{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;font-size:12px;color:#adc0cf;text-align:center}
@media(max-width:720px){body{padding:16px}.stage,.facts{grid-template-columns:1fr}aside{margin-top:0}}
</style>
<header><div class="eyebrow">CYD-WANDERER · ROOFED RENDERING LAB 001 · DRAFT / HOLD</div>
<h1>Inspect the native pixels.</h1><p>Original DDA and an independent surface mesh, registered to the same scene, camera, movement state and save state. Every image here contains 320×240 fresh RGB565 samples.</p>
<p class="notice"><strong>Host captures only.</strong> The viewer and the 10fps walkthrough do not show ESP32 throughput or optical latency. The mesh has a different numerical rasterization; it is not certified as pixel-exact. The final report retains its boundary and depth counterexamples.</p></header>
<div class="controls"><label for="pose">Pose</label><select id="pose"></select><button id="previous" aria-label="Previous pose">←</button><button id="next" aria-label="Next pose">→</button></div>
<div class="controls" id="modes"><button data-mode="wipe" aria-pressed="true">Wipe</button><button data-mode="reference" aria-pressed="false">Reference</button><button data-mode="candidate" aria-pressed="false">Mesh</button><button data-mode="difference" aria-pressed="false">Differences</button></div>
<section class="stage"><div><div class="viewport"><img id="back" alt="Original DDA reference"><img id="front" class="front" alt="Independent mesh comparison"><div id="divider" class="divider"></div></div><div class="labels"><span id="leftLabel">Mesh</span><span id="rightLabel">Original DDA</span></div><label class="small" for="wipe">Move the registered comparison boundary</label><input id="wipe" type="range" min="0" max="100" value="50"></div>
<aside><div class="small">Changed RGB565 samples</div><div class="number" id="count"></div><p id="fraction"></p><p class="small" id="channel"></p><p class="small">Magenta marks every unequal native sample. Black means equality. Display scaling uses nearest pixels.</p><hr><div id="metadata" class="metadata"></div></aside></section>
<section id="depthSection" hidden><h2>Recorded depth counterexample</h2><p class="small">Reference and mesh use the same fixed 0–128-cell greyscale. Magenta marks depth differences above 0.0005 cell. These are selected-hit depths, not inferred from image colour.</p><div class="depth-labels"><span>Reference depth</span><span>Mesh depth</span><span>Depth differences</span></div><img id="depthPanel" class="depth-panel" alt="Registered reference depth, mesh depth and depth differences"></section>
<div class="facts"><div class="fact"><strong>Roofs and overlap</strong><span class="small">Select the real Atlas upper and steep views, or the separately labelled stacked fixture. Both visible passages must survive pitch and occlusion.</span></div><div class="fact"><strong>Diagonal stress</strong><span class="small">Case 734 has 307 differing pixels. Case 800 has only seven, yet its largest depth difference is 22.44 cells.</span></div><div class="fact"><strong>Motion</strong><span class="small">The walkthrough uses the original tick/collision rules, followed by a stationary hold.</span></div></div>
<h2>Registered moving sequence</h2><p>Left: DDA reference. Centre: mesh. Right: unequal pixels. The encoded 10 fps playback is illustrative. It is independent of the measured render time and does not imply a playable device frame rate.</p>
<video controls preload="metadata"><source src="__VIDEO__" type="video/mp4"></video>
<details><summary>Source and dataset custody</summary><p>The captured guarded mesh and its later cached/strip optimization have equal RGB565 output in the recorded comparison. The serial checkpoint is <a href="https://github.com/techrote/CYD-WANDERER/commit/c62a30a70f0056e81139533f0137b473a11d7735">c62a30a</a>; the final source with independently qualified serial/joined output is <a href="https://github.com/techrote/CYD-WANDERER/commit/f0a900e203e4637c278364235f9fdef39a9852ea">f0a900e</a>. See the final report for qualification, firmware hashes and limitations.</p><pre id="sources" class="metadata"></pre></details>
<footer class="small">No hardware access, flash, release promotion or mainline merge. The inherited unbounded driver/worker waits remain an unresolved mandatory HOLD gate.</footer>
<script type="application/json" id="dataset">__DATA__</script>
<script>
'use strict';const data=JSON.parse(document.getElementById('dataset').textContent),byId=id=>document.getElementById(id),pose=byId('pose');let mode='wipe';
data.cases.forEach((c,i)=>{const o=document.createElement('option');o.value=i;o.textContent=c.name;pose.append(o)});
function update(){const c=data.cases[Number(pose.value)];byId('back').src=c.reference;byId('front').src=mode==='difference'?c.difference:c.candidate;byId('front').style.display=mode==='reference'?'none':'block';byId('front').style.clipPath=mode==='wipe'?`inset(0 ${100-Number(byId('wipe').value)}% 0 0)`:'none';byId('divider').style.display=mode==='wipe'?'block':'none';byId('divider').style.left=byId('wipe').value+'%';byId('wipe').disabled=mode!=='wipe';byId('leftLabel').textContent=mode==='reference'?'Original DDA':mode==='difference'?'Unequal samples':mode==='candidate'?'Mesh':'Mesh';byId('rightLabel').textContent=mode==='wipe'?'Original DDA':'';byId('count').textContent=c.changed.toLocaleString()+' / 76,800';byId('fraction').textContent=(100*c.changed/76800).toFixed(4)+'% of this frame';byId('channel').textContent='Largest expanded 8-bit channel difference: '+c.max_channel_error_8bit;byId('metadata').textContent=JSON.stringify(c.metadata,null,2);byId('depthSection').hidden=!c.depth_panel;if(c.depth_panel)byId('depthPanel').src=c.depth_panel;document.querySelectorAll('[data-mode]').forEach(b=>b.setAttribute('aria-pressed',b.dataset.mode===mode));}
pose.addEventListener('change',update);byId('wipe').addEventListener('input',update);byId('previous').onclick=()=>{pose.value=(Number(pose.value)+data.cases.length-1)%data.cases.length;update()};byId('next').onclick=()=>{pose.value=(Number(pose.value)+1)%data.cases.length;update()};document.querySelectorAll('[data-mode]').forEach(b=>b.onclick=()=>{mode=b.dataset.mode;update()});byId('sources').textContent=JSON.stringify(data.sources,null,2);update();
</script></html>'''

if __name__ == '__main__':main()
