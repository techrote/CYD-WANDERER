import tarfile,json,csv,statistics,os,subprocess, pathlib, io, hashlib
p='B/campaigns/quality-final-plain-longwood-large/'
t=tarfile.open('raw.tar.xz')
variants=('original','scalar','mesh')
fields=('case','name','scene','geometry','range','state','scene_hash','save_hash','rgb_hash','samples','mesh_active','actual_hit_hash','oracle_hit_hash','hit_mismatches','holes','false_hits','material_mismatches','depth_mismatches','interior_occlusion_mismatches','max_depth_error')
res={}
cpu=min(os.sched_getaffinity(0))
for v in variants:
 old=list(csv.DictReader(io.TextIOWrapper(t.extractfile(p+v+'/frames.csv'))))
 fname=pathlib.Path(v+'.bin'); data=t.extractfile(p+v+'.bin').read();fname.write_bytes(data);fname.chmod(0o700)
 out=pathlib.Path(v+'-rerun');out.mkdir(exist_ok=True)
 pr=subprocess.run(['taskset','-c',str(cpu),'./'+v+'.bin','--out',str(out),'--witness'], capture_output=True,timeout=120)
 if pr.returncode: raise SystemExit((v,pr.stderr.decode()))
 rows=list(csv.DictReader(open(out/'frames.csv')))
 assert len(old)==len(rows) and rows
 mismatches=[(a['case'],f) for a,b in zip(old,rows) for f in fields if a[f]!=b[f]]
 res[v]={'cases':len(rows),'raster_samples_per_case': sorted({int(x['samples']) for x in rows}),'archived_deterministic_fields_matched':not mismatches,'mismatches':mismatches[:10],'projection_median_us':statistics.median(float(x['projection_us']) for x in rows),'bin_sha256':hashlib.sha256(data).hexdigest(),'mesh_active_cases':sum(int(x['mesh_active']) for x in rows),'holes':sum(int(x['holes']) for x in rows),'interior_occlusion_mismatches':sum(int(x['interior_occlusion_mismatches']) for x in rows)}
 print(v,res[v],flush=True)
# All files retain raw evidence from their archive; this run only independently checks tables and executes the supplied host witnesses.
print(json.dumps(res,indent=2),file=open('independent.json','w'))
