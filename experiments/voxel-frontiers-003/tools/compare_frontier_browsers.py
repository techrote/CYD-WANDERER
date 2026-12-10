#!/usr/bin/env python3
"""Compare all new journeys by actual canvas samples, final pixels and authority."""
import argparse,hashlib,json
from pathlib import Path
from PIL import Image
p=argparse.ArgumentParser(description=__doc__);p.add_argument('--reports',nargs='+',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
reports=[(folder,json.loads((folder/'report.json').read_text())) for folder in a.reports];first=reports[0][1];results=[]
for folder,value in reports:
 assert value['status']=='PASS' and not value['http_requests'] and not value['page_errors']
 assert value['build_receipt']['commit']==first['build_receipt']['commit'] and value['build_receipt']['source_sha256']==first['build_receipt']['source_sha256']
 for module in ('tangents.js','cavern.js'):assert value['web_files'][module]==first['web_files'][module]
 assert len(value['routes'])==4
for i,route in enumerate(first['routes']):
 pixels=None;state=None
 for folder,value in reports:
  r=value['routes'][i];assert r['name']==route['name'] and r['trace_sha256']==route['trace_sha256'] and r['samples']==route['samples'],('new intermediate authority/pixel mismatch',folder,route['name'])
  current={k:r['browser_final'][k] for k in ('ticks','x','y','z','heading','pitch','speed','complete')}
  with Image.open(folder/r['native_pixel_file']) as im:
   assert im.size==(320,240);raw=im.convert('RGB').tobytes()
  if pixels is None:pixels,state=raw,current
  assert pixels==raw and state==current,('new final native canvas/state mismatch',folder,route['name'])
 results.append({'name':route['name'],'ticks':route['ticks'],'intermediate_exact_samples':len(route['samples']),'final_rgb_sha256':hashlib.sha256(pixels).hexdigest(),'final_state':state})
result={'status':'PASS','source_commit':first['build_receipt']['commit'],'runtimes':[{'path':str(f),'browser':r['browser'],'user_agent':r['user_agent']} for f,r in reports],'routes':results,'scope':'Actual compiled C++ WASM, DOM-keyboard full journeys, unscaled320x240 canvas pixels and deterministic state; no target timing claim'}
a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result))
