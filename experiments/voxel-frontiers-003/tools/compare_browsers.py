#!/usr/bin/env python3
"""Compare independently extracted offline runtimes by native pixels and states."""
import argparse,hashlib,json
from pathlib import Path
from PIL import Image
P=argparse.ArgumentParser(description=__doc__)
P.add_argument("--reports",type=Path,nargs="+",required=True)
P.add_argument("--media",type=Path,required=True)
P.add_argument("--output",type=Path,required=True)
a=P.parse_args()
reports=[]
for folder in a.reports:
    value=json.loads((folder/"browser-qualification.json").read_text())
    assert value["all_passed"] and value["qualification_scope"]=="full",(folder,value.get("error"))
    assert not value["http_requests"] and not value["page_errors"] and not value["console_errors"]
    reports.append((folder,value))
first=reports[0][1];source=first["build_receipt"]["commit"]
for folder,value in reports:
    assert value["build_receipt"]["commit"]==source
    assert value["build_receipt"]["source_sha256"]==first["build_receipt"]["source_sha256"]
    assert value["tested_web_files"]["tangents.js"]==first["tested_web_files"]["tangents.js"]
names=sorted(name for name in first["captures"] if name.endswith("-320x240.png"))
assert len(names)>=60
stable=("mode","scene","seed","ticks","x","y","z","heading","pitch","speed","clearance","collected","total","complete","collisions")
results=[]
for name in names:
    pixels=None;state=None
    for folder,value in reports:
        entry=value["captures"][name]
        current={k:entry["status"][k] for k in stable}
        with Image.open(folder/name) as im:
            assert im.size==(320,240);raw=im.convert("RGB").tobytes()
        if pixels is None:pixels,state=raw,current
        assert raw==pixels,("cross-runtime pixels",folder,name)
        assert current==state,("cross-runtime state",folder,name)
    results.append({"name":name,"rgb_sha256":hashlib.sha256(pixels).hexdigest(),"state":state})
native=[]
for mode,total in ((0,8),(1,9),(2,4)):
    for scene in range(1 if mode==2 else 3,total):
        browser=reports[0][0]/f"mode{mode}-scene{scene}-opening-320x240.png"
        host=a.media/"atlas"/f"mode{mode}-scene{scene}.png"
        with Image.open(browser) as im:bp=im.convert("RGB").tobytes()
        with Image.open(host) as im:hp=im.convert("RGB").tobytes()
        assert bp==hp,("native/browser opening pixels",mode,scene)
        native.append({"mode":mode,"scene":scene,"rgb_sha256":hashlib.sha256(bp).hexdigest()})
output={"result":"PASS","source_commit":source,"runtimes":[{"path":str(p),"browser":v["browser"],"version":v["browser_version"],"user_agent":v["user_agent"]} for p,v in reports],
        "cross_runtime_exact_frames":len(results),"native_browser_exact_openings":len(native),
        "captures":results,"native":native,"scope":"actual decoded320x240 RGB pixels and deterministic state; not compressed PNG byte identity or device timing"}
a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(output,indent=2)+"\n")
print(json.dumps({k:v for k,v in output.items() if k not in ("captures","native")}))
