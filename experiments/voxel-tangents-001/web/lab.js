'use strict';
(async()=>{
 const $=id=>document.getElementById(id),canvas=$('screen'),ctx=canvas.getContext('2d',{alpha:false});
 const fail=e=>{console.error(e);$('error').hidden=false;$('error').textContent='The expedition could not start: '+String(e.message||e);$('loading').textContent='Startup failed. See the message below.';};
 try{
 const m=await createTangents({printErr:console.error});
 const call=(name,result,args)=>m.cwrap('lab_'+name,result,args);
 const api={init:call('init','number',[]),advance:call('advance',null,['number']),key:call('key',null,['number','number']),pointer:call('pointer',null,['number','number','number','number']),menu:call('menu',null,[]),help:call('help',null,[]),focusLost:call('focus_lost',null,[]),pause:call('pause','number',['number']),mode:call('mode','number',['number']),scene:call('scene','number',['number','number']),sceneCount:call('scene_count','number',[]),sceneName:call('scene_name','string',['number']),restart:call('restart',null,[]),quality:call('quality',null,['number']),calm:call('calm',null,['number']),guidance:call('guidance',null,['number']),step:call('step',null,['number','number','number','number','number']),frame:call('frame','number',['number']),status:call('status','string',[]),objective:call('objective','string',[])};
 if(!api.init())throw Error('C++ initialization failed');
 let manual=new URLSearchParams(location.search).has('test'),last=performance.now(),lastHud=0,pointer=null,frameCount=0;
 let times=[],cadences=[],lastRaf=0,currentMode=0;const image=new ImageData(320,240);
 const help=[
 ['Drag the world to turn and climb. Use the lower buttons for cruise, hover and speed.',[['A / D','turn heading'],['W / S','climb / descend'],['+ / −','change speed'],['Space / Shift','cruise / hover'],['C','recenter view']]],
 ['Hold either side to walk. Swipe upward during a hold to jump without needing a second contact.',[['A / D','walk'],['Space','jump'],['E','recover at checkpoint'],['Escape','pause / menu']]],
 ['Tap a visible terrain top to drive toward it. Ramps connect terraces; cliffs block direct routes.',[['W A S D','screen-relative drive'],['Space','survey relay'],['Shift','stop'],['E / C','camp / center']]]
 ];
 const keyMap={ArrowLeft:0,KeyA:0,ArrowRight:1,KeyD:1,ArrowUp:2,KeyW:2,ArrowDown:3,KeyS:3,Space:4,KeyE:5,ShiftLeft:6,ShiftRight:6,KeyC:7,Equal:8,NumpadAdd:8,Minus:9,NumpadSubtract:9};
 const pressed=new Set();
 const status=()=>JSON.parse(api.status());
 function sync(){const s=status();currentMode=s.mode;document.querySelectorAll('.mode').forEach(b=>{b.classList.toggle('active',+b.dataset.mode===s.mode);b.setAttribute('aria-pressed',String(+b.dataset.mode===s.mode));});$('scene').innerHTML='';for(let i=0;i<api.sceneCount();++i){const opt=document.createElement('option');opt.value=i;opt.textContent=api.sceneName(i);$('scene').appendChild(opt);} $('scene').value=s.scene;$('seed').value=s.seed;$('quality').value=s.quality;$('calm').checked=s.calm;$('guidance').checked=s.guidance;$('control-summary').textContent=help[s.mode][0];$('keys').replaceChildren();for(const [key,desc]of help[s.mode][1]){const r=document.createElement('div');r.className='keyrow';const k=document.createElement('kbd');k.textContent=key;const d=document.createElement('span');d.textContent=desc;r.append(k,d);$('keys').appendChild(r);}times=[];cadences=[];lastRaf=0;updateHud(s);}
 function updateHud(s){$('scene-label').textContent=api.sceneName(s.scene);$('objective').textContent=api.objective();$('pause').textContent=s.paused?'Resume':'Pause';$('progress-label').textContent=s.collected+' / '+s.total;$('progress-fill').style.width=(s.total?100*s.collected/s.total:0)+'%';$('ticks').textContent=s.ticks+(s.dropped_ticks?' / '+s.dropped_ticks+' dropped':'');$('memory').textContent=(s.arena_bytes/1024).toFixed(2)+' KiB';$('position').textContent=[s.x,s.y,s.z].map(v=>v.toFixed(1)).join(' / ');$('contacts').textContent=s.collected+'/'+s.total+' · '+s.collisions;$('quality').value=s.quality;$('calm').checked=s.calm;$('guidance').checked=s.guidance;
 if(times.length){const a=times.slice().sort((a,b)=>a-b);$('timing').textContent=a[Math.floor(a.length*.5)].toFixed(2)+' / '+a[Math.min(a.length-1,Math.floor(a.length*.95))].toFixed(2)+' ms';}if(cadences.length)$('cadence').textContent=(1000/(cadences.reduce((a,b)=>a+b,0)/cadences.length)).toFixed(1)+' fps';}
 function draw(alpha=-1){const begin=performance.now(),ptr=api.frame(alpha);image.data.set(m.HEAPU8.subarray(ptr,ptr+image.data.length));ctx.putImageData(image,0,0);const now=performance.now();times.push(now-begin);if(times.length>180)times.shift();++frameCount;return status();}
 function frame(now){if(lastRaf){cadences.push(now-lastRaf);if(cadences.length>120)cadences.shift();}lastRaf=now;if(!manual)api.advance(Math.min(10000000,Math.max(0,Math.round((now-last)*1000))));last=now;draw();if(now-lastHud>250){updateHud(status());lastHud=now;}requestAnimationFrame(frame);}
 const resetTime=()=>{last=performance.now();canvas.focus({preventScroll:true});sync();};
 document.querySelectorAll('.mode').forEach(b=>b.addEventListener('click',()=>{api.mode(+b.dataset.mode);resetTime();}));
 $('scene').addEventListener('change',()=>{api.scene(+$('scene').value,Number($('seed').value)>>>0);resetTime();});
 $('apply-seed').addEventListener('click',()=>{api.scene(+$('scene').value,Number($('seed').value)>>>0);resetTime();});
 $('quality').addEventListener('change',()=>{api.quality(+$('quality').value);resetTime();});
 $('calm').addEventListener('change',()=>{api.calm(+$('calm').checked);resetTime();});
 $('guidance').addEventListener('change',()=>{api.guidance(+$('guidance').checked);resetTime();});
 $('pause').addEventListener('click',()=>{api.menu();resetTime();});$('restart').addEventListener('click',()=>{api.restart();resetTime();});$('help').addEventListener('click',()=>{api.help();resetTime();});
 $('capture').addEventListener('click',()=>{draw(1);const a=document.createElement('a');a.download='cyd-tangent-'+currentMode+'-'+status().scene+'-tick'+status().ticks+'.png';a.href=canvas.toDataURL('image/png');a.click();});
 $('fullscreen').addEventListener('click',()=>canvas.requestFullscreen?.().catch(fail));
 function point(e){const r=canvas.getBoundingClientRect();const scale=Math.min(r.width/320,r.height/240),left=r.left+(r.width-320*scale)/2,top=r.top+(r.height-240*scale)/2;const x=Math.floor((e.clientX-left)/scale),y=Math.floor((e.clientY-top)/scale);return {x,y,valid:x>=0&&x<320&&y>=0&&y<240};}
 canvas.addEventListener('pointerdown',e=>{if(pointer!==null||!e.isPrimary)return;e.preventDefault();pointer=e.pointerId;canvas.focus({preventScroll:true});canvas.setPointerCapture(pointer);const p=point(e);api.pointer(1,p.x,p.y,+p.valid);});
 canvas.addEventListener('pointermove',e=>{if(pointer!==e.pointerId)return;e.preventDefault();const p=point(e);api.pointer(1,p.x,p.y,+p.valid);});
 function release(e,cancel=false){if(pointer!==e.pointerId)return;e.preventDefault();const p=point(e);if(cancel||!p.valid)api.pointer(0,0,0,0);api.pointer(0,Math.max(0,Math.min(319,p.x)),Math.max(0,Math.min(239,p.y)),1);pointer=null;sync();}
 canvas.addEventListener('pointerup',e=>release(e));canvas.addEventListener('pointercancel',e=>release(e,true));canvas.addEventListener('lostpointercapture',e=>{if(pointer===e.pointerId)release(e,true);});
 window.addEventListener('keydown',e=>{if(/INPUT|SELECT|TEXTAREA/.test(e.target.tagName))return;if(e.repeat)return;
 if(e.code in keyMap){e.preventDefault();pressed.add(e.code);api.key(keyMap[e.code],1);}else if(e.code==='Escape'){e.preventDefault();api.menu();resetTime();}else if(e.code==='KeyH'){api.help();resetTime();}else if(e.code==='KeyR'){api.restart();resetTime();}else if(e.code==='Enter'&&status().paused){api.pause(0);resetTime();}});
 window.addEventListener('keyup',e=>{if(e.code in keyMap){e.preventDefault();pressed.delete(e.code);const mapped=keyMap[e.code];if(![...pressed].some(k=>keyMap[k]===mapped))api.key(mapped,0);}});
 function blur(){api.focusLost();pressed.clear();pointer=null;last=performance.now();updateHud(status());}
 window.addEventListener('blur',blur);document.addEventListener('visibilitychange',()=>{if(document.hidden)blur();});
 window.lab={api,status,draw,ready:true,setManual(v){manual=!!v;last=performance.now();},step(input){api.step(input.x||0,input.y||0,input.throttle||0,input.held||0,input.pressed||0);},sync,frameCount:()=>frameCount};
 $('loading').hidden=true;$('loading').style.display='none';sync();draw(1);requestAnimationFrame(frame);
 }catch(e){fail(e);}
})();
