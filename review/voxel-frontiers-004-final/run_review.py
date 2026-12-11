#!/usr/bin/env python3
"""Fresh hosted review receipts; does not claim unavailable local original bytes."""
from pathlib import Path
import csv, hashlib, importlib.util, json, os, platform, re, shutil, statistics
import struct, subprocess, tempfile, time, zipfile, zlib
HERE=Path(__file__).resolve().parent
REPO=HERE.parents[1]
CURRENT='f64a370c22f233f34c713420aed079364655c328'
CURRENT_TREE='0a9c40e99724e67e8ed2a64168e6d7c1f8c003ad'
OLD='e4c1ebc0b7634cd96e2f226e806f2dc767860263'
OLD_TREE='c1f546898f2745ec9e615a10b43dba925af2cd94'
PREFIX='experiments/voxel-frontiers-003/'
OUT=HERE/'generated'
TMP=Path(tempfile.mkdtemp(prefix='voxel004-review-',dir=os.environ.get('RUNNER_TEMP')))
def sha(data): return hashlib.sha256(data).hexdigest()
def write(path,value):
    path.parent.mkdir(parents=True,exist_ok=True);path.write_text(json.dumps(value,indent=2)+'\n')
def command(args,cwd=None,output=None):
    result=subprocess.run([str(x) for x in args],cwd=cwd,capture_output=True,text=True)
    if output:
        output.parent.mkdir(parents=True,exist_ok=True);output.write_text(result.stdout)
        output.with_suffix(output.suffix+'.stderr').write_text(result.stderr)
    if result.returncode: raise RuntimeError('Command failed: '+str(args)+'\n'+result.stderr[-3000:])
    return result.stdout
def git(*args): return subprocess.check_output(['git','-C',str(REPO),*args])
OUT.mkdir(parents=True,exist_ok=True)
source=TMP/'source'
command(['git','-C',REPO,'worktree','add','--detach',source,CURRENT])
assert command(['git','-C',source,'rev-parse','HEAD']).strip()==CURRENT
assert command(['git','-C',source,'rev-parse','HEAD^{tree}']).strip()==CURRENT_TREE
assert not command(['git','-C',source,'status','--porcelain']).strip()
src=source/PREFIX
verification=OUT/'verification';verification.mkdir(exist_ok=True)
# Re-download the exact already qualified hosted archives. Never execute a packaged program.
artifacts=[
 (16471651541,'packages',59867801,'82b14cddd7ec4309459664bdaaadfbcd7b0ed5b55b1ee044aa356a95d2275831'),
 (16472195661,'cavern',7400747,'bd82b76074e73b32fa62e8dc41cc24532b65ed67c26a25676ea21a877fa10048'),
 (16471842332,'native',9031680,'e6f368b23ac0fa50508a528144b520bff25b3de577d5b0b1442fe3f623850a0f'),
 (16472204223,'cross-runtime',8168,'216ac9a3ad26a32a3ac7f7b9eb499153671a20b6e3831042cf08c3eaec5f61fe')]
outer=[];inners={}
for ident,name,size,digest in artifacts:
    dest=TMP/(name+'.zip')
    with dest.open('wb') as f:
        subprocess.run(['gh','api','repos/techrote/CYD-WANDERER/actions/artifacts/'+str(ident)+'/zip'],stdout=f,check=True)
    assert dest.stat().st_size==size and sha(dest.read_bytes())==digest, name
    outer.append({'artifact_id':ident,'name':name,'bytes':size,'sha256':digest})
    with zipfile.ZipFile(dest) as z:
        if name in ('packages','cavern'):
            for item in z.infolist():
                if item.filename.endswith('.zip'):
                    filename=Path(item.filename).name
                    target=TMP/filename;target.write_bytes(z.read(item));inners[filename]=target
        elif name=='native':
            wanted=['ray-setup/trials.csv','ray-setup/summary.json','ray-setup/source-identity.json',
             'crown-compatibility/receipt.json','native/cavern-test_cavern.log',
             'native/cavern-test_crown_return.log','native/cavern-test_ladder_resume-captures/ladder-resume.json',
             'native/sideworld-test_frontier.log','native/sideworld-test_ending_presentation.log']
            for n in wanted:
                target=OUT/'hosted-final'/n;target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(z.read(n))
        else:
            for n in z.namelist():
                if n.endswith('.json'):
                    target=OUT/'hosted-final'/Path(n).name;target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(z.read(n))
