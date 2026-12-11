#!/usr/bin/env python3
"""Independent current owner archives and selected-palette replay; no product changes."""
from pathlib import Path
import csv,hashlib,json,os,platform,shutil,statistics,struct,subprocess,tempfile,time,zipfile,zlib
HERE=Path(__file__).resolve().parent;REPO=HERE.parents[1];OUT=HERE/'generated'
CURRENT='d830740d24ecd5405d8491469dba0b25e634b03a';TREE='53878ffbd48dfea922ca06c543ccde8edd56f0fb'
FALLBACK='f64a370c22f233f34c713420aed079364655c328'
RESEARCH='c5a91ae0f840b03cfc08c56bb3b16633efdb6a0f'
RESEARCH_DIR='research/roofed-atlas-depth-cues-004/'
RUN=48692383645;PREFIX='experiments/voxel-frontiers-003/'
TMP=Path(tempfile.mkdtemp(prefix='voxel004-warm-review-',dir=os.environ.get('RUNNER_TEMP')))
def sha(data):return hashlib.sha256(data).hexdigest()
def write(path,value):
 path.parent.mkdir(parents=True,exist_ok=True);path.write_text(json.dumps(value,indent=2)+'\n')
def command(args,cwd=None,output=None):
 r=subprocess.run(list(map(str,args)),cwd=cwd,capture_output=True,text=True)
 if output:output.parent.mkdir(parents=True,exist_ok=True);output.write_text(r.stdout);output.with_suffix(output.suffix+'.stderr').write_text(r.stderr)
 if r.returncode:raise RuntimeError(str(args)+'\n'+r.stdout[-2000:]+r.stderr[-3000:])
 return r.stdout
def git(*args):return subprocess.check_output(['git','-C',str(REPO),*args])
def api(path):return json.loads(command(['gh','api','repos/techrote/CYD-WANDERER/'+path]))
OUT.mkdir(parents=True,exist_ok=True);verification=OUT/'verification';verification.mkdir(exist_ok=True)
workflow=api('actions/runs/'+str(RUN));assert workflow['head_sha']==CURRENT and workflow['conclusion']=='success'
jobs=api('actions/runs/'+str(RUN)+'/jobs?per_page=100');assert len(jobs['jobs'])==15 and all(j['conclusion']=='success' for j in jobs['jobs'])
write(verification/'workflow.json',workflow);write(verification/'workflow-jobs.json',jobs)
source=TMP/'source';command(['git','-C',REPO,'worktree','add','--detach',source,CURRENT])
assert command(['git','-C',source,'rev-parse','HEAD^{tree}']).strip()==TREE
assert not command(['git','-C',source,'status','--porcelain']).strip()
src=source/PREFIX
changed=git('diff','--name-only',FALLBACK,CURRENT).decode().splitlines()
expected=['README.md','cavern/cavern.cpp','docs/continuation-004/RECOVERY.json','docs/continuation-004/WARM-LOWER-FLOOR.md','tools/build_media.py']
assert sorted(changed)==sorted(PREFIX+n for n in expected),changed
(verification/'f64-to-candidate.patch').write_bytes(git('diff','--binary',FALLBACK,CURRENT))
write(verification/'source-boundary.json',{'product_commit':CURRENT,'tree':TREE,'qualified_fallback':FALLBACK,'changed_files':changed,'workflow_and_tests_unchanged':True,'physical_operations':[]})
metadata=api('actions/runs/'+str(RUN)+'/artifacts?per_page=100');write(verification/'artifact-metadata.json',metadata)
artifacts=[]
for label,prefix in [('packages','frontiers-packages-'),('cavern','frontiers-cavern-research-'),('native','frontiers-native-'),('cross-runtime','frontiers-cross-runtime-')]:
 matches=[a for a in metadata['artifacts'] if a['name']==prefix+CURRENT]
 assert len(matches)==1,(label,len(matches))
 a=matches[0];assert not a['expired'] and a['workflow_run']['head_sha']==CURRENT
 artifacts.append((label,a))
