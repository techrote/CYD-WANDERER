#!/usr/bin/env python3
"""Independent exact owner-archive and direct-donor inspection; no compilation."""
from pathlib import Path,PurePosixPath
import base64,hashlib,importlib.util,json,os,re,stat,struct,subprocess,tempfile,time,zipfile
HERE=Path(__file__).resolve().parent;REPO=HERE.parents[1];OUT=HERE/'generated'
E=json.loads((HERE/'expected-published-identities.json').read_text())
COMMIT='38d90e7ac1bfb149c77f94e0fc65c147fb64da58';TREE='324b217bfb0af8ada7effcba2d9a454e6ddd99a0'
DONOR='8a5cab55e814993361ba0aa3724746eacaa110a4';VOXEL='f64a370c22f233f34c713420aed079364655c328'
TMP=Path(tempfile.mkdtemp(prefix='native012-independent-',dir=os.environ.get('RUNNER_TEMP')));OUT.mkdir(parents=True,exist_ok=True)
def sha(x):return hashlib.sha256(x).hexdigest()
def require(v,message):
 if not v:raise AssertionError(message)
def write(name,value):(OUT/name).write_text(json.dumps(value,indent=2)+'\n')
def run(args,cwd=None,input=None,log=None):
 r=subprocess.run(list(map(str,args)),cwd=cwd,input=input,capture_output=True,text=True)
 if log:(OUT/log).write_text(r.stdout+r.stderr)
 if r.returncode:raise RuntimeError(str(args)+'\n'+r.stdout[-1000:]+r.stderr[-2000:])
 return r.stdout
def source(path):return subprocess.check_output(['git','-C',str(REPO),'show',COMMIT+':'+path])
require(run(['git','rev-parse',COMMIT+'^{tree}'],REPO).strip()==TREE,'exact archive tree')
def archive(path):
 with zipfile.ZipFile(path) as z:
  require(z.testzip() is None,'ZIP CRC');result={};folded=set();total=0
  for i in z.infolist():
   if i.is_dir():continue
   n=i.filename;p=PurePosixPath(n)
   require(str(p)==n and not n.startswith('/') and '\\' not in n and ':' not in n and '..' not in p.parts,'unsafe ZIP path')
   require(n not in result and n.casefold() not in folded and not stat.S_ISLNK(i.external_attr>>16),'ZIP duplicate/symlink')
   total+=i.file_size;require(i.file_size<100*1024*1024 and total<1024*1024*1024,'ZIP bound')
   folded.add(n.casefold());result[n]=z.read(i)
  return result
def one(files,suffix):
 names=[n for n in files if n.endswith(suffix)];require(len(names)==1,'one '+suffix);return files[names[0]]
def check_inventory(files):
 entries=json.loads(files['INVENTORY.json'])['files'];index={x['path']:x for x in entries}
 require(len(index)==len(entries) and set(index)==set(files)-{'INVENTORY.json','SHA256SUMS.txt'},'inventory population')
 for n,x in index.items():require(len(files[n])==x['bytes'] and sha(files[n])==x['sha256'],'inventory '+n)
 sums={}
 for line in files['SHA256SUMS.txt'].decode().splitlines():
  m=re.fullmatch(r'([0-9a-f]{64})  (.+)',line);require(m is not None and m[2] not in sums,'checksum record');sums[m[2]]=m[1]
 require(set(sums)==set(files)-{'SHA256SUMS.txt'},'checksum population')
 for n,h in sums.items():require(sha(files[n])==h,'checksum '+n)
 return {'status':'PASS','files':len(files),'inventory_entries':len(entries),'checksum_entries':len(sums)}
