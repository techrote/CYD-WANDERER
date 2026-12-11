#!/usr/bin/env python3
"""Bind actual Win32 travel messages and a GDI capture to the executed EXE."""
import argparse,hashlib,json,pathlib,subprocess,tempfile,shutil
p=argparse.ArgumentParser();p.add_argument('--exe',type=pathlib.Path,required=True);p.add_argument('--out',type=pathlib.Path,required=True);a=p.parse_args()
exe=a.exe.resolve();out=a.out.resolve();out.mkdir(parents=True,exist_ok=True)
digest=lambda f:hashlib.sha256(f.read_bytes()).hexdigest()
receipt={'status':'RUNNING','physical':'NOT-RUN','executable_sha256':digest(exe)}
proof=out/'travel-window-proof.json';proof.write_text(json.dumps(receipt,indent=2)+'\n')
catalog=json.loads(subprocess.check_output([str(exe),'list'],text=True))
with tempfile.TemporaryDirectory(prefix='native012-travel-') as temporary:
 capture=pathlib.Path(temporary)/'travel.bmp'
 run=subprocess.run([str(exe),'window-travel-smoke','--out',str(capture)],capture_output=True,text=True,timeout=45)
 for f in pathlib.Path(temporary).iterdir():shutil.copy2(f,out/f.name)
 (out/'execution.log').write_text(run.stdout+run.stderr)
 assert run.returncode==0,'Actual Win32 travel witness failed; current diagnostics retained'
assert digest(exe)==receipt['executable_sha256'],'Executable changed during qualification'
native=json.loads((out/'travel.bmp.travel.json').read_text());pixels=json.loads((out/'travel.bmp.json').read_text())
assert native['pass'] and native['capture_pass'] and native['source']==catalog['source']
expected={'stationary-start','held-left-through-forward','opposite-keys-neutral','release-left-restores-right','key-release-retains-heading','ordinary-pointer-release-retains-cruise','capture-loss-clears-motion','actual-window-focus-loss','view-zone-remains-owner','steering-after-view','ordinary-HUD-settings-and-drag','menu-clears-held-keys','pointer-takes-key-ownership','scene-change-discards-captured-pointer','menu-change-discards-captured-pointer','fullscreen-restores-native-viewport','city-key4-ordinary-travel'}
assert {x['stage'] for x in native['records']}==expected and all(x['pass'] for x in native['records'])
assert pixels['pass'] and pixels['pixel_probes']>100 and pixels['mismatches']==0 and pixels['paint_calls']>=2
assert (out/'travel.bmp').read_bytes()[:2]==b'BM'
receipt.update(status='PASS',evidence='actual Win32 WndProc keyboard, pointer, capture, focus and HUD execution',catalog=catalog,records=native['records'],capture_sha256=digest(out/'travel.bmp'),native_receipt_sha256=digest(out/'travel.bmp.travel.json'))
proof.write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps({'status':'PASS','stages':len(expected),'executable_sha256':receipt['executable_sha256'],'physical':'NOT-RUN'}))
