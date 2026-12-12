#!/usr/bin/env python3
"""Make exact registered comparison images and a labelled host-only preview.
The MP4 playback rate is an editorial capture rate, never a device FPS claim.
"""
import argparse,csv,json,pathlib,subprocess
import numpy as np
from PIL import Image,ImageDraw,ImageFont
p=argparse.ArgumentParser();p.add_argument('--reference',type=pathlib.Path,required=True);p.add_argument('--mesh',type=pathlib.Path,required=True);p.add_argument('--out',type=pathlib.Path,required=True);p.add_argument('--video',action='store_true');p.add_argument('--worst',action='store_true');a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True)
r=np.fromfile(a.reference/'frames.rgb565',dtype='<u2').reshape(-1,240,320);m=np.fromfile(a.mesh/'frames.rgb565',dtype='<u2').reshape(-1,240,320);assert r.shape==m.shape
rows=list(csv.DictReader((a.mesh/'frames.csv').open()));font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',10)
def rgb(q):return np.stack([((q>>11)*255//31),(((q>>5)&63)*255//63),((q&31)*255//31)],axis=-1).astype(np.uint8)
def frame(i):
 im=Image.new('RGB',(960,280),(12,16,24));d=ImageDraw.Draw(im)
 for x,title in [(5,'Native DDA reference'),(325,'Native surface mesh - guarded edges'),(645,'RGB565 differences (magenta)')]:d.text((x,4),title,font=font,fill='white')
 title=f'HOST ONLY | frame {i} | fresh 320x240 each | changed {int((r[i]!=m[i]).sum())}/76800 | 10 fps preview is not board FPS'
 d.text((5,22),title,font=font,fill=(200,210,220));im.paste(Image.fromarray(rgb(r[i])),(0,40));im.paste(Image.fromarray(rgb(m[i])),(320,40));diff=np.zeros((240,320,3),dtype=np.uint8);diff[r[i]!=m[i]]=[255,40,180];im.paste(Image.fromarray(diff),(640,40));return im
if a.video:
 cmd=['ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s','960x280','-r','10','-i','pipe:0','-an','-c:v','libx264','-crf','16','-pix_fmt','yuv420p','-movflags','+faststart',str(a.out/'host-walkthrough.mp4')]
 proc=subprocess.Popen(cmd,stdin=subprocess.PIPE)
 for i in range(len(r)):
  im=frame(i);proc.stdin.write(im.tobytes())
  if i in [0,18,31,48,63,75,83,95]:im.save(a.out/f'walk-{i:03}.png')
 proc.stdin.close();assert proc.wait()==0
else:
 for i in range(len(r)):frame(i).save(a.out/f'pair-{i:03}.png')
if a.worst:
 rd=np.fromfile(a.reference/'depth.f32',dtype='<f4').reshape(240,320);md=np.fromfile(a.mesh/'depth.f32',dtype='<f4').reshape(240,320);delta=np.abs(rd-md);mask=delta>.0005
 im=Image.new('RGB',(960,560),(12,16,24));im.paste(frame(0),(0,0));d=ImageDraw.Draw(im)
 for x,title in [(5,'Reference depth: 0..128 cells (black..white)'),(325,'Mesh depth: same fixed 0..128-cell scale'),(645,'Depth differences > 0.0005 cell (magenta)')]:d.text((x,284),title,font=font,fill='white')
 d.text((5,302),f'Selected pose yaw {rows[0]['heading']}, pitch {rows[0]['pitch']} | mismatched depth pixels {int(mask.sum())} | max delta {float(delta.max()):.6f} cells',font=font,fill=(200,210,220))
 for x,data in [(0,rd),(320,md)]:gray=np.clip(data/128*255,0,255).astype(np.uint8);im.paste(Image.fromarray(np.repeat(gray[:,:,None],3,axis=2)),(x,320))
 diff=np.zeros((240,320,3),dtype=np.uint8);diff[mask]=[255,40,180];im.paste(Image.fromarray(diff),(640,320));im.save(a.out/'worst-yaw-rgb-depth.png')
 summary={'rgb_changed':int((r[0]!=m[0]).sum()),'depth_changed_above_0_0005':int(mask.sum()),'max_depth_delta_cells':float(delta.max()),'hit_mismatch':int(np.count_nonzero((rd==0)!=(md==0))),'physical_run':False}
 (a.out/'worst-summary.json').write_text(json.dumps(summary,indent=2)+'\n')