payloads={};outers={};packages={}
for kind in ['firmware','windows']:
 ex=E['packages'][kind];path=TMP/(kind+'-outer.zip')
 with path.open('wb') as f:subprocess.run(['gh','api','repos/techrote/CYD-WANDERER/actions/artifacts/'+str(ex['artifact'])+'/zip'],stdout=f,check=True)
 require(path.stat().st_size==ex['outer']['bytes'] and sha(path.read_bytes())==ex['outer']['sha256'],'outer identity '+kind)
 outer=archive(path);outers[kind]=outer;inner=TMP/ex['inner']['name'];inner.write_bytes(one(outer,ex['inner']['name']))
 require(inner.stat().st_size==ex['inner']['bytes'] and sha(inner.read_bytes())==ex['inner']['sha256'],'inner identity '+kind)
 raw=archive(inner);roots={PurePosixPath(n).parts[0] for n in raw};require(len(roots)==1,'single package root')
 root=next(iter(roots));files={n[len(root)+1:]:b for n,b in raw.items()};payloads[kind]=files
 packages[kind]={**ex,'independent':check_inventory(files)}
 write(kind+'-inventory.json',[{'path':n,'bytes':len(b),'sha256':sha(b)} for n,b in sorted(files.items())])
main=payloads['firmware'];native=payloads['windows'];receipt=json.loads(main['SOURCE-RECEIPT.json']);nr=json.loads(native['NATIVE-RECEIPT.json'])
require(receipt['repository_commit']==COMMIT and receipt['repository_tree']==TREE and not receipt['archive_candidate_dirty'],'evaluation source')
require(nr['archive_commit']==COMMIT and nr['archive_tree']==TREE and not nr['archive_candidate_dirty'],'native source')
patch=main['source/native-exploration-012.patch'];recipe=main['source/reconstruct.py']
require(patch==source('wanderer-012/native-exploration-012.patch') and recipe==source('wanderer-012/reconstruct.py'),'frozen patch/recipe')
require(sha(patch)==E['source']['patch_sha256'],'patch digest')
for kind,files in payloads.items():
 for name,data in files.items():
  if name.startswith('source/'):
   rel=name[7:]
   if rel=='browser/build-receipt.json':require(data==files['browser/build-receipt.json'],'copied build receipt')
   else:require(data==source('wanderer-012/'+rel),'packaged source '+kind+'/'+rel)
 for doc in ['BUILD-AND-FLASH.md','PHYSICAL-EVALUATION.md','CAUSAL-ANALYSIS.md','FOREST-VISIBILITY.md','CONTROLS-COMPARISON.md','CONTROL-REFINEMENT.md','LUMENOPOLIS.md','RECOVERY.md']:
  require(files[doc]==source('wanderer-012/'+doc),'guide '+doc)
 require(files['browser/index.html']==source('wanderer-012/browser/index.html'),'browser page')
 require(files['browser/000PLAY.bat']==source('wanderer-012/browser/000PLAY.bat'),'browser launcher')
 require('evidence/generated/media/index.html' in files,'gallery path')
require(main['README-START-HERE.md']==source('wanderer-012/README.md') and native['ENGINE-GUIDE.md']==source('wanderer-012/README.md'),'source guides')
for name,path in [('008-known-good-preservation.zip','wanderer-008/com13-preserved/COM13-WANDERER-008-preservation.zip'),('010-camera-reference.bin','wanderer-010/firmware.bin'),('010-complete-source.patch','wanderer-010/forest-010.patch')]:
 require(main['references/'+name]==source(path),'retained reference '+name)