browser=inners['CYD-VOXEL-FRONTIERS-004-BROWSER.zip']
firmware=inners['CYD-VOXEL-FRONTIERS-004-FIRMWARE.zip']
cave=inners['CYD-ROOFED-ATLAS-004-RESEARCH.zip']
expected_inner={
 browser.name:(43498334,'28db2423286ec161ed3ba24413d19e86aafaf9523a1da0f79298998a7bef9c59'),
 firmware.name:(17394504,'c5ee7df3dee6bb158a5902c121f59367bbf5486a5c39b21e0bf89f22b9ca091e'),
 cave.name:(7485259,'cc2d0b301a31b49639440981e2c3faaaaeb3bd61da77c17bfbb5118e4f185612')}
inventory=[]
for name,path in inners.items():
    if name not in expected_inner: continue
    size,digest=expected_inner[name];assert path.stat().st_size==size and sha(path.read_bytes())==digest,name
    with zipfile.ZipFile(path) as z:
        files=[{'path':i.filename,'bytes':i.file_size,'sha256':sha(z.read(i))} for i in z.infolist() if not i.is_dir()]
    inventory.append({'file':name,'bytes':size,'sha256':digest,'files':files})
write(verification/'archives-and-inventory.json',{'run_id':48679731637,'commit':CURRENT,'tree':CURRENT_TREE,'outer':outer,'inner':inventory})
command(['python3',src/'tools/verify_packages.py',browser,firmware,'--repo',source,'--extract-parent',TMP/'packages','--report',verification/'browser-and-firmware.json'],output=TMP/'portfolio-verification.log')
command(['python3',src/'tools/verify_cavern_research.py',cave,'--repo',source,'--output',TMP/'cave-verification'],output=TMP/'cave-verification.log')
shutil.copy2(TMP/'cave-verification/independent-verification.json',verification/'cavern-research.json')
# Genuine original recipes, separated namespaces only. No retained geometry switch.
spec=importlib.util.spec_from_file_location('materializer',src/'cavern/run_ray_setup_comparison.py')
helper=importlib.util.module_from_spec(spec);spec.loader.exec_module(helper)
clear=OUT/'clearance';clear.mkdir(exist_ok=True)
original={name:git('show',OLD+':'+PREFIX+name) for name in helper.REFERENCE}
helper.materialize(clear,original)
shutil.copy2(HERE/'admission.cpp',clear/'admission.cpp')
identity={'reference_commit':OLD,'reference_tree':OLD_TREE,'candidate_commit':CURRENT,'candidate_tree':CURRENT_TREE,
 'reference_inputs':{k:sha(v) for k,v in original.items()},
 'candidate_inputs':{k:sha((src/k).read_bytes()) for k in helper.REFERENCE},
 'geometry':'Both actual original recipes; no geometry transplant or CAVERN_RETAINED_GEOMETRY define',
 'physical_operations':[]}
write(clear/'identity.json',identity)
cmd=['g++','-std=c++17','-O2','-Wall','-Wextra','-fno-fast-math','-ffp-contract=off',clear/'admission.cpp',clear/'reference/cavern.cpp',clear/'candidate/cavern.cpp','-o',TMP/'admission']
command(cmd,output=TMP/'admission-compile.log')
result=json.loads(command([TMP/'admission',clear/'cell-changes.csv'],output=clear/'result.json'))
assert result==json.loads((HERE/'original-observations.json').read_text())['geometry_admission'],result
old=original['cavern/cavern.cpp'].decode();new=(src/'cavern/cavern.cpp').read_text()
contracts={}
for label,start,end in [('body_clearance','bool Cavern::traversable','void Cavern::cruiseSpeed'),('ladder_radius','int Cavern::nearLadder','bool Cavern::traversable'),('save_validation','bool Cavern::exportProgress',None)]:
    a=old[old.index(start):old.index(end) if end else len(old)];b=new[new.index(start):new.index(end) if end else len(new)]
    assert a==b,label;contracts[label]={'byte_identical':True,'sha256':sha(a.encode())}
for label,needle in [('ladder_coordinates','constexpr float Ladders'),('checkpoint_coordinates','constexpr float Checkpoints'),('body_constants','Eye=1.35f')]:
    a=next(x for x in old.splitlines() if needle in x);b=next(x for x in new.splitlines() if needle in x)
    assert a==b;contracts[label]={'byte_identical':True,'source':a}
