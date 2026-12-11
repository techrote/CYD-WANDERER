#!/usr/bin/env python3
"""Bounded same-geometry native visual counterfactual. Frozen product unchanged."""
from pathlib import Path
import csv,difflib,hashlib,importlib.util,json,os,shutil,statistics,struct,subprocess,tempfile,time,zlib
HERE=Path(__file__).resolve().parent;REPO=HERE.parents[1];OUT=HERE/'generated'
PRODUCT='f64a370c22f233f34c713420aed079364655c328';TREE='0a9c40e99724e67e8ed2a64168e6d7c1f8c003ad'
EVIDENCE='08cc10a4e9e8b219fdb6e5b0cd78922031dc4f3b';PREFIX='experiments/voxel-frontiers-003/'
TMP=Path(tempfile.mkdtemp(prefix='cave-depth-cues-',dir=os.environ.get('RUNNER_TEMP')));OUT.mkdir(parents=True,exist_ok=True)
def sha(x):return hashlib.sha256(x).hexdigest()
def write(p,v):p.parent.mkdir(parents=True,exist_ok=True);p.write_text(json.dumps(v,indent=2)+'\n')
def run(args,cwd=None,log=None):
 r=subprocess.run(list(map(str,args)),cwd=cwd,capture_output=True,text=True)
 if log:log.parent.mkdir(parents=True,exist_ok=True);log.write_text(r.stdout);log.with_suffix(log.suffix+'.stderr').write_text(r.stderr)
 if r.returncode:raise RuntimeError(str(args)+'\n'+r.stdout[-1200:]+r.stderr[-2000:])
 return r.stdout
def git(*args):return subprocess.check_output(['git','-C',str(REPO),*args])
run(['git','fetch','--depth','1','origin',EVIDENCE])
source=TMP/'source';run(['git','-C',REPO,'worktree','add','--detach',source,PRODUCT])
assert run(['git','-C',source,'rev-parse','HEAD^{tree}']).strip()==TREE
assert not run(['git','-C',source,'status','--porcelain']).strip()
src=source/PREFIX;original=(src/'cavern/cavern.cpp').read_text()
def candidate(name):
 if name=='reference':return original
 assert original.count('{79,102,113}')==1
 value=original.replace('{79,102,113}','{138,111,77}')
 if name=='warm-and-upper':
  assert value.count('unsigned material=h.material;')==1
  value=value.replace('unsigned material=h.material;','unsigned material=h.material;\n if(h.axis==1&&dy<0.f&&h.y==4&&material==1)material=4;')
 return value
names=['reference','warm-lower','warm-and-upper'];summaries={};views={};rgbs={}
def png_chunk(kind,data):return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data)&0xffffffff)
def png(path,rgb,w=320,h=240):
 assert len(rgb)==w*h*3
 rows=b''.join(b'\0'+rgb[y*w*3:(y+1)*w*3] for y in range(h))
 data=b'\x89PNG\r\n\x1a\n'+png_chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+png_chunk(b'IDAT',zlib.compress(rows,9))+png_chunk(b'IEND',b'')
 path.write_bytes(data)
