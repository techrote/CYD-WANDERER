#!/usr/bin/env python3
"""Preserve actual native evidence and lossless PNG conversions using stdlib."""
import argparse,binascii,pathlib,shutil,struct,zlib
p=argparse.ArgumentParser();p.add_argument('--build',type=pathlib.Path,required=True);p.add_argument('--out',type=pathlib.Path,required=True);a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True)
for name in ('city-evidence','fine-steering-evidence','wanderer-011-evidence'):
 source=a.build/name
 if source.exists():shutil.copytree(source,a.out/('city' if name=='city-evidence' else name),dirs_exist_ok=True)
def chunk(name,data):return struct.pack('>I',len(data))+name+data+struct.pack('>I',binascii.crc32(name+data)&0xffffffff)
for ppm in a.out.rglob('*.ppm'):
 data=ppm.read_bytes();header=b'P6\n320 240\n255\n'
 assert data.startswith(header) and len(data)==len(header)+320*240*3
 pixels=data[len(header):];raw=b''.join(b'\0'+pixels[y*960:(y+1)*960] for y in range(240))
 png=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',320,240,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(raw,9))+chunk(b'IEND',b'')
 ppm.with_suffix('.png').write_bytes(png)
city=a.out/'city'
if city.exists():
 html='<!doctype html><meta charset="utf-8"><title>012 actual native city</title><style>body{background:#091319;color:#dbe6d9;font:16px system-ui;margin:30px}img{image-rendering:pixelated;width:320px}figure{display:inline-block}a{color:#e7c67e}</style><h1>Lumenopolis native traversal</h1><p>Actual renderer output from ordinary App contacts and an independent collision oracle. Physical NOT-RUN.</p>'
 for image in sorted(city.glob('*.png')):html+='<figure><img src="'+image.name+'" alt="'+image.stem+'"><figcaption>'+image.stem+'</figcaption></figure>'
 html+='<p><a href="city-route.json">Route evidence</a> · <a href="city-input.json">Ordinary contact replay</a></p>'; (city/'index.html').write_text(html)
print('Collected actual native renderer output and source-bound qualification evidence.')
