#!/usr/bin/env python3
"""Ordinary DOM-keyboard + scaled DOM-pointer qualification of 003 additions."""
from __future__ import annotations
import argparse,base64,csv,hashlib,json,time
from pathlib import Path
from playwright.sync_api import sync_playwright
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def require(value,text):
 if not value:raise AssertionError(text)
def main():
 parser=argparse.ArgumentParser();parser.add_argument('--browser',choices=['firefox','chromium'],default='firefox');parser.add_argument('--web-dir',type=Path,default=ROOT/'build/web');parser.add_argument('--output',type=Path);args=parser.parse_args()
 out=args.output or ROOT/'build'/('frontier-browser-'+args.browser);out.mkdir(parents=True,exist_ok=True)
 report={'format':1,'browser':args.browser,'build_receipt':json.loads((args.web_dir/'build-receipt.json').read_text()),'script_sha256':sha(Path(__file__)),'scope':'Actual C++ WASM through DOM keyboard and scaled pointer; physical CYD not exercised','checks':[],'routes':[],'web_files':{p.name:sha(p) for p in sorted(args.web_dir.iterdir()) if p.is_file()}}
 def check(name,detail=None):report['checks'].append({'name':name,'detail':detail});print('PASS',name,flush=True)
 with sync_playwright() as p:
  browser=getattr(p,args.browser).launch(headless=True);page=browser.new_page(viewport={'width':1280,'height':1000});errors=[];http=[];page.on('pageerror',lambda e:errors.append(str(e)));page.on('request',lambda r:http.append(r.url) if r.url.startswith(('http://','https://')) else None)
  report['user_agent']=page.evaluate('navigator.userAgent');completed_journals={}
  def point(x,y):
   box=page.locator('#screen').bounding_box();scale=min(box['width']/320,box['height']/240);return (box['x']+(box['width']-320*scale)/2+x*scale,box['y']+(box['height']-240*scale)/2+y*scale)
  for app,traces in [('sideworld',[ROOT/'build/native/sideworld-test_frontier-captures/tideworks-bridge-return-keys.csv',ROOT/'build/native/sideworld-test_frontier-captures/tideworks-lower-return-keys.csv']),('cavern',[ROOT/'build/native/cavern-test_cavern-captures/cavern-upper-first-keys.csv',ROOT/'build/native/cavern-test_cavern-captures/cavern-lower-first-keys.csv',ROOT/'build/native/cavern-test_cavern-captures/cavern-crown-return-keys.csv'])]:
   for trace in traces:
    trace=trace if trace.is_file() else args.web_dir/'media/evidence'/trace.parent.name/trace.name;require(trace.is_file(),'Missing native ordinary-control trace: '+str(trace));rows=list(csv.DictReader(trace.open()));data=[{k:float(r[k]) if k in ('x','y','throttle') else int(r[k]) for k in ('x','y','throttle','held','pressed')} for r in rows]
    page.goto((args.web_dir.resolve()/('index.html' if app=='sideworld' else 'cavern.html')).as_uri()+'?test=1');page.wait_for_function('window.'+('lab' if app=='sideworld' else 'cavern')+'?.ready');
    if app=='sideworld':page.click('#frontier-start');page.click('#restart')
    page.locator('#screen').focus()
    start=time.perf_counter()
    result=page.evaluate('''({rows,app})=>{const lab=app==='sideworld'?window.lab:window.cavern,api=lab.api,codes=['KeyA','KeyD','KeyW','KeyS','Space','KeyE','ShiftLeft','KeyC','Equal','Minus'];let prev=Array(10).fill(false),samples=[];for(let t=0;t<rows.length;++t){const r=rows[t],bits=r.held|r.pressed,next=[r.x<0,r.x>0,r.y>0,r.y<0,!!(bits&1),!!(bits&2),!!(r.held&4),!!(bits&8),r.throttle>0,r.throttle<0];for(let k=0;k<10;++k)if(next[k]!==prev[k])window.dispatchEvent(new KeyboardEvent(next[k]?'keydown':'keyup',{code:codes[k],bubbles:true,cancelable:true}));prev=next;api.advance(t%3===2?16666:16667);if(t%120===0)lab.draw(1);if(t%600===0){const pixels=document.getElementById('screen').getContext('2d').getImageData(0,0,320,240).data;let h=2166136261;for(const byte of pixels)h=Math.imul(h^byte,16777619)>>>0;const s=lab.status();samples.push({tick:s.ticks,x:s.x,y:s.y,z:s.z,heading:s.heading,pitch:s.pitch,complete:s.complete,rgba_fnv1a:h});}}for(let k=0;k<10;++k)if(prev[k])window.dispatchEvent(new KeyboardEvent('keyup',{code:codes[k],bubbles:true}));lab.sync();lab.draw(1);return {status:lab.status(),samples};}''',{'rows':data,'app':app})
    samples=result['samples'];result=result['status'];require(result['complete'],'Full DOM route failed: '+str(result));last=rows[-1]
    for key,native in [('x','player_x'),('y','player_y')]+([('z','player_z')] if app=='cavern' else []):require(abs(result[key]-float(last[native]))<.00001,'Native/WASM final position mismatch '+key)
    require(result['ticks']==len(rows),'Fixed-step tick boundary mismatch');page.locator('#screen').screenshot(path=str(out/(trace.stem+'.png')));raw=page.evaluate("document.getElementById('screen').toDataURL('image/png').split(',')[1]");(out/(trace.stem+'-320x240.png')).write_bytes(base64.b64decode(raw))
    report['routes'].append({'app':app,'name':trace.stem,'samples':samples,'native_pixel_file':trace.stem+'-320x240.png','trace_sha256':sha(trace),'ticks':len(rows),'native_final':last,'browser_final':result,'elapsed_host_ms':(time.perf_counter()-start)*1000});check(app+' ordinary DOM route '+trace.stem)
    # Cancelled destructive restart must preserve the live and serialized journal.
    symbol='lab' if app=='sideworld' else 'cavern';before=page.evaluate(f'{symbol}.api.save()');handler=lambda dialog:dialog.dismiss();page.on('dialog',handler);page.click('#restart');page.remove_listener('dialog',handler);require(page.evaluate(f'{symbol}.api.save()')==before,'Cancelled restart discarded progress');check(app+' cancelled restart retains journal')
    # The actual on-canvas C++ menu must also protect the journal; it does not
    # pass through the toolbar's JavaScript confirmation dialog.
    page.locator('#screen').scroll_into_view_if_needed();page.mouse.click(*point(290,8));page.mouse.click(*point(160,110));require(page.evaluate(f'{symbol}.status().paused'),'First native restart tap unexpectedly resumed');require(page.evaluate(f'{symbol}.api.save()')==before,'First native restart tap discarded progress');page.locator('#screen').screenshot(path=str(out/(trace.stem+'-native-restart.png')));page.mouse.click(*point(160,46));require(not page.evaluate(f'{symbol}.status().paused'),'Native resume did not cancel restart');require(page.evaluate(f'{symbol}.api.save()')==before,'Native restart cancellation discarded journal');check(app+' actual scaled on-canvas restart cancellation')
    # Export/import uses the actual C++ transport; invalid CRC changes no state.
    saved=page.evaluate(f'{symbol}.api.save()');bad=saved[:20]+('0' if saved[20]!='0' else '1')+saved[21:];require(not page.evaluate(f'p=>{symbol}.api.load(p)',bad),'Corrupt journal accepted');require(page.evaluate(f'{symbol}.api.save()')==saved,'Corrupt journal mutated state');require(page.evaluate(f'p=>{symbol}.api.load(p)',saved),'Valid journal refused');completed_journals[app]=saved;check(app+' atomic CRC rejection and journal roundtrip')
  # Use the normal page, real file-input import and real localStorage. ?test=1
  # intentionally disables automatic storage, so the route tests cannot prove
  # reload persistence or rejection/overwrite policy by themselves.
  for app,payload in completed_journals.items():
   symbol='lab' if app=='sideworld' else 'cavern';filename='index.html' if app=='sideworld' else 'cavern.html';selector='#save-file' if app=='sideworld' else '#file';key='cyd-voxel-frontiers-003-progress-v1' if app=='sideworld' else 'cyd-voxel-frontiers-003-cavern-v1';kind='CYD-VOXEL-FRONTIERS-003-PROGRESS' if app=='sideworld' else 'CYD-CAVERN-003-PROGRESS'
   def ready():
    page.wait_for_function(f'window.{symbol}?.ready');page.evaluate(f'{symbol}.setManual(true);{symbol}.api.pause(1)')
   def stable(value):return value[:80]+value[88:120] if app=='sideworld' else value
   def import_file():
    page.locator(selector).set_input_files({'name':app+'-journal.json','mimeType':'application/json','buffer':json.dumps({'format':kind,'version':1,'payload':payload}).encode()});page.wait_for_function(f'{symbol}.status().complete')
   page.goto((args.web_dir.resolve()/filename).as_uri());ready();import_file();live=page.evaluate(f'{symbol}.api.save()');stored=page.evaluate('k=>localStorage.getItem(k)',key);require(stored==live and stable(live)==stable(payload),'Normal file import did not durably save exact progress')
   page.reload();ready();restored=page.evaluate(f'{symbol}.api.save()');require(stable(restored)==stable(payload) and page.evaluate(f'{symbol}.status().complete'),'Normal page reload lost completed expedition or journal state');check(app+' actual localStorage import and normal-page reload',{'checkpoint_resume':page.evaluate(f'{symbol}.status()')})
   if app=='sideworld':
    # A completed route resumes at its actual west-valve checkpoint. Operate
    # that physical mechanism through DOM input, then exercise real automatic
    # storage and a normal reload in both reversible directions.
    for expected in (3,2):
     page.click('#pause');page.locator('#screen').focus();page.keyboard.press('Space')
     page.evaluate('for(let i=0;i<2;++i)lab.api.advance(16667);lab.sync();lab.draw(1)')
     changed=page.evaluate('lab.api.save()');require(int(changed[96:98],16)==expected and page.evaluate('lab.status().complete'),'Post-ending DOM valve reversal lost its physical or historical state')
     require(page.evaluate('k=>localStorage.getItem(k)',key)==changed,'Post-ending reversal was not automatically saved')
     page.reload();ready();continued=page.evaluate('lab.api.save()');require(stable(continued)==stable(changed) and page.evaluate('lab.status().complete'),'Post-ending reversed landscape did not survive normal reload')
    check('Tideworks post-ending DOM reversals preserve automatic storage and completed-game access',{'ordinary_reversals':2,'normal_reloads':2,'switch_masks':[3,2]})
   bad=stored[:20]+('0' if stored[20]!='0' else '1')+stored[21:];page.evaluate('v=>localStorage.setItem(v.key,v.value)',{'key':key,'value':bad});page.reload();ready();page.evaluate(f'{symbol}.sync()');require(page.evaluate('k=>localStorage.getItem(k)',key)==bad,'Rejected stored journal was silently overwritten');require('failed validation' in page.locator('#save-state').inner_text(),'Invalid stored journal lacks visible recovery explanation');import_file();require(stable(page.evaluate('k=>localStorage.getItem(k)',key))==stable(payload),'Valid file import did not recover from blocked automatic storage');check(app+' rejected stored journal retained until valid UI import')
   if app=='sideworld':
    legacy=page.evaluate('lab.api.saveLegacy()');old_key='cyd-voxel-expeditions-002-progress-v1';page.evaluate('v=>{localStorage.removeItem(v.key);localStorage.setItem(v.old,v.value)}',{'key':key,'old':old_key,'value':legacy});page.reload();ready();require(page.evaluate('k=>localStorage.getItem(k)',old_key)==legacy,'Read-only 002 migration overwrote its source journal');require(stable(page.evaluate('lab.api.save()'))==stable(legacy),'002 fallback migration changed retained campaign/settings fields');check('002 fallback journal migration keeps original storage untouched');import_file()
  # Real, scaled browser pointer acquisition, including pitch then turn.
  page.goto((args.web_dir.resolve()/'cavern.html').as_uri()+'?test=1');page.wait_for_function('window.cavern?.ready')
  def advance(n):return page.evaluate('n=>{for(let i=0;i<n;++i)cavern.api.advance(i%3===2?16666:16667);cavern.draw(1);return cavern.status();}',n)
  for width in (1280,680):
   page.set_viewport_size({'width':width,'height':1000});page.evaluate('cavern.api.reset()');page.locator('#screen').scroll_into_view_if_needed()
   page.mouse.move(*point(280,228));page.mouse.down();pitched=advance(20);page.mouse.up();require(pitched['pitch']>.2,'Scaled footer pitch failed')
   heading=pitched['heading'];page.mouse.move(*point(160,120));page.mouse.down();page.mouse.move(*point(224,120));turned=advance(35);page.mouse.up();released=advance(35);require(turned['heading']!=heading and turned['pitch']==pitched['pitch'],'Pitch consumed horizontal steering');require(released['heading']==turned['heading'],'Heading recentered after release')
   page.mouse.move(*point(160,120));page.mouse.down();page.mouse.move(*point(160,64));moving=advance(10);page.evaluate("window.dispatchEvent(new Event('blur'))");require(page.evaluate('cavern.status().paused && cavern.status().speed===0'),'Focus loss failed to stop motion');page.mouse.up();page.evaluate('cavern.api.pause(0)');page.keyboard.down('ArrowLeft');recovered=advance(5);page.keyboard.up('ArrowLeft');require(recovered['heading']!=moving['heading'],'Fresh input after focus recovery failed');check('scaled DOM pointer pitch, turning, release and focus',{'width':width})
  require(not errors,'JavaScript errors: '+str(errors));require(not http,'Unexpected runtime network: '+str(http));require(report['web_files']=={p.name:sha(p) for p in sorted(args.web_dir.iterdir()) if p.is_file()},'Package changed during browser qualification');report['http_requests']=http;report['page_errors']=errors;report['status']='PASS';browser.close()
 (out/'report.json').write_text(json.dumps(report,indent=2)+'\n');print(out/'report.json')
if __name__=='__main__':main()