# Actual production Session keyboard captures, all variants use identical inputs.
for name in names:
 out=OUT/name;out.mkdir(exist_ok=True);raw=candidate(name)
 (out/'renderer.patch').write_text(''.join(difflib.unified_diff(original.splitlines(True),raw.splitlines(True),fromfile='qualified-f64/cavern.cpp',tofile=name+'/cavern.cpp')))
 unit=TMP/(name+'.cpp');unit.write_text(raw.replace('#include "cavern.hpp"','#include "cavern/cavern.hpp"').replace('#include "../common/','#include "common/'))
 binary=TMP/('capture-'+name)
 run(['g++','-std=c++17','-O2','-fno-fast-math','-ffp-contract=off','-I',src,HERE/'capture.cpp',unit,'-o',binary],log=out/'compile.log')
 run([binary,out],log=out/'views.jsonl')
 poses=[json.loads(line) for line in (out/'views.jsonl').read_text().splitlines()];views[name]=poses;rgbs[name]={}
 for ppm in sorted(out.glob('*.ppm')):
  data=ppm.read_bytes();prefix=b'P6\n320 240\n255\n';assert data.startswith(prefix);rgb=data[len(prefix):]
  rgbs[name][ppm.stem]=rgb;png(ppm.with_suffix('.png'),rgb);ppm.unlink()
 summaries[name]={'renderer_sha256':sha(raw.encode()),'capture_driver_sha256':sha((HERE/'capture.cpp').read_bytes()),
  'ordinary_input_sha256':sha((out/'ordinary-input.csv').read_bytes()),'views':poses,
  'frames':[{'view':n,'rgb_sha256':sha(rgb),'png_sha256':sha((out/(n+'.png')).read_bytes())} for n,rgb in rgbs[name].items()]}
 assert len(poses)==8,'eight actual route/observation views'
 if name!='reference':
  assert (out/'ordinary-input.csv').read_bytes()==(OUT/'reference/ordinary-input.csv').read_bytes(),'ordinary-control authority differs'
  assert [{k:v for k,v in p.items() if k!='rgb565_fnv1a'} for p in poses]==[{k:v for k,v in p.items() if k!='rgb565_fnv1a'} for p in views['reference']]
  (out/'ordinary-input.csv').unlink() # Identical bytes retained once; all hashes recorded.
 write(out/'capture-receipt.json',summaries[name])
expected={'balcony-look-down':2904729897,'balcony-rail-look-down':131693761,'along-western-gallery':2006082217,'balcony-open-edge-look-down':2086759749}
for p in views['reference']:
 if p['view'] in expected:assert p['rgb565_fnv1a']==expected[p['view']],'qualified reference view changed'
# Separate camera method counterfactuals: identical occupancy, authority, ray counts and callbacks.
spec=importlib.util.spec_from_file_location('materializer',src/'cavern/run_ray_setup_comparison.py');helper=importlib.util.module_from_spec(spec);spec.loader.exec_module(helper)
base_driver=(src/'evidence/continuation-004/new-geometry/compare.cpp').read_text()
base_driver=base_driver.replace('uint64_t pixels=0;','uint64_t pixels=0,changedPixels=0;unsigned changedFrames=0;')
assert 'check(a==b,"every RGB565 pixel matches");' in base_driver
base_driver=base_driver.replace('check(a==b,"every RGB565 pixel matches");','unsigned differences=0;for(size_t i=0;i<a.size();++i)differences+=a[i]!=b[i];changedPixels+=differences;changedFrames+=differences!=0;')
base_driver=base_driver.replace('tick%8==0','tick%32==0').replace('n%4==0','n%16==0')
base_driver=base_driver.replace('matched_frames','compared_frames')
base_driver=base_driver.replace('<<pixels<<', '<<pixels<<",\\"changed_pixels\\":"<<changedPixels<<",\\"changed_frames\\":"<<changedFrames<<')
reference={n:(src/n).read_bytes() for n in helper.REFERENCE}
admission=git('show',EVIDENCE+':review/voxel-frontiers-004-final/admission.cpp').decode()
benchmarks={}
for name in names[1:]:
 out=OUT/name/'equivalence';out.mkdir(exist_ok=True);helper.materialize(out,reference)
 path=out/'candidate/cavern.cpp';value=path.read_text().replace('{79,102,113}','{138,111,77}')
 if name=='warm-and-upper':value=value.replace('unsigned material=h.material;','unsigned material=h.material;\n if(h.axis==1&&dy<0.f&&h.y==4&&material==1)material=4;')
 path.write_text(value);(out/'compare.cpp').write_text(base_driver);(out/'admission.cpp').write_text(admission)
 binary=TMP/('compare-'+name)
 run(['g++','-std=c++17','-O2','-Wall','-Wextra','-fno-fast-math','-ffp-contract=off',out/'compare.cpp',out/'reference/cavern.cpp',out/'candidate/cavern.cpp','-o',binary],log=out/'compile.log')
 result=json.loads(run([binary,out/'trials.csv'],log=out/'result.json'))
 geom=TMP/('geometry-'+name)
 run(['g++','-std=c++17','-O2','-fno-fast-math','-ffp-contract=off',out/'admission.cpp',out/'reference/cavern.cpp',out/'candidate/cavern.cpp','-o',geom],log=out/'geometry-compile.log')
 geometry=json.loads(run([geom,out/'cell-changes.csv'],log=out/'geometry.json'))
 assert geometry['air_to_solid']==geometry['solid_to_air']==geometry['old_pose_clearance_regressions']==0
 assert len((out/'cell-changes.csv').read_text().splitlines())==1,'material cells changed'
 rows=list(csv.DictReader((out/'trials.csv').open()));ratios=sorted(float(x['ratio']) for x in rows)
 summary={**result,'geometry':geometry,'pairs':len(rows),'median_ratio':statistics.median(ratios),
  'p05_ratio':ratios[int(.05*(len(ratios)-1))],'p95_ratio':ratios[int(.95*(len(ratios)-1))],
  'p99_ratio':ratios[int(.99*(len(ratios)-1))],'maximum_ratio':max(ratios),'adverse_pairs':sum(r>1 for r in ratios),
  'source_product':PRODUCT,'compiler':run(['g++','--version']).splitlines()[0],
  'scope':'Adjacent ABBA/BAAB host projection; all three ordinary routes plus braked pitch/yaw. Same geometry, authority, image dimensions, callbacks and ray-work. Pixels intentionally differ. No ESP32 timing.'}
 write(out/'summary.json',summary);benchmarks[name]=summary
