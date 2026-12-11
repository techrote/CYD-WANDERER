#!/usr/bin/env python3
"""Record actual offline 012 gameplay using ordinary browser pointer/key input."""
import argparse,base64,hashlib,json,pathlib,subprocess,time
from playwright.sync_api import sync_playwright
ROOT=pathlib.Path(__file__).resolve().parent.parent
p=argparse.ArgumentParser();p.add_argument('--out',type=pathlib.Path,required=True);p.add_argument('--source-receipt',type=pathlib.Path,required=True);a=p.parse_args();OUT=a.out;OUT.mkdir(parents=True,exist_ok=True)
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
source_receipt=json.loads(a.source_receipt.read_text());wasm_receipt=json.loads((ROOT/'browser/build-receipt.json').read_text())
assert source_receipt['patch_sha256']==sha(ROOT/'native-exploration-012.patch'),'Rebind source evidence before recording a changed engine'
assert wasm_receipt['javascript_sha256']==sha(ROOT/'browser/wanderer.js'),'Browser bundle digest differs'
with sync_playwright() as pw:
 browser=pw.firefox.launch(headless=True)
 context=browser.new_context(viewport={'width':1100,'height':850},record_video_dir=str(OUT/'raw'),record_video_size={'width':1100,'height':850})
 page=context.new_page();events=[];errors=[];network=[];started=time.monotonic()
 page.on('pageerror',lambda e:errors.append(str(e)))
 page.on('request',lambda r:network.append(r.url) if r.url.startswith(('http:','https:')) else None)
 page.goto((ROOT/'browser/index.html').as_uri());page.wait_for_function('window.wanderer && document.querySelector("#ready").textContent.startsWith("Ready")')
 state=lambda:page.evaluate('JSON.parse(wanderer.UTF8ToString(wanderer._w_status()))')
 def mark(label):events.append({'elapsed_seconds':round(time.monotonic()-started,3),'event':label,'state':state()})
 def point(x,y):
  r=page.locator('#screen').bounding_box();return r['x']+(x+.5)*r['width']/320,r['y']+(y+.5)*r['height']/240
 def tap(x,y):page.mouse.click(*point(x,y))
 def wait(ms):page.wait_for_timeout(ms)
 def capture(name):
  raw=page.evaluate('document.querySelector("#screen").toDataURL("image/png")').split(',',1)[1];(OUT/(name+'.png')).write_bytes(base64.b64decode(raw))
 page.get_by_role('button',name='Amberbreak Forest').click();mark('Forest stationary start');wait(1000);capture('forest-stationary')
 tap(205,228);mark('Set low forward throttle with bottom pointer zone');wait(3000);capture('forest-low-cruise')
 tap(160,228);mark('Stop using centre throttle');wait(600)
 page.mouse.move(*point(0,120));page.mouse.down();mark('Hold left for six seconds while stationary');wait(6000);page.mouse.up();mark('Release turn, retained heading');wait(1500);capture('forest-after-turn')
 page.mouse.move(*point(304,32));page.mouse.down();wait(700);page.mouse.move(*point(304,207),steps=20);mark('Independent downward pitch');wait(800);page.mouse.move(*point(30,190),steps=8);mark('Same contact crosses landscape but remains VIEW-owned');wait(700);page.mouse.up()
 page.mouse.move(*point(287,120));page.mouse.down();mark('Fresh right contact steers after pitch adjustment');wait(1800);page.mouse.up();capture('forest-view-and-turn')
 tap(100,228);mark('Select reverse cruise');wait(1800);tap(20,10);mark('STOP settles stationary observation');wait(500)
 tap(270,10);mark('Open MENU; scene remains stationary');wait(1800);capture('menu')
 tap(250,112);mark('Raise nominal speed via actual menu row');tap(160,200);mark('Enable terrain occlusion FIX for comparison');wait(900);tap(160,228);mark('Return from menu, still stationary');wait(1200)
 page.get_by_role('button',name='Low Squall').click();mark('Select retained Low Squall, recovered stationary input');wait(700);capture('squall-stationary');page.keyboard.press('ArrowUp');page.keyboard.down('ArrowRight');wait(1800);page.keyboard.up('ArrowRight');wait(1600);page.keyboard.press('Space');mark('Low Squall keyboard cruise, turn, release and stop');capture('squall-travel')
 page.get_by_role('button',name='Amber Rift',exact=True).click();mark('Select retained Amber Rift');wait(700);capture('amber-stationary');page.keyboard.down('ArrowLeft');wait(1800);page.keyboard.up('ArrowLeft');page.keyboard.press('ArrowUp');wait(2000);page.keyboard.press('Space');mark('Amber Rift ordinary steering and forward cruise');capture('amber-travel');wait(900)
 page.get_by_role('button',name='Lumenopolis',exact=True).click();mark('Enter Lumenopolis at the stationary civic junction');wait(1000);capture('city-stationary')
 tap(215,228);mark('City low cruise follows actual boulevard collision');wait(4000);tap(20,10);page.keyboard.down('ArrowRight');wait(1800);page.keyboard.up('ArrowRight');mark('Stop and inspect the native city with retained heading');capture('city-view');wait(1000)
 assert not errors and not network
 video=page.video;page.screenshot(path=str(OUT/'offline-evaluator.png'),full_page=True);context.close();video.save_as(str(OUT/'native-exploration-012.webm'));browser.close()
 receipt={'status':'PASS','archive_commit':subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT,text=True).strip(),'scope':'Actual offline Firefox C++/WASM evaluator; ordinary pointer and keyboard input only. Host recording cadence is not physical ESP32 performance.','browser':'Firefox','version':browser.version,'html_sha256':sha(ROOT/'browser/index.html'),'wasm_receipt':json.loads((ROOT/'browser/build-receipt.json').read_text()),'reconstruction':source_receipt,'network_requests':network,'page_errors':errors,'timeline':events,'video_sha256':sha(OUT/'native-exploration-012.webm'),'physical':'NOT-RUN'}
 (OUT/'GAMEPLAY-RECEIPT.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps({'status':'PASS','events':len(events),'video_bytes':(OUT/'native-exploration-012.webm').stat().st_size,'video_sha256':receipt['video_sha256'],'output':str(OUT)}))

images=sorted(p.name for p in OUT.glob('*.png'))
html='<!doctype html><meta charset="utf-8"><title>WANDERER 012 actual gameplay</title><style>body{background:#091319;color:#dbe6d9;font:16px system-ui;margin:30px}video{width:100%;max-width:1100px}img{image-rendering:pixelated;width:320px;max-width:100%}figure{display:inline-block;margin:12px}a{color:#e7c67e}</style><h1>WANDERER 012 — actual gameplay</h1><p>Recorded offline Firefox execution with ordinary pointer and keyboard input. Host presentation is not physical ESP32 timing.</p><video controls src="native-exploration-012.webm"></video>'
html+=''.join('<figure><a href="'+n+'"><img src="'+n+'" alt="'+n+'"></a><figcaption>'+n+'</figcaption></figure>' for n in images)
html+='<p><a href="GAMEPLAY-RECEIPT.json">Exact source and input timeline</a></p>'
(OUT/'index.html').write_text(html)
