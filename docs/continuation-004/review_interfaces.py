#!/usr/bin/env python3
"""Independent review of downloaded normal pages, through ordinary DOM inputs."""
from pathlib import Path, PurePosixPath
import argparse, hashlib, json, platform, stat, traceback, zipfile
from playwright.sync_api import sync_playwright

parser=argparse.ArgumentParser()
parser.add_argument('--incoming',type=Path,default=Path('incoming'))
parser.add_argument('--out',type=Path,default=Path('parent-review'))
parser.add_argument('--selection',type=Path,default=Path(__file__).with_name('review-selection.json'))
args=parser.parse_args();args.out.mkdir(parents=True,exist_ok=True)
selection=json.loads(args.selection.read_text())
report={'format':1,'scope':'Downloaded normal offline pages; ordinary DOM keyboard/pointer controls; no game-state setters or accelerated ticks','platform':platform.platform(),'selection':selection,'packages':{},'interfaces':{},'physical_acceptance':'NOT RUN','physical_operations':[],'result':'INCOMPLETE'}
errors=[];network=[]
def digest(data):return hashlib.sha256(data).hexdigest()
def checkpoint():
    report['page_errors']=errors;report['network_requests']=network
    report['images']={p.name:{'bytes':p.stat().st_size,'sha256':digest(p.read_bytes())} for p in args.out.glob('*.png')}
    (args.out/'review.json').write_text(json.dumps(report,indent=2)+'\n')
def extract(key,spec):
    matches=list((args.incoming/key).rglob(spec['zip']))
    if len(matches)!=1:raise AssertionError((key,'expected exactly one selected inner archive',len(matches)))
    path=matches[0];raw=path.read_bytes()
    assert digest(raw)==spec['sha256'],(key,'selected archive hash mismatch')
    target=args.out/'extracted'/key;target.mkdir(parents=True,exist_ok=False)
    with zipfile.ZipFile(path) as z:
        seen=set();total=0
        for item in z.infolist():
            p=PurePosixPath(item.filename)
            assert not p.is_absolute() and '..' not in p.parts and '\\' not in item.filename and ':' not in item.filename
            assert stat.S_IFMT(item.external_attr>>16)!=stat.S_IFLNK
            assert item.filename not in seen;seen.add(item.filename);total+=item.file_size
        assert total<700_000_000 and len(seen)<5000
        assert z.testzip() is None
        roots={PurePosixPath(n).parts[0] for n in seen};assert len(roots)==1
        z.extractall(target);root=target/roots.pop()
    report['packages'][key]={'archive_bytes':len(raw),'sha256':digest(raw),'files':len(seen),'commit':spec['commit']}
    checkpoint();return root