# Matched unscaled frames, with one RGB-triptych per view. No interpolated image editing.
image_comparisons=[]
for view,ref in rgbs['reference'].items():
 variants=[rgbs[n][view] for n in names]
 triptych=b''.join(b''.join(rgb[y*960:(y+1)*960] for rgb in variants) for y in range(240))
 png(OUT/(view+'-comparison.png'),triptych,960,240)
 counts={name:sum(ref[i:i+3]!=rgbs[name][view][i:i+3] for i in range(0,len(ref),3)) for name in names[1:]}
 image_comparisons.append({'view':view,'changed_pixels':counts,'reference_pixels':76800})
write(OUT/'RESULT.json',{'status':'PASS','research_only':True,'selected_product_unchanged':PRODUCT,'tree':TREE,
 'variants':{'reference':'Qualified unchanged palette and rayColor','warm-lower':'Only lower-floor material2 RGB79,102,113 ->138,111,77','warm-and-upper':'Warm lower floor plus downward hits on y4 material1 mapped to existing upper-floor material4'},
 'captures':summaries,'comparisons':image_comparisons,'benchmarks':benchmarks,
 'physical_acceptance':'NOT RUN','firmware_or_wasm_built':False,'new_buffers':False,'projection_resolution':[160,120],
 'review_workflow_commit':os.environ.get('GITHUB_SHA'),'utc':time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime())})
files=[{'path':str(p.relative_to(HERE)),'bytes':p.stat().st_size,'sha256':sha(p.read_bytes())} for p in sorted(HERE.rglob('*')) if p.is_file() and p.name!='MANIFEST.json']
write(HERE/'MANIFEST.json',{'product_commit':PRODUCT,'product_tree':TREE,'files':files})
print(json.dumps({'status':'PASS','variants':names,'views_per_variant':8,'geometry':'identical in32 mechanism/archive states','benchmarks':{n:{k:v for k,v in x.items() if k in ['pairs','median_ratio','p95_ratio','adverse_pairs','reference_bytes','candidate_bytes']} for n,x in benchmarks.items()},'selected_product':PRODUCT}))