require(main['000PLAY.bat'].decode().replace('\r\n','\n')=='@echo off\ncd /d "%~dp0"\nstart "" "%~dp0browser\\index.html"\n','evaluation launcher')
require(native['000PLAY.bat'].decode().replace('\r\n','\n')=='@echo off\ncd /d "%~dp0"\nstart "" "%~dp0visions.exe" window --travel 1\n','native launcher')
# Create clean donor, then two independent new dirty donor worktrees.
donor=TMP/'donor';run(['git','init',donor]);run(['git','remote','add','origin','https://github.com/techrote/CYD-VISI0NS.git'],donor)
run(['git','fetch','--filter=blob:none','--depth','1','origin',DONOR],donor,log='donor-fetch.log')
run(['git','config','core.autocrlf','false'],donor)
extra=['experiments/voxel-worlds-003/serial-ota-prototype/'+n for n in ['README.md','partitions-dual-ota.csv','protocol.py','uploader.py','test_protocol.py','test_uploader.py','test_partition_layout.py','package_candidate.py']]+['experiments/voxel-worlds-003/research/serial-ota-loader.md']
patterns=['/*','!/*/','/src/','/include/','/tests/','/tools/','/cmake/']+['/'+n for n in extra]
run(['git','sparse-checkout','set','--no-cone','--stdin'],donor,input='\n'.join(patterns)+'\n');run(['git','checkout','--detach',DONOR],donor)
require(run(['git','rev-parse','HEAD'],donor).strip()==DONOR,'donor HEAD');donor_tree=run(['git','rev-parse','HEAD^{tree}'],donor).strip()
frozen=TMP/'frozen';frozen.mkdir();(frozen/'reconstruct.py').write_bytes(recipe);(frozen/'native-exploration-012.patch').write_bytes(patch)
reconstructed=TMP/'recipe-engine';run(['python3',frozen/'reconstruct.py','--donor-repo',donor,'--output',reconstructed],log='frozen-reconstruction.log')
direct=TMP/'direct-engine';run(['git','clone','--shared','--no-checkout',donor,direct]);run(['git','config','core.autocrlf','false'],direct)
run(['git','sparse-checkout','set','--no-cone','--stdin'],direct,input='\n'.join(patterns)+'\n');run(['git','checkout','--detach',DONOR],direct)
run(['git','apply','--check',frozen/'native-exploration-012.patch'],direct);run(['git','apply',frozen/'native-exploration-012.patch'],direct)
def names(root):
 return [n for n in subprocess.check_output(['git','-C',str(root),'ls-files','-z','--cached','--others','--exclude-standard']).decode().split('\0') if n and (root/n).is_file()]
def all_inputs(root):return {n:sha((root/n).read_bytes()) for n in names(root) if n!='WANDERER-012-SOURCE.json'}
inputs_all=all_inputs(direct);require(inputs_all==all_inputs(reconstructed),'direct apply/frozen recipe materialized population')
write('materialized-source-inputs.json',inputs_all)
exact={'platformio.ini','partitions.csv',*extra};selected=sorted(n for n in names(direct) if n.startswith(('src/','include/','tools/')) or n in exact)
d=hashlib.sha256();firmware_inputs={}
for n in selected:
 data=(direct/n).read_bytes();name=n.encode();d.update(len(name).to_bytes(4,'little'));d.update(name);d.update(len(data).to_bytes(8,'little'));d.update(data)
 firmware_inputs[n]={'bytes':len(data),'sha256':sha(data)}
fingerprint=d.hexdigest();r=json.loads((reconstructed/'WANDERER-012-SOURCE.json').read_text())
require(fingerprint==E['source']['firmware_source_tree_sha256']==r['firmware_source_tree_sha256'],'independent input fingerprint')
for rr in [receipt['reconstruction'],json.loads(native['WANDERER-012-SOURCE.json'])]:
 require(rr['donor_commit']==DONOR and rr['patch_sha256']==sha(patch) and rr['firmware_source_tree_sha256']==fingerprint,'reconstruction binding')
write('firmware-input-population.json',firmware_inputs)
browser_inputs={}
for part in ['include','src']:
 for f in sorted((direct/part).rglob('*')):
  if f.is_file():browser_inputs[f.relative_to(direct).as_posix()]=sha(f.read_bytes())
