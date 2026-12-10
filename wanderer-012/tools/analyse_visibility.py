#!/usr/bin/env python3
"""Validate matched work populations and report paired host-only phase costs."""
import argparse,csv,gzip,hashlib,io,json,pathlib,statistics
from collections import defaultdict
p=argparse.ArgumentParser();p.add_argument('directory',type=pathlib.Path);a=p.parse_args();root=a.directory
raw=root/'trials.csv';data=raw.read_bytes() if raw.exists() else gzip.decompress((root/'trials.csv.gz').read_bytes());rows=list(csv.DictReader(io.StringIO(data.decode())));assert len(rows)==512*21*3
groups=defaultdict(list);pairs=defaultdict(list)
for r in rows:groups[int(r['pose']),int(r['variant'])].append(r);pairs[int(r['pose']),int(r['repeat'])].append(r)
assert len(groups)==512*3 and len(pairs)==512*21
for rs in pairs.values():assert {int(r['variant']) for r in rs}=={0,1,2} and len({(r['trees'],r['visible']) for r in rs})==1
phases=['total_ns','clear_ns','selection_ns','terrain_ns','sprites_ns']
per={key:{phase:statistics.median(int(r[phase]) for r in rs) for phase in phases} for key,rs in groups.items()}
r={'physical':'NOT-RUN','scope':'same-process hosted projection; 512 matched poses, 21 adjacent rotating trials per variant; no display transfer','raw_trials':len(rows),'raw_sha256':hashlib.sha256(data).hexdigest(),'variants':{}}
for v,name in enumerate(['reference','correction','empty-column specialization']):
 r['variants'][name]={phase.replace('_ns','_us'):statistics.median(values[phase]/1000 for (pose,variant),values in per.items() if variant==v) for phase in phases}
r['median_paired_ratios']={label:statistics.median(per[n,x]['total_ns']/per[n,y]['total_ns'] for n in range(512)) for label,x,y in [('correction/reference',1,0),('optimized/reference',2,0),('optimized/correction',2,1)]}
geometry=json.loads((root/'geometry.json').read_text());assert geometry['status']=='PASS' and geometry['optimized_corrected_pixel_disagreements']==0 and geometry['oracle_disagreements']==0
(root/'timing-summary.json').write_text(json.dumps(r,indent=2)+'\n');print(json.dumps(r,indent=2))
