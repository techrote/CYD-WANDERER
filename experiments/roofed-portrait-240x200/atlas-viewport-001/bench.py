from pathlib import Path
import json,time,statistics,serial
pat=Path('bench-portrait.py').read_text(encoding='utf-8').split('try:\n # Opening')[0]
exec(pat)
def status():
 s.reset_input_buffer();s.write(b'?');s.flush()
 end=time.monotonic()+2.2; d={}
 while time.monotonic()<end:
  line=s.readline().decode('utf8','replace').strip()
  if line.startswith('{'):
   try:
    row=json.loads(line); d[row['type']]=row
   except (ValueError,KeyError):pass
  if {'cavern-raster','cavern-interlace','cavern-research-status','cavern-gouraud-profile','atlas-view'}<=d.keys():return d
 raise RuntimeError(('Incomplete telemetry',list(d)))
modes={'A':('native',0),'B':('adaptive-active',0),'C':('corners-active',0),'D':('field1',1),'E':('field4',4),'F':('field2',2),'G':('fixed-half',0),'H':('fixed-third',0),'I':('fixed-quarter',0)}
samples=[]
try:
 for h,view,keys in [(180,b'X','ADF'),(160,b'Y','ABCDEFGHI'),(120,b'Z','ABCDEFGHI'),(180,b'X','A')]:
  for key in keys:
   label,group=modes[key];s.write(view+key.encode()+ (b'~' if key in 'BC' else b''));s.flush()
   time.sleep(.87)
   last=-1
   for rep in range(3):
    time.sleep(.29)
    d=status(); q=d['cavern-research-status'];r=d['cavern-raster'];f=d['cavern-interlace'];g=d['cavern-gouraud-profile']; a=d['atlas-view']
    expect=dict(A=h*240,B=h//2*120,C=h//2*120+r['edge_rays'],D=h*120,E=h*120,F=h*120,G=h//2*120,H=(h+2)//3*80,I=(h+3)//4*60)[key]
    assert q['frames']>last and r['samples']==expect and a['height']==h and a['field_group']==group and g['lcd_hz']==80000000,(key,h,d)
    assert f['pixels']==(38400 if group else 76800) and f['windows']==(120//group if group else 30),f
    assert not f['field_failures'] and not q['input_drops'],(f,q)
    samples.append(dict(view=h,mode=label,frames=q['frames'],pose=[q[k] for k in ('x','y','z','heading','pitch','speed')],samples=r['samples'],present_us=q['completed_interval_us'],projection_us=q['projection_us'],steps=q['frame_ray_steps'],spi_ownership_us=r['spi_ownership_us'],windows=f['windows'],phase=f['last_field'],field_failures=f['field_failures'],pixels=f['pixels'],drops=q['input_drops'],queue=q['input_queue_highwater']))
    last=q['frames']
    Path('com13-viewport001-bench.json').write_text(json.dumps(samples,indent=2)+'\n')
   subset=samples[-3:];ms=statistics.median(x['present_us'] for x in subset)/1000
   print(h,label,round(1000/ms,3),round(ms,2),statistics.median(x['steps'] for x in subset),flush=True)
finally:
 try:s.write(b'YA');s.flush()
 finally:s.close()
