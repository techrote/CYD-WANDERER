
import serial,json,time,sys,os
from concurrent.futures import ThreadPoolExecutor
# This changes the selected test effect but does not flash or reset a board.
# Example: WANDER_PORTS=COM13:55,COM14:64,COM9:89
ports=dict(x.split(':') for x in os.environ['WANDER_PORTS'].split(','))
def run(pair):
 port,fx=pair
 def emit(tag,data):
  print(json.dumps({'port':port,'fx':int(fx),'tag':tag,'data':data}),flush=True)
 try:
  p=serial.Serial();p.port=port;p.baudrate=115200;p.timeout=.12;p.dtr=False;p.rts=False;p.open()
  def listen(sec,until=False):
   d={}
   end=time.monotonic()+sec
   while time.monotonic()<end:
    try: j=json.loads(p.readline())
    except (ValueError,UnicodeError):continue
    k=j.get('type','')
    if k in ('wander_perf','status','wander_pose','error'): d[k]=j
    if until and k=='wander_pose':break
   return d
  def send(s):
   p.write((s+'\n').encode())
  def status(label):
   send('status')
   d=listen(4,True)
   m=d.get('wander_perf',{});q=d.get('wander_pose',{})
   n=m.get('interval_count',0); us=m.get('interval_sum_us',0)
   own={k:v for k,v in d.get('status',{}).items() if k in ('scene','preset','ready','touch_ready','parallel','compute','dropped_steps','input_drops','telemetry_drops','transport','strip_rows','paused','hud')}
   emit(label,{'status':own,'perf':m,'pose':q,'fps':round(1e6*n/us,3) if n and us else None})
   return q
  status('boot')
  send('fx '+fx+' stock')
  listen(1.5)
  status('stock_reset')
  listen(3.5)
  status('stock_1')
  listen(3.5)
  status('stock_2')
  send('fx '+fx)
  listen(1.5)
  status('travel_reset')
  listen(3.5)
  status('straight')
  send('steer left')
  listen(1.25)
  status('left_release')
  listen(2.5)
  status('left_heading_held')
  send('steer right')
  listen(1.25)
  status('right_release')
  listen(2.5)
  status('right_heading_held')
  send('steer reverse')
  listen(1)
  status('reverse')
  p.close()
 except Exception as e:emit('error',str(e))
with ThreadPoolExecutor(max_workers=len(ports)) as ex: list(ex.map(run,ports.items()))
