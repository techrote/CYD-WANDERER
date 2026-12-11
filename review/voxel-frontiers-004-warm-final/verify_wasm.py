#!/usr/bin/env python3
"""Replay the selected view trace through the actual extracted normal Firefox page."""
from pathlib import Path
import argparse,base64,csv,hashlib,json,struct,zlib
from playwright.sync_api import sync_playwright
def sha(data):return hashlib.sha256(data).hexdigest()
def chunk(kind,data):return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data)&0xffffffff)
def png(rgb):
 raw=b''.join(b'\0'+rgb[y*960:(y+1)*960] for y in range(240))
 return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',320,240,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(raw,9))+chunk(b'IEND',b'')
p=argparse.ArgumentParser();p.add_argument('web',type=Path);p.add_argument('native',type=Path);p.add_argument('output',type=Path);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
expected=json.loads((a.native/'receipt.json').read_text())
rows=[[float(r['turn']),float(r['drive']),float(r['pitch']),int(r['held']),int(r['pressed'])] for r in csv.DictReader((a.native/'ordinary-input.csv').open())]
errors=[];network=[]
with sync_playwright() as pw:
 browser=pw.firefox.launch(headless=True);page=browser.new_page(viewport={'width':1280,'height':1000})
 page.on('pageerror',lambda e:errors.append(str(e)));page.on('request',lambda r:network.append(r.url) if r.url.startswith(('http://','https://')) else None)
 page.goto((a.web.resolve()/'cavern.html').as_uri());page.wait_for_function('window.cavern?.ready')
 page.evaluate('cavern.setManual(true)');page.click('#restart');page.locator('#screen').focus()
 assert page.evaluate('cavern.status().ticks')==0
 result=page.evaluate("""({rows,views})=>{
 const lab=window.cavern,codes=['KeyA','KeyD','KeyW','KeyS','Space','KeyE','ShiftLeft','KeyC','Equal','Minus'];
 let prev=Array(10).fill(false),captures=[];
 const at=new Map(views.map(v=>[v.tick,v.view]));
 const capture=t=>{
  if(!at.has(t))return;lab.draw(1);const state=lab.status(),rgba=document.getElementById('screen').getContext('2d').getImageData(0,0,320,240).data;
  const rgb=new Uint8Array(320*240*3);for(let i=0,j=0;i<rgba.length;i+=4){rgb[j++]=rgba[i];rgb[j++]=rgba[i+1];rgb[j++]=rgba[i+2];}
  let raw='';for(let i=0;i<rgb.length;i+=16384)raw+=String.fromCharCode.apply(null,rgb.subarray(i,i+16384));
  captures.push({view:at.get(t),tick:t,state,rgb:btoa(raw)});
 };
 capture(0);
 for(let t=0;t<rows.length;++t){
  const r=rows[t],bits=r[3]|r[4],next=[r[0]<0,r[0]>0,r[1]>0,r[1]<0,!!(bits&1),!!(bits&2),!!(r[3]&4),!!(bits&8),r[2]>0,r[2]<0];
  for(let k=0;k<10;++k)if(next[k]!==prev[k])window.dispatchEvent(new KeyboardEvent(next[k]?'keydown':'keyup',{code:codes[k],bubbles:true,cancelable:true}));
  prev=next;lab.api.advance(t%3===2?16666:16667);capture(t+1);
 }
 for(let k=0;k<10;++k)if(prev[k])window.dispatchEvent(new KeyboardEvent('keyup',{code:codes[k],bubbles:true}));
 lab.sync();lab.draw(1);return {captures,status:lab.status(),url:location.href,user_agent:navigator.userAgent};
}""",{'rows':rows,'views':expected['views']})
 assert len(result['captures'])==8
 frame_map={f['view']:f for f in expected['frames']};pose_map={v['view']:v for v in expected['views']}
 for c in result['captures']:
  raw=base64.b64decode(c.pop('rgb'));ref=frame_map[c['view']];pose=pose_map[c['view']]
  assert len(raw)==230400 and sha(raw)==ref['rgb_sha256'],c['view']+' actual WASM pixels'
  assert c['state']['hash']==pose['rgb565_fnv1a'] and c['state']['ticks']==pose['tick']
  for k in ['x','y','z','heading','pitch']:assert abs(c['state'][k]-pose[k])<.0001,(c['view'],k)
  encoded=png(raw);(a.output/(c['view']+'.png')).write_bytes(encoded)
  assert sha(encoded)==ref['png_sha256']
  c.update(rgb_sha256=sha(raw),png_sha256=sha(encoded))
 page.screenshot(path=str(a.output/'normal-page-at-open-edge.png'),full_page=True)
 assert not errors and not network,(errors,network)
 result.update(result='PASS',actual_extracted_normal_page=True,test_query_parameter=False,clock='CONTROLLED ACCELERATED fixed-step DOM replay using setManual(true) and16,667/16,666us advances; NOT real-time RAF or responsiveness evidence',real_time_raf_route=False,ticks=len(rows),source_commit=expected['product_commit'],source_tree=expected['tree'],trace_sha256=sha((a.native/'ordinary-input.csv').read_bytes()),javascript_sha256=sha((a.web/'cavern.js').read_bytes()),ui_sha256=sha((a.web/'cavern-ui.js').read_bytes()),page_errors=errors,http_requests=network,physical='NOT RUN')
 browser.close()
(a.output/'RESULT.json').write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps({'result':'PASS','normal_page':True,'actual_wasm_matched_views':8,'ordinary_ticks':len(rows),'physical':'NOT RUN'}))