browser_inputs['browser/core.cpp']=sha(main['source/browser/core.cpp'])
browser_hash=sha(json.dumps(browser_inputs,sort_keys=True,separators=(',',':')).encode());build=json.loads(main['browser/build-receipt.json'])
require(browser_hash==build['source_inputs_sha256'],'fresh browser inputs');require(main['browser/build-receipt.json']==native['browser/build-receipt.json'],'shared browser receipt')
js=main['browser/wanderer.js'];require(js==native['browser/wanderer.js'] and sha(js)==build['javascript_sha256']==E['binaries']['javascript']['sha256'],'compiled JS')
matches=re.findall(rb'data:application/(?:octet-stream|wasm);base64,([A-Za-z0-9+/=]+)',js);require(len(matches)==1,'one embedded WASM')
wasm=base64.b64decode(matches[0],validate=True);require(wasm[:8]==b'\0asm\1\0\0\0' and len(wasm)==254436 and sha(wasm)==E['binaries']['embedded_wasm']['sha256'],'actual WASM')
write('browser-input-population.json',browser_inputs)
# Reuse authenticated independent standard-format readers, not a package builder.
res=json.loads(run(['gh','api','repos/techrote/CYD-WANDERER/contents/experiments/voxel-frontiers-003/tools/verify_packages.py?ref='+VOXEL]))
parser=base64.b64decode(res['content']);require(sha(parser)=='3ccb8376acd95b26efc1d1c19f359bd663dd700df6d6942318922968c6007fbc','independent parser identity')
parser_path=TMP/'verified_format_readers.py';parser_path.write_bytes(parser)
spec=importlib.util.spec_from_file_location('verified_formats',parser_path);formats=importlib.util.module_from_spec(spec);spec.loader.exec_module(formats)
app=main['firmware/firmware.bin'];elf=main['firmware/firmware.elf']
require(len(app)==727728 and sha(app)==E['binaries']['application']['sha256'],'application')
require(len(elf)==17577316 and sha(elf)==E['binaries']['elf']['sha256'],'ELF')
require(app[32:36]==bytes.fromhex('3254cdab') and app[0xb0:0xd0]==hashlib.sha256(elf).digest(),'ELF/app digest')
require(DONOR.encode() in app and fingerprint.encode() in app,'embedded source identities')
image=formats.inspect_image(app,'WANDERER012 application');boot=formats.inspect_image(main['firmware/bootloader.bin'],'WANDERER012 bootloader')
fixed={'bootloader.bin':'3d234a7471f67b013686dabd4dee7c1fa915c9928463616a94bc9297acf1abf8','partitions.bin':'d90b0f480968f1cde746d7d8746261b38ec098b63c7f45b1aa23698cca4a2236','boot_app0.bin':'f94c5d786a7a8fab06ac5d10e33bf37711a6697636dc037559ea19cc410a17f0'}
for n,h in fixed.items():require(sha(main['firmware/'+n])==h,'historical component '+n)
parts=formats.inspect_partitions(main['firmware/partitions.bin']);require(any(p['type']==0 and p['offset']==65536 and p['bytes']==3145728 for p in parts),'historical app slot')
require(len(app)<=3145728,'app fits slot');require(elf[:7]==b'\x7fELF\x01\x01\x01' and struct.unpack_from('<HH',elf,16)==(2,94),'Xtensa ELF32')
shoff=struct.unpack_from('<I',elf,32)[0];ents,count,si=struct.unpack_from('<HHH',elf,46);require(ents==40 and shoff+40*count<=len(elf),'ELF section table')
headers=[struct.unpack_from('<10I',elf,shoff+i*40) for i in range(count)];h=headers[si];strings=elf[h[4]:h[4]+h[5]]
sn=[strings[h[0]:strings.index(b'\0',h[0])].decode() for h in headers];sections={n:h[5] for n,h in zip(sn,headers)}
dram=sections.get('.dram0.data',0)+sections.get('.dram0.bss',0);require(dram==40836,'static DRAM')
tables=[]
for h in headers:
 if h[1]!=2:continue
 require(h[9]==16 and h[5]%16==0,'symbol table');sh=headers[h[6]];ss=elf[sh[4]:sh[4]+sh[5]]
 for pos in range(h[4],h[4]+h[5],16):
  n,value,size,info,other,section=struct.unpack_from('<IIIBBH',elf,pos);name=ss[n:ss.index(b'\0',n)].decode()
  if 'kTerrainProjectionTable' in name:tables.append({'name':name,'bytes':size,'section':sn[section]})
