#!/usr/bin/env python3
"""Rebuild matched sources and run a reproducible, CPU-pinned host lab.

No target FPS is inferred. Requires g++ and taskset on Linux. `--full` runs the
complete shared workload; by default the 16-frame smoke contract is used.
"""
import argparse, csv, hashlib, json, os, pathlib, platform, shutil, subprocess, time
P=pathlib.Path(__file__).resolve(); ROOT=P.parents[3]; FRONT=ROOT/'experiments/voxel-frontiers-003'
p=argparse.ArgumentParser();p.add_argument('--out',required=True,type=pathlib.Path);p.add_argument('--cpu',type=int,default=4);p.add_argument('--full',action='store_true');p.add_argument('--timing',action='store_true');p.add_argument('--scene',choices=['crystal','nightwood','nightwood-shapes','atlas'],default='crystal');p.add_argument('--sanitize',action='store_true');p.add_argument('--threaded',action='store_true');a=p.parse_args();a.out=a.out.resolve();a.out.mkdir(parents=True,exist_ok=True)
flags=['-std=c++17','-O2','-pthread','-fno-fast-math','-ffp-contract=off','-fno-access-control','-DCAVERN_LAB_NATIVE=1','-I'+str(FRONT),'-I'+str(FRONT/'vendor/visions/include')]
if a.scene=='crystal':flags+=['-DCAVERN_NIGHT_FOREST=1','-DCAVERN_NIGHTWOOD_LONG=1','-DCAVERN_SHAPE_LAB=1','-DCAVERN_CRYSTAL_RUN=1']
if a.scene in ['nightwood','nightwood-shapes']:flags+=['-DCAVERN_NIGHT_FOREST=1','-DCAVERN_NIGHTWOOD_LONG=1']
if a.scene=='nightwood-shapes':flags+=['-DCAVERN_SHAPE_LAB=1']
if a.sanitize:flags+=['-O1','-g','-fsanitize=address,undefined','-fno-omit-frame-pointer']
source=[str(P.parent/'mesh_bench.cpp'),str(FRONT/'cavern/cavern.cpp')]
compile_commands=[];runs=[]
def command(cmd,path):
 started=time.time();r=subprocess.run(cmd,cwd=ROOT,text=True,stdout=subprocess.PIPE,stderr=subprocess.PIPE);path.parent.mkdir(parents=True,exist_ok=True);path.write_text(r.stdout+r.stderr);runs.append({'command':list(map(str,cmd)),'returncode':r.returncode,'seconds':time.time()-started,'log':str(path.relative_to(a.out))});r.check_returncode();return r.stdout
for name,extra in [('original',[]),('scalar',['-DCAVERN_SCALAR_DDA=1']),('mesh',['-DCAVERN_SURFACE_MESH=1']+(['-DCAVERN_MESH_SHADE_WORKER=1']if a.threaded else[])+(['-DCAVERN_MESH_CAPACITY=16384']if a.scene in ['nightwood','nightwood-shapes']else[]))]:
 cmd=['g++',*flags,*extra,*source,'-o',str(a.out/(name+'.bin'))];compile_commands.append(cmd);command(cmd,a.out/(name+'-compile.log'))
workload=([]if a.full else ['--smoke'])+(['--threaded']if a.threaded else[])
if a.timing:
 # Complete ABBA + BAAB order, single pinned physical host CPU. Two warm-ups
 # per pose are omitted explicitly, with every subsequent sample retained.
 for index,name in enumerate(['scalar','mesh','mesh','scalar','mesh','scalar','scalar','mesh']):
  command(['taskset','-c',str(a.cpu),str(a.out/(name+'.bin')),*workload,'--out',str(a.out/(f'timing-{index:02}-{name}')),'--warmup','2','--repeats','3'],a.out/(f'timing-{index:02}-{name}.log'))
else:
 for name in ['original','scalar','mesh']:
  cmd=['taskset','-c',str(a.cpu),str(a.out/(name+'.bin')),*workload,'--out',str(a.out/name),'--witness']
  if not a.full:cmd+=['--dump']
  command(cmd,a.out/(name+'-run.log'))
manifest={'created_utc':time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime()),'host_only':True,'physical_run':False,'cpu_affinity':a.cpu,'worker_cpu_affinity':5 if a.threaded else None,'host_compute_threads':2 if a.threaded else 1,'host':platform.platform(),'compiler':subprocess.check_output(['g++','--version'],text=True).splitlines()[0],'git_commit':subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT,text=True).strip(),'dirty':bool(subprocess.check_output(['git','status','--porcelain'],cwd=ROOT,text=True)),'source_sha256':{str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest()for f in [FRONT/'cavern/cavern.cpp',FRONT/'cavern/cavern.hpp',FRONT/'cavern/mesh_backend.inc',FRONT/'cavern/mesh_raster.hpp',P.parent/'mesh_bench.cpp',P.parent/'joined_executor.hpp',P.parent.parent/'shared/workloads.hpp']},'compile_commands':compile_commands,'runs':runs,'witness_timing_limit':'Witness runs include out-of-band oracle work; use only the separate --timing runs for performance claims.'}
(a.out/'run-receipt.json').write_text(json.dumps(manifest,indent=2)+'\n')
print(json.dumps({'out':str(a.out),'runs':len(runs),'host_only':True}))
