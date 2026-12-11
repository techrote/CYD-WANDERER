#!/usr/bin/env python3
"""Parent review of remaining ordinary interfaces in authenticated extracted games.
No state setters, test-mode URL, accelerated ticks, internal replay or direct draw.
"""
from pathlib import Path, PurePosixPath
import argparse, hashlib, json, math, platform, stat, traceback, zipfile
from playwright.sync_api import sync_playwright

ap=argparse.ArgumentParser()
ap.add_argument('--incoming',type=Path,default=Path('incoming'))
ap.add_argument('--out',type=Path,default=Path('remaining-review'))
ap.add_argument('--selection',type=Path,default=Path(__file__).with_name('remaining-selection.json'))
args=ap.parse_args();args.out.mkdir(parents=True,exist_ok=True)
selection=json.loads(args.selection.read_text())
report={'format':1,'scope':'Actual extracted offline Windows Firefox pages, ordinary DOM controls and real RAF; read-only telemetry',
        'platform':platform.platform(),'selection':selection,'packages':{},'stages':[],
        'physical_acceptance':'NOT RUN','physical_operations':[],'result':'INCOMPLETE'}
errors=[];network=[];page=None;context=None
def sha(data):return hashlib.sha256(data).hexdigest()
def checkpoint():
    report['page_errors']=errors;report['network_requests']=network
    report['files']={p.name:{'bytes':p.stat().st_size,'sha256':sha(p.read_bytes())}
                     for p in args.out.iterdir() if p.is_file() and p.suffix in ('.png','.wander')}
    (args.out/'review.json').write_text(json.dumps(report,indent=2)+'\n')
def record(name,**data):
    report['stages'].append({'name':name,**data});checkpoint();print(name,flush=True)
def extract(key,spec):
    paths=list((args.incoming/key).rglob(spec['zip']));assert len(paths)==1,(key,len(paths))
    raw=paths[0].read_bytes();assert sha(raw)==spec['sha256'],(key,'inner archive hash')
    target=args.out/'extracted'/key;target.mkdir(parents=True,exist_ok=False)
    with zipfile.ZipFile(paths[0]) as z:
        seen=set();size=0
        for f in z.infolist():
            p=PurePosixPath(f.filename)
            assert not p.is_absolute() and '..' not in p.parts and '\\' not in f.filename and ':' not in f.filename
            assert stat.S_IFMT(f.external_attr>>16)!=stat.S_IFLNK and f.filename not in seen
            seen.add(f.filename);size+=f.file_size
        assert size<700_000_000 and len(seen)<5000 and z.testzip() is None
        roots={PurePosixPath(n).parts[0] for n in seen};assert len(roots)==1
        z.extractall(target);root=target/roots.pop()
    report['packages'][key]={'archive_bytes':len(raw),'sha256':sha(raw),'files':len(seen),'commit':spec['commit']}
    checkpoint();return root
def attach(p):
    p.on('pageerror',lambda e:errors.append(str(e)))
    p.on('request',lambda r:network.append(r.url) if r.url.startswith(('http:','https:')) else None)
def open_game(root,ready):
    global page,context
    if context:context.close()
    context=browser.new_context(viewport={'width':1280,'height':980},offline=True,accept_downloads=True)
    page=context.new_page();attach(page)
    page.goto((root/'index.html').resolve().as_uri());page.wait_for_function(ready,timeout=30000)
def capture(name,selector='#screen'):
    page.locator(selector).screenshot(path=str(args.out/(name+'.png')));checkpoint()
def point(selector,x,y):
    item=page.locator(selector);item.scroll_into_view_if_needed();r=item.bounding_box()
    scale=min(r['width']/320,r['height']/240)
    return r['x']+(r['width']-320*scale)/2+(x+.5)*scale,r['y']+(r['height']-240*scale)/2+(y+.5)*scale
def lab():return page.evaluate('lab.status()')
def ticks(n):
    goal=lab()['ticks']+n
    page.wait_for_function('(goal)=>lab.status().ticks>=goal',arg=goal,timeout=20000)
def hold(keys,n):
    for key in keys:page.keyboard.down(key)
    try:ticks(n)
    finally:
        for key in keys:page.keyboard.up(key)
def xy(s):return s['x'],s['z']
def same_xz(a,b):return math.hypot(a['x']-b['x'],a['z']-b['z'])<1e-5
def angle(a,b):return math.atan2(math.sin(a-b),math.cos(a-b))
def select_lab(mode,scene,seed=103):
    page.locator(f'.mode[data-mode="{mode}"]').click()
    page.locator('#scene').select_option(str(scene))
    page.locator('#seed').fill(str(seed));page.locator('#apply-seed').click()
    page.locator('#screen').focus();ticks(3)
    s=lab();assert (s['mode'],s['scene'],s['seed'])==(mode,scene,seed)
    return s

