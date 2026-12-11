"""Review downloaded native explorers through ordinary Win32 window messages."""
from pathlib import Path,PurePosixPath
import argparse,ctypes,hashlib,json,platform,stat,subprocess,time,zipfile
from ctypes import wintypes as W
from PIL import Image

p=argparse.ArgumentParser();p.add_argument('--selection',type=Path,required=True);p.add_argument('--incoming',type=Path,default=Path('incoming'));p.add_argument('--out',type=Path,default=Path('parent-review/native-windows'));a=p.parse_args()
assert platform.system()=='Windows'
a.out.mkdir(parents=True,exist_ok=True)
sha=lambda b:hashlib.sha256(b).hexdigest()
u=ctypes.WinDLL('user32',use_last_error=True);g=ctypes.WinDLL('gdi32',use_last_error=True)
CB=ctypes.WINFUNCTYPE(W.BOOL,W.HWND,W.LPARAM)
u.EnumWindows.argtypes=[CB,W.LPARAM];u.EnumChildWindows.argtypes=[W.HWND,CB,W.LPARAM]
u.GetWindowThreadProcessId.argtypes=[W.HWND,ctypes.POINTER(W.DWORD)]
u.GetWindowTextLengthW.argtypes=[W.HWND];u.GetWindowTextW.argtypes=[W.HWND,W.LPWSTR,ctypes.c_int]
u.GetClassNameW.argtypes=[W.HWND,W.LPWSTR,ctypes.c_int]
u.PostMessageW.argtypes=[W.HWND,W.UINT,W.WPARAM,W.LPARAM];u.PostMessageW.restype=W.BOOL
u.GetClientRect.argtypes=[W.HWND,ctypes.POINTER(W.RECT)];u.GetWindowRect.argtypes=[W.HWND,ctypes.POINTER(W.RECT)]
u.IsWindowVisible.argtypes=[W.HWND];u.IsWindow.argtypes=[W.HWND]
u.GetWindowDC.argtypes=[W.HWND];u.GetWindowDC.restype=W.HDC
u.ReleaseDC.argtypes=[W.HWND,W.HDC]
u.PrintWindow.argtypes=[W.HWND,W.HDC,W.UINT];u.PrintWindow.restype=W.BOOL
g.CreateCompatibleDC.argtypes=[W.HDC];g.CreateCompatibleDC.restype=W.HDC
g.CreateCompatibleBitmap.argtypes=[W.HDC,ctypes.c_int,ctypes.c_int];g.CreateCompatibleBitmap.restype=W.HBITMAP
g.SelectObject.argtypes=[W.HDC,W.HGDIOBJ];g.SelectObject.restype=W.HGDIOBJ
g.DeleteObject.argtypes=[W.HGDIOBJ];g.DeleteDC.argtypes=[W.HDC]
g.GetDIBits.argtypes=[W.HDC,W.HBITMAP,W.UINT,W.UINT,ctypes.c_void_p,ctypes.c_void_p,W.UINT]
class Header(ctypes.Structure):
 _fields_=[('size',W.DWORD),('width',W.LONG),('height',W.LONG),('planes',W.WORD),('bits',W.WORD),('compression',W.DWORD),('image_size',W.DWORD),('xppm',W.LONG),('yppm',W.LONG),('used',W.DWORD),('important',W.DWORD)]
def title(hwnd):
 b=ctypes.create_unicode_buffer(u.GetWindowTextLengthW(hwnd)+1);u.GetWindowTextW(hwnd,b,len(b));return b.value
def windows(pid,kind=None):
 found=[]
 @CB
 def cb(hwnd,_):
  owner=W.DWORD();u.GetWindowThreadProcessId(hwnd,ctypes.byref(owner));name=ctypes.create_unicode_buffer(256);u.GetClassNameW(hwnd,name,256)
  if owner.value==pid and u.IsWindowVisible(hwnd) and (kind is None or name.value==kind):found.append(hwnd)
  return True
 u.EnumWindows(cb,0);return found
