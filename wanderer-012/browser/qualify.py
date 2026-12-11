#!/usr/bin/env python3
"""Ordinary pointer/keyboard tests of the extracted offline WASM page."""
import argparse, json, pathlib, platform
from playwright.sync_api import sync_playwright
p=argparse.ArgumentParser();p.add_argument('--browser',choices=['firefox','chromium'],default='firefox');p.add_argument('--out',type=pathlib.Path,required=True);a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True)
with sync_playwright() as pw:
    b=getattr(pw,a.browser).launch(headless=True)
    page=b.new_page(viewport={'width':1100,'height':850});errors=[];network=[]
    page.on('pageerror',lambda e:errors.append(str(e)))
    page.on('request',lambda r: network.append(r.url) if r.url.startswith(('http:','https:')) else None)
    page.goto((pathlib.Path(__file__).parent/'index.html').resolve().as_uri());page.wait_for_function('window.wanderer && document.querySelector("#ready").textContent.startsWith("Ready")')
    state=lambda:page.evaluate('JSON.parse(wanderer.UTF8ToString(wanderer._w_status()))')
    def point(x,y):
        r=page.locator('#screen').bounding_box();return r['x']+(x+.5)*r['width']/320,r['y']+(y+.5)*r['height']/240
    def tap(x,y): page.mouse.click(*point(x,y))
    cases=[]
    page.get_by_role('button',name='Amberbreak Forest').click();s0=state();page.wait_for_timeout(120);assert state()['x_q8']==s0['x_q8'] and state()['y_q8']==s0['y_q8'];cases.append('stationary startup')
    tap(319,228);page.wait_for_timeout(120);s1=state();assert s1['throttle_q8']==256 and (s1['x_q8'],s1['y_q8'])!=(s0['x_q8'],s0['y_q8']);cases.append('pointer throttle retained after release')
    tap(160,228);page.mouse.move(*point(0,120));page.mouse.down();page.wait_for_timeout(100);h0=state()['heading'];page.wait_for_timeout(100);assert state()['heading']!=h0
    page.mouse.up();h1=state()['heading'];page.wait_for_timeout(120);assert state()['heading']==h1;cases.append('pointer turn and heading hold')
    page.mouse.move(*point(304,40));page.mouse.down();page.mouse.move(*point(30,190));page.wait_for_timeout(80);assert state()['heading']==h1;page.mouse.up();page.mouse.move(*point(287,120));page.mouse.down();page.wait_for_timeout(100);assert state()['heading']!=h1;page.mouse.up();cases.append('view ownership then fresh steering')
    # An actual primary mouse contact owns capture; an unrelated secondary touch
    # move must not steal its zone, coordinates or direction.
    tap(160,228);page.mouse.move(*point(0,120));page.mouse.down();before=state();page.evaluate('''()=>{const c=document.querySelector('#screen'),r=c.getBoundingClientRect();c.dispatchEvent(new PointerEvent('pointermove',{bubbles:true,pointerId:77,pointerType:'touch',isPrimary:false,buttons:1,clientX:r.right-2,clientY:r.top+228*r.height/240}));}''');after=state();assert after['owner']=='steering' and after['throttle_q8']==before['throttle_q8'] and after['steer_q8']==before['steer_q8'];page.mouse.up();cases.append('secondary pointer ignored while primary owns capture')
    page.keyboard.down('ArrowLeft');page.keyboard.press('ArrowUp');assert state()['steer_q8']<0 and state()['throttle_q8']==256;page.keyboard.down('ArrowRight');assert state()['steer_q8']==0;page.keyboard.up('ArrowLeft');assert state()['steer_q8']>0;page.keyboard.up('ArrowRight');assert state()['steer_q8']==0;page.keyboard.press('Space');assert state()['throttle_q8']==0;cases.append('shared keyboard held-turn restoration and opposing-key ownership')
    page.keyboard.down('ArrowLeft');page.mouse.move(*point(319,228));page.mouse.down();page.keyboard.up('ArrowLeft');assert state()['owner']=='throttle' and state()['throttle_q8']==256 and state()['key_mask']==0;page.mouse.up();cases.append('pointer takes ownership and stale key release is ignored')
    page.mouse.move(*point(0,120));page.mouse.down();page.keyboard.press('3');page.mouse.move(*point(287,120));assert state()['scene']=='stormglass-v2b' and state()['steer_q8']==0 and state()['throttle_q8']==0;page.mouse.up();page.keyboard.press('2');cases.append('scene change cancels captured pointer')
    page.mouse.move(*point(0,120));page.mouse.down();page.keyboard.press('h');page.keyboard.press('h');page.mouse.move(*point(287,120));assert not state()['hud'] and state()['steer_q8']==0 and state()['throttle_q8']==0;page.mouse.up();cases.append('menu change cancels captured pointer')
    tap(270,10);assert state()['hud'];assert not state()['terrain_occlusion'];tap(160,200);assert state()['terrain_occlusion'];tap(160,200);assert not state()['terrain_occlusion'];cases.append('ordinary MENU terrain occlusion reference/correction selection');page.screenshot(path=str(a.out/'controls-menu.png'));tap(80,200);tap(160,228);assert not state()['hud'];cases.append('menu configuration and immediate close')
    tap(319,228);page.evaluate('window.dispatchEvent(new Event("blur"))');s=state();assert s['throttle_q8']==0 and s['owner']=='none';cases.append('focus loss stops cruise')
    page.screenshot(path=str(a.out/'forest.png'))
    page.get_by_role('button',name='Lumenopolis',exact=True).click();city=state();assert city['scene']=='voxelworld' and city['preset']==2 and city['throttle_q8']==0
    page.keyboard.press('ArrowUp');page.wait_for_timeout(500);assert (state()['x_q8'],state()['y_q8'])!=(city['x_q8'],city['y_q8']);page.keyboard.press('Space');page.screenshot(path=str(a.out/'lumenopolis.png'));cases.append('actual fourth landscape with stationary admission and ordinary forward travel')
    page.keyboard.press('2');tap(270,10)
    for n in range(3):tap(40,140)
    for n in range(2):tap(40,172)
    tap(160,228);h=state()['heading'];page.mouse.move(*point(169,120));page.mouse.down();page.wait_for_timeout(700);small=state();assert small['steer_q8']==10 and small['heading']!=h and small['throttle_q8']==0;page.mouse.up();retained=state()['heading'];page.wait_for_timeout(200);assert state()['heading']==retained;cases.append('fine steering outside deadzone works at minimum turn rate and sensitivity, then release holds heading')
    assert not errors and not network
    result={'status':'PASS','browser':a.browser,'version':b.version,'platform':platform.system()+' '+platform.release(),'physical':'NOT-RUN','offline_file_url':True,'network_requests':network,'page_errors':errors,'cases':cases,'final_state':state()}
    (a.out/'browser-result.json').write_text(json.dumps(result,indent=2));print(json.dumps(result));b.close()