outer=[];inners={}
for label,a in artifacts:
 dest=TMP/(label+'.zip')
 with dest.open('wb') as f:subprocess.run(['gh','api','repos/techrote/CYD-WANDERER/actions/artifacts/'+str(a['id'])+'/zip'],stdout=f,check=True)
 digest=sha(dest.read_bytes());assert dest.stat().st_size==a['size_in_bytes'] and 'sha256:'+digest==a['digest'],label
 outer.append({'artifact_id':a['id'],'name':a['name'],'bytes':dest.stat().st_size,'sha256':digest})
 with zipfile.ZipFile(dest) as z:
  assert z.testzip() is None
  if label in ('packages','cavern'):
   for item in z.infolist():
    if item.filename.endswith('.zip'):
     filename=Path(item.filename).name;assert filename not in inners
     target=TMP/filename;target.write_bytes(z.read(item));inners[filename]=target
  elif label=='native':
   for n in ['ray-setup/trials.csv','ray-setup/summary.json','ray-setup/source-identity.json','crown-compatibility/receipt.json','native/cavern-test_cavern.log','native/cavern-test_crown_return.log','native/cavern-test_ladder_resume-captures/ladder-resume.json','native/sideworld-test_frontier.log','native/sideworld-test_ending_presentation.log']:
    target=OUT/'hosted-final'/n;target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(z.read(n))
  else:
   for n in z.namelist():
    if n.endswith('.json'):
     target=OUT/'hosted-final'/Path(n).name;target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(z.read(n))
expected_names={'CYD-VOXEL-FRONTIERS-004-BROWSER.zip','CYD-VOXEL-FRONTIERS-004-FIRMWARE.zip','CYD-ROOFED-ATLAS-004-RESEARCH.zip'}
assert set(inners)==expected_names
inventory=[]
for name,path in sorted(inners.items()):
 with zipfile.ZipFile(path) as z:
  assert z.testzip() is None
  files=[{'path':i.filename,'bytes':i.file_size,'sha256':sha(z.read(i))} for i in z.infolist() if not i.is_dir()]
 inventory.append({'file':name,'bytes':path.stat().st_size,'sha256':sha(path.read_bytes()),'files':files})
write(verification/'archives-and-inventory.json',{'run_id':RUN,'commit':CURRENT,'tree':TREE,'outer':outer,'inner':inventory})
browser=inners['CYD-VOXEL-FRONTIERS-004-BROWSER.zip'];firmware=inners['CYD-VOXEL-FRONTIERS-004-FIRMWARE.zip'];cave=inners['CYD-ROOFED-ATLAS-004-RESEARCH.zip']
command(['python3',src/'tools/verify_packages.py',browser,firmware,'--repo',source,'--extract-parent',TMP/'packages','--report',verification/'browser-and-firmware.json'],output=verification/'portfolio.log')
command(['python3',src/'tools/verify_cavern_research.py',cave,'--repo',source,'--output',TMP/'cave-verification'],output=verification/'cave.log')
shutil.copy2(TMP/'cave-verification/independent-verification.json',verification/'cavern-research.json')
portfolio=json.loads((verification/'browser-and-firmware.json').read_text());cave_report=json.loads((verification/'cavern-research.json').read_text())
assert portfolio['status']=='PASS' and cave_report['result']=='PASS'
for p in portfolio['packages']:assert p['source']['candidate_commit']==CURRENT and p['source']['candidate_tree']==TREE
assert cave_report['commit']==CURRENT and cave_report['tree']==TREE
# Observe the actual compiled target palette table, separately from source receipts.
# Optimizers need not preserve this exact table representation, so absent bytes are
# reported as unobserved rather than weakening any mandatory source/ELF binding.
colors=[8,14,23,91,127,146,138,111,77,184,118,79,122,106,164,248,184,88,104,225,184,178,94,74]
warm_bytes=struct.pack('<24I',*colors);colors[6:9]=[79,102,113];old_bytes=struct.pack('<24I',*colors)
cave_root=Path(cave_report['extracted_root']);palette_observation={}
for label,expected_digest in [('application',cave_report['application']['sha256']),('elf',cave_report['linked_resources']['elf_sha256'])]:
 matches=[p for p in cave_root.rglob('*') if p.is_file() and p.suffix in ('.bin','.elf') and sha(p.read_bytes())==expected_digest]
 assert len(matches)==1,(label,len(matches))
 raw=matches[0].read_bytes()
 palette_observation[label]={'sha256':expected_digest,'warm_table_occurrences':raw.count(warm_bytes),'warm_table_first_file_offset':raw.find(warm_bytes),'legacy_table_occurrences':raw.count(old_bytes),'scope':'Read-only compiled bytes; no device execution'}