def wait_for_window(pid,kind):
 for _ in range(160):
  ws=windows(pid,kind)
  if ws:return ws[0]
  time.sleep(.05)
 raise AssertionError(('Native window was not created',pid,kind))
def post(hwnd,msg,wp=0,lp=0):
 assert u.PostMessageW(hwnd,msg,wp,lp),('PostMessage failed',ctypes.get_last_error())
def key(hwnd,vk,hold=0):
 post(hwnd,0x100,vk,1)
 if hold:time.sleep(hold)
 post(hwnd,0x101,vk,0xC0000001)
def client_point(hwnd,x,y):
 r=W.RECT();assert u.GetClientRect(hwnd,ctypes.byref(r));scale=min(max(1,r.right-32)/320,max(1,r.bottom-120)/240)
 return round((r.right-int(320*scale))/2+(x+.5)*scale),round(60+(y+.5)*scale)
def contact(hwnd,x,y,hold=.15):
 px,py=client_point(hwnd,x,y);lp=(py<<16)|(px&65535)
 post(hwnd,0x201,1,lp);time.sleep(hold);post(hwnd,0x202,0,lp);time.sleep(.08)
def capture_window(hwnd,path):
 r=W.RECT();assert u.GetWindowRect(hwnd,ctypes.byref(r));w,h=r.right-r.left,r.bottom-r.top
 assert 100<=w<=4096 and 100<=h<=4096
 dc=u.GetWindowDC(hwnd);memory=g.CreateCompatibleDC(dc);bitmap=g.CreateCompatibleBitmap(dc,w,h);old=g.SelectObject(memory,bitmap)
 try:
  assert u.PrintWindow(hwnd,memory,2),'Actual GDI window capture failed'
  g.SelectObject(memory,old)
  header=Header(ctypes.sizeof(Header),w,-h,1,32,0,w*h*4,0,0,0,0);bits=ctypes.create_string_buffer(w*h*4)
  assert g.GetDIBits(memory,bitmap,0,h,bits,ctypes.byref(header),0)==h
  im=Image.frombuffer('RGB',(w,h),bits.raw,'raw','BGRX',0,1);assert any(lo!=hi for lo,hi in im.getextrema()),'Blank actual window'
  im.save(path)
 finally:
  g.SelectObject(memory,old);g.DeleteObject(bitmap);g.DeleteDC(memory);u.ReleaseDC(hwnd,dc)
def extract(key,spec):
 matches=list((a.incoming/key).rglob(spec['zip']));assert len(matches)==1
 raw=matches[0].read_bytes();assert sha(raw)==spec['sha256'],'Selected Windows ZIP differs'
 target=a.incoming/'native-unpacked'/key;target.mkdir(parents=True,exist_ok=False)
 with zipfile.ZipFile(matches[0]) as z:
  seen=set()
  for item in z.infolist():
   pp=PurePosixPath(item.filename);assert not pp.is_absolute() and '..' not in pp.parts and '\\' not in item.filename and ':' not in item.filename
   assert stat.S_IFMT(item.external_attr>>16)!=stat.S_IFLNK and item.filename not in seen;seen.add(item.filename)
  assert len(seen)<5000 and sum(i.file_size for i in z.infolist())<500_000_000 and z.testzip() is None
  roots={PurePosixPath(n).parts[0] for n in seen};assert len(roots)==1;z.extractall(target)
 root=target/roots.pop();receipt=json.loads((root/'NATIVE-RECEIPT.json').read_text());assert receipt['archive_commit']==spec['commit']
 return root,receipt
selection=json.loads(a.selection.read_text());report={'format':1,'platform':platform.platform(),'scope':'Downloaded self-contained EXEs; actual top-level windows, ordinary keyboard/pointer messages, built-in screenshot key and GDI captures','physical_acceptance':'NOT RUN','physical_operations':[],'products':{},'result':'INCOMPLETE'}
def checkpoint():
 (a.out/'review.json').write_text(json.dumps(report,indent=2)+'\n')
