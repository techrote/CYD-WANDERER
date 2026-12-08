#!/usr/bin/env python3
"""Produce reviewable images from actual native RGB565-derived PPM captures."""
import base64
import json
from pathlib import Path
from PIL import Image, ImageDraw

ROOT=Path(__file__).resolve().parents[1]
native=ROOT/"build/native"
out=ROOT/"build/visual-review"
out.mkdir(parents=True,exist_ok=True)
chosen=[]
for mode in range(3):
    for scene in range(1 if mode==2 else 3,4 if mode==2 else 8):
        candidates=[native/"lab"/f"mode{mode}-scene{scene}.ppm"]
        if mode==0:candidates+=[native/"aviator-test_aviator-captures"/f"aviator-{scene}-opening.ppm"]
        if mode==1:candidates+=[native/"sideworld-qualify_expeditions-captures"/f"scene-{scene}-opening.ppm"]
        if mode==2:candidates+=[native/"isometric-test_expedition-captures"/f"mesa-{scene}-start.ppm"]
        path=next((p for p in candidates if p.is_file()),None)
        if path:chosen.append((f"mode{mode}-scene{scene}",path))
if not chosen:raise SystemExit("No real native captures available")
atlas=Image.new("RGB",(960,260*((len(chosen)+2)//3)),(9,18,28))
draw=ImageDraw.Draw(atlas)
for i,(label,path) in enumerate(chosen):
    with Image.open(path) as im:
        if im.size!=(320,240):raise ValueError("Native capture dimensions changed")
        x=(i%3)*320;y=(i//3)*260
        atlas.paste(im,(x,y+20));draw.text((x+6,y+5),label,fill=(220,235,231))
        single=out/(label+".png");im.save(single)
        print("VISUAL_PREVIEW "+label+" "+base64.b64encode(single.read_bytes()).decode())
atlas.save(out/"native-atlas.png")
print(json.dumps({"captures":len(chosen),"source":"actual C++ RGB565 native rows","physical":"NOT RUN"}))