LIVING_STATE="""(()=>{const m=wanderTest.module;return {
screen:m._wander_screen(),region:m._wander_region(),x:m._wander_x(),lane:m._wander_lane(),
edge:m._wander_route_edge(),lateral:m._wander_route_lateral(),heading:m._wander_heading(),
blocked:m._wander_blocked(),atlas_page:m._wander_atlas_page(),selected_region:m._wander_selected_region(),
action:m.ccall('wander_action','string',[],[]),mechanism:m.ccall('wander_mechanism_status','string',[],[]),
objective:m.ccall('wander_objective','string',[],[]),setting:[m._wander_living_setting(0),m._wander_living_setting(1)],
repairs:m._wander_living_repairs(),complete:m._wander_living_complete(),started:m._wander_living_started(),
found:[m._wander_hidden_found(14),m._wander_hidden_found(15)],
earlier_endings:[m._wander_complete(),m._wander_far_complete(),m._wander_hidden_complete()]}})()"""
def living():return page.evaluate(LIVING_STATE)
def release_walk():
    for key in ('w','a','s','d'):page.keyboard.up(key)
def dismiss():
    for _ in range(5):
        s=living()
        if s['screen'] not in (6,9):break
        page.keyboard.press('Enter');page.wait_for_timeout(80)
    assert living()['screen']==1,('Expected Explore after records',living())
def restore(path):
    page.once('dialog',lambda dialog:dialog.accept())
    page.locator('#save-file').set_input_files(str(path))
    page.wait_for_function("document.getElementById('save-status').textContent.includes('JOURNAL RESTORED')")
    page.locator('#game').focus();page.keyboard.press('Enter');page.wait_for_timeout(80);dismiss()
    return living()
def atlas(atlas_page,region):
    release_walk();assert living()['screen']==1
    page.locator('#game').focus();page.keyboard.press('m');assert living()['screen']==3
    for _ in range(4):
        if living()['atlas_page']==atlas_page:break
        page.keyboard.press('ArrowUp')
    assert living()['atlas_page']==atlas_page
    for _ in range(6):
        if living()['selected_region']==region:break
        page.keyboard.press('ArrowRight')
    assert living()['selected_region']==region
    page.keyboard.press('Enter');page.wait_for_timeout(80);dismiss()
    s=living();assert s['region']==region,(region,s)
    record('atlas-travel',page=atlas_page,region=region,state=s)
def walk_to(cell,edge=None):
    release_walk();page.locator('#game').focus();assert living()['screen']==1
    if living()['x']<cell*256:
        page.keyboard.down('w')
        try:
            page.wait_for_function('(x)=>wanderTest.module._wander_x()>=x || wanderTest.module._wander_screen()!=1 || wanderTest.module._wander_blocked()',arg=cell*256,timeout=35000)
        finally:page.keyboard.up('w')
    s=living()
    assert s['screen']==1 and cell*256<=s['x']<(cell+.6)*256,('Walk target',cell,s)
    if edge is not None:assert s['edge']==edge,('Route edge',edge,s)
    return s
def fork(junction,key,desired_edge):
    walk_to(junction-1);old=living()['edge']
    page.keyboard.down(key);page.keyboard.down('w')
    try:
        page.wait_for_function('(old)=>wanderTest.module._wander_route_edge()!=old || wanderTest.module._wander_blocked()',arg=old,timeout=10000)
    finally:
        page.keyboard.up('w');page.keyboard.up(key)
    page.wait_for_timeout(800);s=living()
    assert s['edge']==desired_edge,('Fork selection',junction,key,desired_edge,s)
    record('fork',junction=junction,key=key,state=s)
def instrument(choice,label):
    release_walk();s=living()
    assert s['action']=='USE INSTRUMENT' and abs(s['lateral'])<=256,(label,s)
    page.keyboard.press('Space');assert living()['screen']==10
    for _ in range(choice):page.keyboard.press('ArrowRight')
    page.keyboard.press('Enter');s=living();assert s['screen']==10
    record(label,state=s);capture(label,'#game')
    page.keyboard.press('Escape');assert living()['screen']==1
    return living()
def inspect(label,region,mask):
    release_walk();s=living();assert s['action']=='INSPECT' and abs(s['lateral'])<=256,(label,s)
    page.keyboard.press('Space');assert living()['screen']==6
    record(label,state=living());capture(label,'#game');page.keyboard.press('Enter');dismiss()
    assert page.evaluate('(a)=>wanderTest.module._wander_hidden_found(a[0])&a[1]',[region,mask])
