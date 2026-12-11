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
    roots={k:extract(k,v) for k,v in selection.items() if isinstance(v,dict) and 'zip' in v and not k.startswith('native_windows_')}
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
                page.locator('[data-route="3"]').click();data['city_entry']=native_state();page.keyboard.press('ArrowUp');page.wait_for_timeout(900)
                data['city_travel']=native_state();page.keyboard.press('Space')
                assert (data['city_travel']['x_q8'],data['city_travel']['y_q8'])!=(data['city_entry']['x_q8'],data['city_entry']['y_q8']),'City ordinary forward control did not move'
                capture(key+'-city')
            page.locator('[data-route="1"]').click();page.locator('#menu').click();assert native_state()['hud']
            for _ in range(3):tap(40,140)
            for _ in range(2):tap(40,172)
            capture(key+'-fine-steering-settings');tap(160,228);assert not native_state()['hud']
            page.mouse.move(*point('#screen',169,120));page.mouse.down()
            data['fine_before']=native_state();assert data['fine_before']['steer_q8']==10
            page.wait_for_timeout(2000);data['fine_held']=native_state();page.mouse.up()
            moved=data['fine_held']['heading']!=data['fine_before']['heading']
            assert moved==(key=='native_candidate'),('Fine-steering expected baseline/candidate result differs',key,data)
            data['fine_release_anchor']=native_state();page.wait_for_timeout(150);data['fine_released']=native_state()
            assert data['fine_released']['heading']==data['fine_release_anchor']['heading']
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
        def living_state():
            return page.evaluate("""(()=>{const m=wanderTest.module;return {
                screen:m._wander_screen(),region:m._wander_region(),x:m._wander_x(),lane:m._wander_lane(),heading:m._wander_heading(),
                blocked:m._wander_blocked(),edge:m._wander_route_edge(),choices:m._wander_choice_mask(),
                action:m.ccall('wander_action','string',[],[]),mechanism:m.ccall('wander_mechanism_status','string',[],[]),
                objective:m.ccall('wander_objective','string',[],[]),setting:[m._wander_living_setting(0),m._wander_living_setting(1)],
                repairs:m._wander_living_repairs(),complete:m._wander_living_complete(),started:m._wander_living_started(),
                earlier_endings:[m._wander_complete(),m._wander_far_complete(),m._wander_hidden_complete()]}})()""")
        def dismiss_living_records():
            for _ in range(4):
                if living_state()['screen'] not in (6,9):break
                page.keyboard.press('Enter');page.wait_for_timeout(100)
            assert living_state()['screen']==1,'Opening dialogue/help did not return to exploration'
        for key in ('living_reference','living_candidate'):
            if key not in roots:continue
            root=roots[key]
            page.close();context.close()
            context=browser.new_context(viewport={'width':1280,'height':980},offline=True,accept_downloads=True)
            page=context.new_page()
            page.on('pageerror',lambda e:errors.append(str(e)))
            page.on('request',lambda r:network.append(r.url) if r.url.startswith(('https:','http:')) else None)
            page.goto((root/'index.html').resolve().as_uri());page.wait_for_function("document.documentElement.dataset.ready === 'true'")
            page.wait_for_function("document.getElementById('game').getContext('2d').getImageData(0,0,1,1).data[3]===255")
            data={'title':page.title(),'opening':living_state()};report['interfaces'][key]=data
            assert data['opening']['screen']==0
            capture(key+'-title','#game');page.locator('#game').focus();page.keyboard.press('Enter');page.wait_for_timeout(100)
            data['first_record']=living_state();capture(key+'-entry','#game');dismiss_living_records()
            data['explore']=living_state()
            page.keyboard.down('w');page.wait_for_timeout(900);page.keyboard.up('w')
            page.keyboard.down('d');page.wait_for_timeout(250);page.keyboard.up('d')
            data['walked']=living_state()
            assert data['walked']['screen']==1 and data['walked']['x']!=data['explore']['x']
            assert data['walked']['heading']!=data['explore']['heading']
            capture(key+'-actual-traversal','#game')
            page.keyboard.press('Escape');data['paused']=living_state();assert data['paused']['screen']==2
            page.wait_for_timeout(200);assert living_state()['x']==data['paused']['x']
            fixture=root/'evaluation-journals/three-journeys-complete-v3.wander';raw=fixture.read_bytes()
            assert len(raw)==176 and digest(raw)=='23be01f8fa7d6e78f2ff147681a6a71d5a549fda90aa1490d579b4f4eedd4955'
            data['imported_fixture']={'bytes':len(raw),'sha256':digest(raw),'method':'Normal Restore file input and explicit confirmation; authentic prior progress; no injected state'}
            page.once('dialog',lambda dialog:dialog.accept())
            page.locator('#save-file').set_input_files(str(fixture));page.wait_for_timeout(200)
            assert 'JOURNAL RESTORED' in page.locator('#save-status').inner_text()
            data['restored_v3']=living_state();assert data['restored_v3']['earlier_endings']==[1,1,1]
            page.locator('#game').focus();page.keyboard.press('Enter');page.wait_for_timeout(100);dismiss_living_records()
            page.locator('#atlas-button').click();assert living_state()['screen']==3
            capture(key+'-hidden-ways-atlas','#game')
            tap(250,141,'#game');capture(key+'-rainward-atlas','#game')
            tap(160,222,'#game');page.wait_for_timeout(100);dismiss_living_records()
            data['rainward_entry']=living_state()
            assert data['rainward_entry']['region']==14 and data['rainward_entry']['started']==1
            capture(key+'-rainward-entry','#game')
            page.keyboard.down('w')
            try:page.wait_for_function('wanderTest.module._wander_x() >= 30*256',timeout=10000)
            finally:page.keyboard.up('w')
            data['rainward_walked']=living_state()
            assert data['rainward_walked']['x']>data['rainward_entry']['x'] and data['rainward_walked']['screen']==1
            assert data['rainward_walked']['action']=='USE INSTRUMENT'
            capture(key+'-rainward-hold','#game');data['headgate_choices']=[]
            for choice,y,label in [(1,145,'mill'),(2,180,'gardens'),(0,110,'hold-return'),(1,145,'mill-saved')]:
                page.keyboard.press('Space');assert living_state()['screen']==10
                tap(160,y,'#game');assert living_state()['setting'][0]==choice
                capture(key+'-headgate-'+label,'#game');tap(160,220,'#game')
                assert living_state()['screen']==1 and living_state()['setting'][0]==choice
                data['headgate_choices'].append({'choice':choice,'label':label,'state':living_state()})
                capture(key+'-rainward-'+label,'#game')
            page.keyboard.press('Escape');page.wait_for_timeout(200);data['before_backup']=living_state()
            with page.expect_download() as pending:page.locator('#export-save').click()
            download=pending.value;save=args.out/(key+'-actual-export-v4.wander');download.save_as(str(save))
            assert save.stat().st_size==192
            data['exported_v4']={'bytes':192,'sha256':digest(save.read_bytes()),'method':'Normal Back up journal button'}
            page.reload();page.wait_for_function("document.documentElement.dataset.ready === 'true'")
            page.locator('#game').focus();page.keyboard.press('Enter');page.wait_for_timeout(100);dismiss_living_records()
            data['reloaded']=living_state()
            assert data['reloaded']['region']==14 and data['reloaded']['started']==1
            assert data['reloaded']['earlier_endings']==[1,1,1]
            assert data['reloaded']['setting']==data['before_backup']['setting']
            assert (data['reloaded']['x'],data['reloaded']['lane'])==(data['before_backup']['x'],data['before_backup']['lane'])
            capture(key+'-rainward-reloaded','#game');data['result']='PASS';checkpoint()
        assert not errors and not network,(errors,network)
        context.close();browser.close();report['result']='PASS'
except Exception as error:
    report['result']='FAIL';report['failure']=str(error);report['traceback']=traceback.format_exc();raise
finally:
    checkpoint()
    print(json.dumps({'result':report['result'],'browser':report.get('browser'),'interfaces':{k:{'result':v.get('result'),'fine_result':v.get('fine_result')} for k,v in report['interfaces'].items()},'image_count':len(report.get('images',{}))},indent=2))