write(clear/'preserved-contracts.json',contracts)
# Actual product Session keyboard dispatch; no pose setter or special rendering mode.
balcony=OUT/'balcony';balcony.mkdir(exist_ok=True)
command(['g++','-std=c++17','-O2','-fno-fast-math','-ffp-contract=off','-I',src,HERE/'capture.cpp',src/'cavern/cavern.cpp','-o',TMP/'capture'],output=TMP/'capture-compile.log')
command([TMP/'capture',balcony],output=balcony/'views.jsonl')
views=[json.loads(x) for x in (balcony/'views.jsonl').read_text().splitlines()]
# Encode the unmodified RGB bytes as PNG using only stdlib, avoiding media dependencies.
def png_chunk(kind,data): return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data)&0xffffffff)
image_receipts=[]
for ppm in sorted(balcony.glob('*.ppm')):
    data=ppm.read_bytes();header=b'P6\n320 240\n255\n';assert data.startswith(header)
    rgb=data[len(header):];assert len(rgb)==320*240*3
    raw=b''.join(b'\0'+rgb[y*960:(y+1)*960] for y in range(240))
    encoded=b'\x89PNG\r\n\x1a\n'+png_chunk(b'IHDR',struct.pack('>IIBBBBB',320,240,8,2,0,0,0))+png_chunk(b'IDAT',zlib.compress(raw,9))+png_chunk(b'IEND',b'')
    png=ppm.with_suffix('.png');png.write_bytes(encoded)
    image_receipts.append({'name':png.name,'bytes':len(encoded),'sha256':sha(encoded),'rgb_sha256':sha(rgb),'ppm_sha256':sha(data)})
    ppm.unlink()
inputs=['cavern/cavern.cpp','cavern/cavern.hpp','cavern/session.hpp','cavern/fixtures.hpp','common/input.hpp','common/contracts.hpp','common/overlay.hpp','common/progress.hpp']
write(balcony/'receipt.json',{'commit':CURRENT,'tree':CURRENT_TREE,'dirty':False,
 'inputs':{n:sha((src/n).read_bytes()) for n in inputs},'driver_sha256':sha((HERE/'capture.cpp').read_bytes()),
 'compiler':command(['g++','--version']).splitlines()[0],'host':platform.platform(),
 'views':views,'images':image_receipts,'input_trace_sha256':sha((balcony/'ordinary-input.csv').read_bytes()),
 'method':'Actual ordinary Session keyboard input. Native320x240 RGB output losslessly PNG encoded; no camera setter, changed product or retouching.',
 'physical_operations':[],'provenance':'Fresh hosted rerun after local executor loss, not a recovery claim for unavailable original CSV/PNG bytes.'})
# Preserve measured distributions; do not turn host projection time into device FPS.
populations={}
for name,path in [('direct-final003-incremental',src/'evidence/continuation-004/incremental-vs003/trials.csv'),('current-Crown-geometry-counterfactual',src/'evidence/continuation-004/new-geometry/trials.csv'),('hosted-final-retained-geometry-pre-setup-reference',OUT/'hosted-final/ray-setup/trials.csv')]:
    rows=list(csv.DictReader(path.open()));ratios=sorted(float(x['ratio']) for x in rows)
    populations[name]={'raw_sha256':sha(path.read_bytes()),'samples':len(rows),'median_ratio':statistics.median(ratios),
     'p99_lower_index_ratio':ratios[int(.99*(len(ratios)-1))],'maximum_ratio':max(ratios),
     'adverse_pairs':sum(x>1 for x in ratios),'worst_12_observations':sorted(rows,key=lambda x:float(x['ratio']),reverse=True)[:12]}
write(OUT/'performance-tails.json',{'definition':'Adjacent ABBA/BAAB pairs; p99 floor(0.99*(N-1)); host only','populations':populations})
# Capture exact workflow conclusions independently, without copying full noisy logs.
jobs=json.loads(command(['gh','api','repos/techrote/CYD-WANDERER/actions/runs/48679731637/jobs?per_page=100']))
assert len(jobs['jobs'])==15 and all(j['conclusion']=='success' for j in jobs['jobs'])
write(verification/'workflow-jobs.json',jobs)
write(OUT/'receipt.json',{'result':'PASS','product_commit':CURRENT,'product_tree':CURRENT_TREE,'review_workflow_commit':os.environ.get('GITHUB_SHA'),
 'utc':time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime()),'geometry_admission':result,'physical_acceptance':'NOT RUN',
 'provenance':'Fresh hosted reproduction of the independently observed experiment, after local executor disconnected before durable raw-evidence publication.'})
files=[{'path':str(p.relative_to(HERE)),'bytes':p.stat().st_size,'sha256':sha(p.read_bytes())} for p in sorted(HERE.rglob('*')) if p.is_file() and p.name!='MANIFEST.json']
write(HERE/'MANIFEST.json',{'selected_product_commit':CURRENT,'selected_product_tree':CURRENT_TREE,'files':files})
print(json.dumps({'result':'PASS','files':len(files),'admission':result,'views':len(views),'product':CURRENT}))