try:
 for name in ('native_windows_reference','native_windows_candidate'):
  spec=selection.get(name)
  if not spec:continue
  root,receipt=extract(name,spec);exe=root/'visions.exe';expected=sha(exe.read_bytes());assert expected==receipt['executable_sha256']
  data={'selection':spec,'executable_sha256':expected,'archive_receipt':receipt,'stages':[]};report['products'][name]=data
  catalog=subprocess.run([str(exe.resolve()),'list'],capture_output=True,text=True,timeout=30,check=True);data['catalog']=json.loads(catalog.stdout)
  launcher=(root/'000PLAY.bat').read_text();assert 'visions.exe' in launcher and 'window --travel 1' in launcher
  out=a.out/name;out.mkdir();log=(out/'execution.log').open('w');proc=subprocess.Popen([str(exe.resolve()),'window','--travel','1'],cwd=root,stdout=log,stderr=subprocess.STDOUT)
  hwnd=None
  try:
   hwnd=wait_for_window(proc.pid,'CYDVISI0NS');time.sleep(.25);data['window_title']=title(hwnd)
   def stage(label):
    f=root/'visions-screenshot.bmp'
    if f.exists():f.unlink()
    key(hwnd,ord('S'))
    for _ in range(100):
     if f.exists() and f.stat().st_size>100:break
     time.sleep(.05)
    assert f.exists(),'Screenshot key did not execute'
    im=Image.open(f);im.load();assert im.size==(320,240);im.save(out/(label+'-frame.png'))
    capture_window(hwnd,out/(label+'-window.png'))
    data['stages'].append({'name':label,'frame_sha256':sha(f.read_bytes()),'window_title':title(hwnd)});checkpoint()
   stage('forest-opening');key(hwnd,0x25,.35);key(hwnd,0x26);time.sleep(.6);key(hwnd,0x20);stage('forest-turn-and-forward')
   key(hwnd,0x28);time.sleep(.35);key(hwnd,0x20);stage('forest-reverse-and-stop')
   contact(hwnd,310,50,.25);stage('forest-independent-view')
   assert len({s['frame_sha256'] for s in data['stages']})>=3,'Ordinary travel/view produced no material frame change'
   for number,label in [(1,'amber-rift'),(2,'amberbreak-forest'),(3,'low-squall')]+([(4,'lumenopolis')] if name.endswith('candidate') else []):
    key(hwnd,ord(str(number)));time.sleep(.2)
    if number==4:key(hwnd,0x26);time.sleep(.8);key(hwnd,0x20)
    stage(label)
   key(hwnd,ord('H'));time.sleep(.1);stage('controls-menu');key(hwnd,0x70)
   dialog=wait_for_window(proc.pid,'#32770');texts=[title(dialog)]
   @CB
   def child(h,_):
    texts.append(title(h));return True
   u.EnumChildWindows(dialog,child,0);data['help_text']='\n'.join(texts)
   if name.endswith('candidate'):
    assert '012' in data['help_text'] and '1/2/3/4' in data['help_text'] and 'lumenopolis' in data['help_text'].lower(),data['help_text']
   else:assert '011' in data['help_text']
   capture_window(dialog,out/'actual-help-window.png');post(dialog,0x10);time.sleep(.1)
   assert sha(exe.read_bytes())==expected;data['result']='PASS';checkpoint()
  finally:
   if hwnd and u.IsWindow(hwnd):post(hwnd,0x10)
   try:proc.wait(timeout=5)
   except subprocess.TimeoutExpired:proc.kill();proc.wait(timeout=5)
   log.close()
 assert report['products'],'No selected native Windows package'
 report['result']='PASS'
except Exception as error:
 report['result']='FAIL';report['failure']=repr(error);raise
finally:
 checkpoint();print(json.dumps({'result':report['result'],'products':{k:v.get('result','INCOMPLETE') for k,v in report['products'].items()}},indent=2))