try:
    roots={k:extract(k,v) for k,v in selection.items() if isinstance(v,dict) and 'zip' in v}
    with sync_playwright() as pw:
        browser=pw.firefox.launch(headless=True)
        report['browser']=browser.version
        context=browser.new_context(viewport={'width':1280,'height':980},offline=True,accept_downloads=True)
        page=context.new_page()
        page.on('pageerror',lambda e:errors.append(str(e)))
        page.on('request',lambda r:network.append(r.url) if r.url.startswith(('https:','http:')) else None)
        def point(selector,x,y):
            item=page.locator(selector);item.scroll_into_view_if_needed();r=item.bounding_box()
            return r['x']+(x+.5)*r['width']/320,r['y']+(y+.5)*r['height']/240
        def tap(x,y,selector='#screen'):page.mouse.click(*point(selector,x,y))
        def capture(name,selector='#screen'):
            page.locator(selector).screenshot(path=str(args.out/(name+'.png')));checkpoint()
        def native_state():return page.evaluate('JSON.parse(wanderer.UTF8ToString(wanderer._w_status()))')
        for key in ('native_reference','native_candidate'):
            if key not in roots:continue
            root=roots[key];web=root/'browser';assert (web/'index.html').is_file()
            page.goto((web/'index.html').resolve().as_uri());page.wait_for_function('!!window.wanderer')
            page.locator('[data-route="1"]').click();page.wait_for_timeout(150)
            data={'opening':native_state()};report['interfaces'][key]=data;capture(key+'-forest-opening')
            page.locator('#screen').focus();page.keyboard.down('ArrowLeft');page.wait_for_timeout(400)
            data['turning']=native_state();page.keyboard.up('ArrowLeft');h=native_state()['heading'];page.wait_for_timeout(200)
            assert native_state()['heading']==h,'Intentional release recentered heading'
            assert data['turning']['heading']!=data['opening']['heading'],'Ordinary turn failed'
            page.keyboard.press('ArrowUp');page.wait_for_timeout(700);data['forward']=native_state()
            assert data['forward']['throttle_q8']==256
            assert (data['forward']['x_q8'],data['forward']['y_q8'])!=(data['opening']['x_q8'],data['opening']['y_q8'])
            capture(key+'-forest-travel');page.locator('#stop').click();assert native_state()['throttle_q8']==0
            page.keyboard.press('ArrowDown');page.wait_for_timeout(400);data['reverse']=native_state();assert data['reverse']['throttle_q8']<0
            page.keyboard.press('Space');assert native_state()['throttle_q8']==0
            page.mouse.move(*point('#screen',310,50));page.mouse.down();page.wait_for_timeout(250);page.mouse.up()
            data['view']=native_state();assert data['view']['pitch_q8']!=data['opening']['pitch_q8']
            capture(key+'-view-after-turn-travel-reverse')
            page.mouse.move(*point('#screen',287,120));page.mouse.down();page.wait_for_timeout(250);page.mouse.up()
            assert native_state()['heading']!=data['view']['heading'],'Fresh steering after VIEW failed'
            for route,label in [(0,'amber-rift'),(2,'low-squall')]:
                page.locator(f'[data-route="{route}"]').click();page.wait_for_timeout(100);capture(key+'-'+label)
            if page.locator('[data-route="3"]').count():
                page.locator('[data-route="3"]').click();page.keyboard.press('ArrowUp');page.wait_for_timeout(900)
                data['city_travel']=native_state();page.keyboard.press('Space');capture(key+'-city')
            page.locator('[data-route="1"]').click();page.locator('#menu').click();assert native_state()['hud']
            for _ in range(3):tap(40,140)
            for _ in range(2):tap(40,172)
            capture(key+'-fine-steering-settings');tap(160,228);assert not native_state()['hud']
            page.mouse.move(*point('#screen',169,120));page.mouse.down()
            data['fine_before']=native_state();assert data['fine_before']['steer_q8']==10
            page.wait_for_timeout(2000);data['fine_held']=native_state();page.mouse.up()
            moved=data['fine_held']['heading']!=data['fine_before']['heading']
            assert moved==(key=='native_candidate'),('Fine-steering expected baseline/candidate result differs',key,data)
            page.wait_for_timeout(150);data['fine_released']=native_state()
            assert data['fine_released']['heading']==data['fine_held']['heading']
            data['fine_result']='NONZERO_ACCUMULATED_TURN' if moved else 'REPRODUCED_ZERO_TURN_DEFECT'
            capture(key+'-fine-steering');data['result']='PASS';checkpoint()
        for key in ('voxel_reference','voxel_candidate'):
            if key not in roots:continue
            root=roots[key]
            page.goto((root/'index.html').resolve().as_uri());page.wait_for_function('window.lab?.ready')
            data={};report['interfaces'][key]=data
            page.locator('#screen').focus();page.keyboard.press('Space');page.wait_for_timeout(150);capture(key+'-aviator')
            page.locator('[data-mode="2"]').click();page.wait_for_timeout(150);capture(key+'-mesa')
            page.locator('#frontier-start').click();page.wait_for_timeout(150);data['tideworks_opening']=page.evaluate('lab.status()')
            capture(key+'-tideworks-opening');page.locator('#screen').focus()
            page.keyboard.down('d');page.wait_for_timeout(900);page.keyboard.up('d');data['tideworks_walked']=page.evaluate('lab.status()')
            assert data['tideworks_walked']['x']>data['tideworks_opening']['x']
            capture(key+'-tideworks-walk')
            page.goto((root/'cavern.html').resolve().as_uri());page.wait_for_function('window.cavern?.ready')
            data['cave_opening']=page.evaluate('cavern.status()');capture(key+'-cave-opening')
            page.locator('#screen').focus();page.keyboard.down('a');page.wait_for_timeout(300);page.keyboard.up('a')
            data['cave_released']=page.evaluate('cavern.status()');page.wait_for_timeout(200)
            assert page.evaluate('cavern.status().heading')==data['cave_released']['heading']
            page.keyboard.down('=');page.wait_for_timeout(200);page.keyboard.up('=')
            page.keyboard.down('w');page.wait_for_timeout(450);page.keyboard.up('w');data['cave_walk_and_pitch']=page.evaluate('cavern.status()')
            assert data['cave_walk_and_pitch']['pitch']>data['cave_opening']['pitch']
            capture(key+'-cave-walk-and-pitch');data['result']='PASS';checkpoint()
        for key in ('living_reference','living_candidate'):
            if key not in roots:continue
            root=roots[key]
            page.goto((root/'index.html').resolve().as_uri());page.wait_for_function("document.documentElement.dataset.ready === 'true'")
            page.wait_for_function("document.getElementById('game').getContext('2d').getImageData(0,0,1,1).data[3]===255")
            capture(key+'-title','#game');page.locator('#game').focus();page.keyboard.press('Enter');page.wait_for_timeout(200)
            capture(key+'-entry','#game');page.keyboard.down('w');page.wait_for_timeout(800);page.keyboard.up('w')
            page.keyboard.down('d');page.wait_for_timeout(250);page.keyboard.up('d');page.wait_for_timeout(150)
            capture(key+'-traversal','#game')
            report['interfaces'][key]={'title':page.title(),'objective':page.locator('#objective').inner_text(),'region':page.locator('#region-name').inner_text(),'result':'PASS'};checkpoint()
        assert not errors and not network,(errors,network)
        context.close();browser.close();report['result']='PASS'
except Exception as error:
    report['result']='FAIL';report['failure']=str(error);report['traceback']=traceback.format_exc();raise
finally:
    checkpoint()
    print(json.dumps({'result':report['result'],'browser':report.get('browser'),'interfaces':{k:{'result':v.get('result'),'fine_result':v.get('fine_result')} for k,v in report['interfaces'].items()},'image_count':len(report.get('images',{}))},indent=2))