require(len(tables)==1 and tables[0]['bytes']==4224 and tables[0]['section']=='.flash.rodata','flash-only projection table')
linked_path='evidence/target-build/linked-resources.json';linked=json.loads(main[linked_path])
require(linked['files']['firmware.bin']['sha256']==sha(app) and linked['files']['firmware.elf']['sha256']==sha(elf) and linked['static_dram_bytes']==dram,'linked resources')
require(one(outers['firmware'],'firmware.elf')==elf and one(outers['firmware'],'linked-resources.json')==main[linked_path],'outer/inner ELF/resources')
exe=native['visions.exe'];require(len(exe)==1888768 and sha(exe)==E['binaries']['executable']['sha256']==nr['executable_sha256'],'native EXE')
pe=struct.unpack_from('<I',exe,0x3c)[0];require(exe[:2]==b'MZ' and exe[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',exe,pe+4)[0]==0x8664 and struct.unpack_from('<H',exe,pe+24)[0]==0x20b,'AMD64 PE32+')
require(one(outers['windows'],'visions.exe')==exe,'outer/inner EXE');proof=json.loads(native['evidence/windows-travel/travel-window-proof.json'])
require(proof['status']=='PASS' and proof['executable_sha256']==sha(exe),'existing actual Win32 proof binds EXE')
result={'status':'PASS','scope':'Independent actual archives, fresh direct-donor apply versus frozen reconstruction, input/output inventory and linked bindings; no builds or product test matrix rerun',
 'source':{'commit':COMMIT,'tree':TREE,'donor':DONOR,'donor_tree':donor_tree,'patch_sha256':sha(patch),'firmware_source_tree_sha256':fingerprint,
 'materialized_input_files':len(inputs_all),'firmware_input_files':len(firmware_inputs),'browser_input_files':len(browser_inputs),'browser_input_sha256':browser_hash,'direct_vs_frozen_recipe':'BYTE-IDENTICAL materialized input population'},
 'packages':packages,'application':image,'bootloader':boot,'partitions':parts,'flash_offsets':{'bootloader.bin':'0x1000','partitions.bin':'0x8000','boot_app0.bin':'0xe000','firmware.bin':'0x10000'},
 'elf':{'bytes':len(elf),'sha256':sha(elf),'embedded_digest':'PASS','static_dram_bytes':dram,'projection_table':tables},
 'native':{'bytes':len(exe),'sha256':sha(exe),'architecture':'AMD64 PE32+','actual_windows_proof':'PASS existing exact proof; not rerun'},
 'wasm':{'bytes':len(wasm),'sha256':sha(wasm),'javascript_sha256':sha(js),'fresh_inputs':'PASS'},
 'launchers':'Both root000PLAY targets and both browser000PLAY copies verified; actual gallery paths exist',
 'physical':'NOT-RUN','product_source_modified':False,'compiled':False,'review_workflow_commit':os.environ.get('GITHUB_SHA'),'utc':time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime())}
write('RESULT.json',result)
files=[{'path':str(p.relative_to(HERE)),'bytes':p.stat().st_size,'sha256':sha(p.read_bytes())} for p in sorted(HERE.rglob('*')) if p.is_file() and p.name!='MANIFEST.json' and '__pycache__' not in p.parts]
(HERE/'MANIFEST.json').write_text(json.dumps({'files':files,'source_commit':COMMIT,'source_tree':TREE},indent=2)+'\n')
print(json.dumps({'status':'PASS','source':result['source'],'package_counts':{k:v['independent'] for k,v in packages.items()},'compiled':False,'physical':'NOT-RUN'}))
