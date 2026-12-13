from pathlib import Path
import json,time,statistics
import serial
s=serial.Serial(port=None,baudrate=115200,timeout=.1,write_timeout=1)
s.port='COM14';s.dtr=False;s.rts=False;s.open()
def quick_status():
 s.reset_input_buffer();s.write(b'?');s.flush()
 end=time.monotonic()+2.6; d={}
 while time.monotonic()<end:
  line=s.readline().decode('utf8','replace').strip()
  if line.startswith('{'):
   try:
    row=json.loads(line);d[row['type']]=row
   except (ValueError,KeyError):pass
  if {'cavern-raster','cavern-interlace','cavern-research-status','cavern-gouraud-profile','atlas-view'}<=d.keys():return d
 raise RuntimeError(('Incomplete telemetry',list(d)))
steps=[('auto-idle',b'B',76800),('auto-straight',b'Bt',19200),('auto-turn',b'BT',8560),('fixed-half',b'C',19200),('fixed-third',b'D',8560),('fixed-quarter',b'E',4800),('auto-idle-repeat',b'B',76800),('menu-native',b'u',76800)]
rows=[]
try:
 for label,key,expected in steps:
  s.write(key);s.flush();time.sleep(.95)
  prev=-1
  for i in range(3):
   time.sleep(.35)
   d=quick_status();q=d['cavern-research-status'];r=d['cavern-raster'];g=d['cavern-gouraud-profile'];a=d['atlas-view'];f=d['cavern-interlace']
   assert q['frames']>prev and r['samples']==expected and a['height']==320 and g['lcd_hz']==80000000 and not a['field_group'],(label,expected,d)
   assert f['pixels']==76800 and f['windows']==30 and not f['field_failures'] and not q['input_drops'],(label,f)
   rows.append(dict(mode=label,frame=q['frames'],pose=[q[k] for k in ('x','y','z','heading','pitch','speed')],samples=r['samples'],projection_us=q['projection_us'],interval_us=q['completed_interval_us'],steps=q['frame_ray_steps'],panels=f['windows'],drops=q['input_drops'],input_gap_ms=q['input_gap_ms_max'],heap_min=q['heap_min'],session_bytes=q['session_bytes'],native_aborts=r['native_aborts']))
   Path('com14-fullscreen001-bench.json').write_text(json.dumps(rows,indent=2)+'\n')
   prev=q['frames']
  ms=statistics.median(x['interval_us'] for x in rows[-3:])/1000
  print(label,round(1000/ms,3),round(ms,2),expected,flush=True)
  if label=='menu-native':s.write(b'u');s.flush()
finally:
 try:s.write(b'B');s.flush()
 finally:s.close()