write(verification/'target-palette-observation.json',palette_observation)
# Fresh normal production rendering must reproduce the accepted warm-only hypothesis.
command(['git','fetch','--depth','1','origin',RESEARCH])
research=json.loads(git('show',RESEARCH+':'+RESEARCH_DIR+'generated/RESULT.json'))
expected_capture=research['captures']['warm-lower']
assert sha((HERE/'capture.cpp').read_bytes())==expected_capture['capture_driver_sha256']
captures=OUT/'captures';captures.mkdir(exist_ok=True)
command(['g++','-std=c++17','-O2','-fno-fast-math','-ffp-contract=off','-I',src,HERE/'capture.cpp',src/'cavern/cavern.cpp','-o',TMP/'capture'],output=captures/'compile.log')
command([TMP/'capture',captures],output=captures/'views.jsonl')
views=[json.loads(line) for line in (captures/'views.jsonl').read_text().splitlines()]
assert views==expected_capture['views'],'actual normal candidate does not reproduce accepted warm-only views'
assert sha((captures/'ordinary-input.csv').read_bytes())==expected_capture['ordinary_input_sha256']
def chunk(kind,data):return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data)&0xffffffff)
def png(rgb):
 raw=b''.join(b'\0'+rgb[y*960:(y+1)*960] for y in range(240))
 return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',320,240,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(raw,9))+chunk(b'IEND',b'')
frames=[]
for ppm in sorted(captures.glob('*.ppm')):
 raw=ppm.read_bytes();prefix=b'P6\n320 240\n255\n';assert raw.startswith(prefix);rgb=raw[len(prefix):];assert len(rgb)==230400
 encoded=png(rgb);ppm.with_suffix('.png').write_bytes(encoded);ppm.unlink()
 record={'view':ppm.stem,'rgb_sha256':sha(rgb),'png_sha256':sha(encoded)};frames.append(record)
assert frames==expected_capture['frames'],'actual current pixels differ from the accepted research palette'
write(captures/'receipt.json',{'result':'PASS','product_commit':CURRENT,'tree':TREE,'research_commit':RESEARCH,'normal_build_no_retained_geometry_define':True,'capture_driver_sha256':sha((HERE/'capture.cpp').read_bytes()),'ordinary_input_sha256':expected_capture['ordinary_input_sha256'],'views':views,'frames':frames,'host':platform.platform(),'compiler':command(['g++','--version']).splitlines()[0],'physical':'NOT RUN'})
# Actual extracted cave WASM through the normal Firefox page and ordinary DOM keys.
browser_package=next(p for p in portfolio['packages'] if p['kind']=='browser')
command(['python3',HERE/'verify_wasm.py',browser_package['extracted_root'],captures,OUT/'wasm-captures'],output=OUT/'wasm-review.log')
wasm_review=json.loads((OUT/'wasm-captures/RESULT.json').read_text())
assert wasm_review['result']=='PASS' and len(wasm_review['captures'])==8
# Keep interpretation of controlled legacy palette and real warm palette separate.
ratios=sorted(float(r['ratio']) for r in csv.DictReader((OUT/'hosted-final/ray-setup/trials.csv').open()))
tails={'samples':len(ratios),'median':statistics.median(ratios),'p05':ratios[int(.05*(len(ratios)-1))],'p95':ratios[int(.95*(len(ratios)-1))],'p99':ratios[int(.99*(len(ratios)-1))],'maximum':max(ratios),'slower_pairs':sum(r>1 for r in ratios),'scope':'Actual candidate retained003 geometry and palette versus frozen30e5e2ff renderer. No physical FPS claim.'}
write(OUT/'retained-palette-tails.json',tails)
for name in ['summary.json','trials.csv']:
 target=OUT/'warm-palette-research'/name;target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(git('show',RESEARCH+':'+RESEARCH_DIR+'generated/warm-lower/equivalence/'+name))
resources={'cavern':{k:cave_report[k] for k in ['application','linked_resources','partitions']}}
for p in portfolio['packages']:resources[p['kind']]=p['details']
write(OUT/'resources-and-runtime.json',resources)
summary={'result':'PASS','product_commit':CURRENT,'product_tree':TREE,'run_id':RUN,'jobs_passed':15,'review_workflow_commit':os.environ.get('GITHUB_SHA'),'utc':time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime()),'qualified_fallback':FALLBACK,'owner_files':{p['kind']:p['files'] for p in portfolio['packages']}|{'cavern':cave_report['files']},'warm_only_research_views_exact':len(views),'normal_extracted_firefox_wasm_views_exact':len(wasm_review['captures']),'browser_clock':'CONTROLLED ACCELERATED fixed-step ordinary DOM replay; NOT real-time RAF','geometry_controls_service_unchanged_from_f64':True,'firmware_or_wasm_recompiled_by_this_reviewer':False,'physical_acceptance':'NOT RUN','physical_operations':[]}
write(OUT/'RESULT.json',summary)
files=[{'path':str(p.relative_to(HERE)),'bytes':p.stat().st_size,'sha256':sha(p.read_bytes())} for p in sorted(HERE.rglob('*')) if p.is_file() and p.name!='MANIFEST.json']
write(HERE/'MANIFEST.json',{'product_commit':CURRENT,'product_tree':TREE,'files':files})
print(json.dumps(summary))
