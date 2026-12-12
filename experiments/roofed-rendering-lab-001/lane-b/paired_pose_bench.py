#!/usr/bin/env python3
"""Tight per-pose ABBA+BAAB host timing; all samples and failures are retained."""
import argparse,csv,hashlib,json,pathlib,platform,subprocess,time
p=argparse.ArgumentParser();p.add_argument('--a',required=True,type=pathlib.Path);p.add_argument('--b',required=True,type=pathlib.Path);p.add_argument('--out',required=True,type=pathlib.Path);p.add_argument('--cpu',type=int,default=4);p.add_argument('--threaded',action='store_true');p.add_argument('--population',choices=['crystal43','atlas284','nightwood260'],default='crystal43');p.add_argument('--label-a',default='scalar');p.add_argument('--label-b',default='mesh');a=p.parse_args();a.a=a.a.resolve();a.b=a.b.resolve();a.out=a.out.resolve();a.out.mkdir(parents=True,exist_ok=True)
# Every shape at 64/128, named scene views, H, both HUDs, steep pitch,
# diagonal ties, stacked upper/lower, and the original high-speed route.
CASES=[12,18,36,42,60,66,84,90,15,93,13,91,186,282,378,474,570,588,594,612,618,636,642,660,666,667,672,676,686,734,758,768,774,776,782,790,798,800,802,804,806,808,810]
if a.population=='atlas284':CASES=list(range(284))
if a.population=='nightwood260':CASES=list(range(260))
order=['a','b','b','a','b','a','a','b'];runs=[];rows=[];start=time.time()
for case in CASES:
 for repetition,variant in enumerate(order):
  binary=a.a if variant=='a' else a.b;out=a.out/f'case-{case:03}-{repetition}-{variant}'
  cmd=['taskset','-c',str(a.cpu),str(binary),'--case',str(case),'--out',str(out),'--warmup','2','--repeats','5']+(['--threaded']if a.threaded else []);before=time.time()
  try:
   r=subprocess.run(cmd,text=True,stdout=subprocess.PIPE,stderr=subprocess.PIPE,timeout=30)
   run={'case':case,'order':repetition,'variant':variant,'command':cmd,'returncode':r.returncode,'wall_seconds':time.time()-before,'stdout':r.stdout,'stderr':r.stderr}
  except subprocess.TimeoutExpired as e:run={'case':case,'order':repetition,'variant':variant,'command':cmd,'returncode':None,'wall_seconds':time.time()-before,'timeout':True}
  runs.append(run)
  if run['returncode']==0:
   with (out/'frames.csv').open()as f:
    for row in csv.DictReader(f):row.update(pair_case=case,pair_order=repetition,pair_variant=variant,pair_label=a.label_a if variant=='a'else a.label_b);rows.append(row)
if rows:
 with (a.out/'all-samples.csv').open('w',newline='')as f:w=csv.DictWriter(f,fieldnames=list(rows[0]));w.writeheader();w.writerows(rows)
manifest={'host_only':True,'physical_run':False,'cpu_affinity':a.cpu,'worker_cpu_affinity':5 if a.threaded else None,'host_compute_threads':2 if a.threaded else 1,'host':platform.platform(),'clock':'steady_clock monotonic wall microseconds (includes scheduling preemption)','case_ids':CASES,'population':a.population,'ordering':'per-pose ABBA+BAAB','warmup_per_invocation':2,'retained_samples_per_invocation':5,'expected_invocations':len(CASES)*8,'expected_samples':len(CASES)*8*5,'retained_samples':len(rows),'failed_invocations':sum(r['returncode']!=0 for r in runs),'elapsed_seconds':time.time()-start,'binaries':{a.label_a:{'path':str(a.a),'sha256':hashlib.sha256(a.a.read_bytes()).hexdigest()},a.label_b:{'path':str(a.b),'sha256':hashlib.sha256(a.b.read_bytes()).hexdigest()}},'runs':runs}
(a.out/'run-receipt.json').write_text(json.dumps(manifest,indent=2)+'\n');print(json.dumps({k:manifest[k]for k in ['expected_samples','retained_samples','failed_invocations','elapsed_seconds']}))
raise SystemExit(1 if manifest['failed_invocations'] else 0)