def completed(s):
    assert s['repairs']==3 and s['complete']==1 and s['earlier_endings']==[1,1,1],s
def save_binding(s):
    return {k:s[k] for k in ('region','x','lane','edge','lateral','setting','repairs','complete','started','found','earlier_endings')}

try:
    roots={k:extract(k,v) for k,v in selection.items()}
    with sync_playwright() as pw:
        browser=pw.firefox.launch(headless=True);report['browser']=browser.version
        open_game(roots['voxel_candidate'],'window.lab?.ready')
        start=select_lab(0,3)
        ticks(75);cruise=lab()
        assert cruise['speed']>0 and not same_xz(cruise,start),('Ordinary initial cruise',start,cruise)
        hold(['='],30);faster=lab();assert faster['speed']>cruise['speed']+.7,(cruise,faster)
        hold(['-'],60);slower=lab();assert slower['speed']<faster['speed']-1.5,(faster,slower)
        record('aviator-signed-speed-selection',entry=start,cruise=cruise,faster=faster,slower=slower)
        capture('aviator-cruise-and-speed')
        page.keyboard.down('Shift')
        try:page.wait_for_function('lab.status().speed<=0.000001',timeout=10000)
        finally:page.keyboard.up('Shift')
        brake=lab();ticks(45);resumed=lab()
        assert resumed['speed']>0 and not same_xz(brake,resumed),(brake,resumed)
        record('aviator-held-brake-release-resumes-cruise',brake=brake,resumed=resumed)
        page.keyboard.press('Space');ticks(1)
        page.wait_for_function('lab.status().speed<=0.000001',timeout=10000)
        hover=lab();ticks(60);still=lab();assert same_xz(hover,still),(hover,still)
        before=lab();hold(['d'],35);turned=lab()
        assert angle(turned['heading'],before['heading'])>.05 and same_xz(before,turned),(before,turned)
        ticks(20);anchor=lab();ticks(30);released=lab()
        assert abs(angle(released['heading'],anchor['heading']))<.00001,(anchor,released)
        before=lab();hold(['w'],30);climbed=lab()
        assert climbed['y']>before['y']+1 and same_xz(before,climbed),(before,climbed)
        ticks(40);vertical_anchor=lab();ticks(30);vertical_released=lab()
        assert abs(vertical_released['y']-vertical_anchor['y'])<.001,(vertical_anchor,vertical_released)
        hold(['s'],20);descended=lab();assert descended['y']<vertical_released['y'],(vertical_released,descended)
        record('aviator-persistent-hover-yaw-climb-release',hover=hover,still=still,turned=turned,
               released=released,climbed=climbed,vertical_released=vertical_released,descended=descended)
        capture('aviator-hover-after-turn-and-altitude')
        mesa_start=select_lab(2,0)
        page.wait_for_function("JSON.stringify(Array.from(document.getElementById('screen').getContext('2d').getImageData(140,125,1,1).data))==='[255,178,74,255]'",timeout=10000)
        marker=page.evaluate("Array.from(document.getElementById('screen').getContext('2d').getImageData(140,125,1,1).data)")
        capture('mesa-visible-marker-head')
        page.mouse.click(*point('#screen',140,125))
        page.wait_for_function('Math.hypot(lab.status().x-5.5,lab.status().z-5.5)>.25',timeout=10000)
        moving=lab();page.keyboard.down('Shift')
        try:page.wait_for_function('lab.status().speed<=0.000001',timeout=10000)
        finally:page.keyboard.up('Shift')
        stopped=lab();ticks(60);remained=lab()
        assert same_xz(stopped,remained) and remained['collected']==0,(stopped,remained)
        record('mesa-marker-stop-cancels-destination',marker_rgba=marker,start=mesa_start,moving=moving,stopped=stopped,after_release=remained)
        capture('mesa-stop-cleared-destination')
        select_lab(2,0);page.mouse.click(*point('#screen',140,125))
        page.wait_for_function('lab.status().collected>=1 && lab.status().speed<.02 && Math.hypot(lab.status().x-6.5,lab.status().z-8.5)<.25',timeout=20000)
        record('mesa-visible-head-tap-reaches-relay',state=lab());capture('mesa-relay-reached')

        ready="document.documentElement.dataset.ready==='true'"
        open_game(roots['living_candidate'],ready)
        fixture=roots['living_candidate']/'evaluation-journals/three-journeys-complete-v3.wander'
        raw=fixture.read_bytes()
        assert len(raw)==176 and sha(raw)=='23be01f8fa7d6e78f2ff147681a6a71d5a549fda90aa1490d579b4f4eedd4955'
        s=restore(fixture);assert s['earlier_endings']==[1,1,1] and not s['started'],s
        record('living-genuine-v3-ui-import',bytes=len(raw),sha256=sha(raw),state=s)
        for p,r,label in ((0,0,'crystal-floodlands'),(1,6,'aether-terraces'),(2,10,'meridian-vault')):
            atlas(p,r);before=living();page.keyboard.down('w');page.wait_for_timeout(1600);page.keyboard.up('w')
            after=living();assert after['x']!=before['x'] and after['screen']==1,(label,before,after)
            record('living-retained-journey-movement-'+label,before=before,after=after);capture(label,'#game')
        atlas(3,14);walk_to(30,0);s=instrument(1,'rainward-headgate-mill');assert s['setting'][0]==1
        fork(38,'a',1);walk_to(49,1);inspect('rainward-pressure-scale',14,2)
        atlas(3,15);walk_to(30,0);s=instrument(1,'rainward-distribution-return');assert s['setting']==[1,1]
        fork(38,'a',1);walk_to(49,1);inspect('rainward-wheel-bearings',15,2)
        walk_to(96,5);s=instrument(0,'rainward-counterweight-pinned');assert s['repairs']==1,s
        atlas(3,14);walk_to(30,0);s=instrument(2,'rainward-headgate-gardens');assert s['repairs']==1
        atlas(3,15);walk_to(30,0);s=instrument(2,'rainward-distribution-terraces');assert s['setting']==[2,2]
        fork(38,'d',2);walk_to(52,2);inspect('rainward-thirsty-bank',15,4)
        fork(78,'d',8);walk_to(97,8);s=instrument(0,'rainward-garden-wall-seated');assert s['repairs']==3,s
        atlas(3,14);walk_to(30,0);s=instrument(0,'rainward-both-repairs-hold');assert s['setting']==[0,2] and s['repairs']==3
        walk_to(106,5);s=living()
        assert s['action']=='WALK THE RAINWARD ROAD' and abs(s['lateral'])<=256,s
        page.keyboard.press('Space');s=living();assert s['screen']==7,s;completed(s)
        record('rainward-actual-fourth-ending',state=s);capture('rainward-fourth-ending',' #game'.strip())
        page.keyboard.press('Enter');dismiss()
        atlas(3,14);walk_to(30,0)
        s=instrument(1,'rainward-post-ending-mill');completed(s);assert s['setting']==[1,2]
        s=instrument(0,'rainward-post-ending-hold');completed(s);assert s['setting']==[0,2]
        atlas(3,15);fork(38,'a',1);walk_to(70,3);s=living();completed(s)
        assert s['setting']==[0,2];record('rainward-restored-crossing-with-supply-off',state=s);capture('rainward-permanent-crossing',' #game'.strip())
        release_walk();page.keyboard.press('Escape');assert living()['screen']==2
        before=living();binding=save_binding(before)
        with page.expect_download() as pending:page.locator('#export-save').click()
        save=args.out/'rainward-four-endings-actual-v4.wander';pending.value.save_as(str(save))
        raw=save.read_bytes();assert len(raw)==192
        record('living-actual-ui-v4-export',bytes=len(raw),sha256=sha(raw),binding=binding)
        for key in ('living_candidate','living_reference'):
            open_game(roots[key],ready)
            s=restore(save);completed(s)
            assert save_binding(s)==binding,('Actual full-v4 restore binding',key,binding,save_binding(s))
            record('living-fresh-ui-file-restore-'+key,source=selection[key]['commit'],state=s,export_sha256=sha(raw))
            capture('four-endings-restored-'+key,'#game')
        assert not errors and not network,(errors,network)
        report['result']='PASS';context.close();context=None;browser.close()
except Exception as e:
    report['result']='FAIL';report['failure']=str(e);report['traceback']=traceback.format_exc()
    if page:
        try:
            report['last_dom_title']=page.title()
            report['last_state']=page.evaluate("window.wanderTest?null:window.lab?.status()")
            if page.evaluate('!!window.wanderTest'):report['last_state']=living()
            selector='#game' if page.locator('#game').count() else '#screen'
            capture('FAILURE-last-frame',selector)
        except Exception as capture_error:report['failure_capture_error']=str(capture_error)
    raise
finally:
    checkpoint()
    print(json.dumps({'result':report['result'],'browser':report.get('browser'),'stages':len(report['stages']),'files':len(report.get('files',{}))},indent=2))
