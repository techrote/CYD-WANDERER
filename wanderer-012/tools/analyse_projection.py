#!/usr/bin/env python3
"""Summarize adjacent matched projection trials, retaining raw tails."""
import argparse,csv,gzip,json,pathlib,statistics
from collections import defaultdict
p=argparse.ArgumentParser();p.add_argument('directory',type=pathlib.Path);a=p.parse_args();root=a.directory
path=root/'projection-trials.csv';stream=path.open() if path.exists() else gzip.open(str(path)+'.gz','rt')
paired=defaultdict(list);raw=defaultdict(list)
for row in csv.DictReader(stream):
 key=tuple(int(row[n]) for n in ('pose','clip','variant'));paired[key].append(int(row['total_ns']));raw[key[1:]].append(int(row['total_ns']))
stream.close();poses=sorted({k[0] for k in paired});results=[]
for clip in (0,1):
 for variant in (0,1,2):
  ratios=sorted(statistics.median(paired[pose,clip,variant])/statistics.median(paired[pose,clip,0]) for pose in poses);samples=sorted(raw[clip,variant])
  results.append({'trees':'FIX' if clip else 'REF','variant':variant,'samples':len(samples),'projection_p50_us':statistics.median(samples)/1000,'projection_p95_us':samples[int(len(samples)*.95)]/1000,'projection_p99_us':samples[int(len(samples)*.99)]/1000,'projection_max_us':samples[-1]/1000,'median_paired_ratio':statistics.median(ratios),'p95_paired_ratio':ratios[int(len(ratios)*.95)]})
receipt={'scope':'host projection only; not physical ESP32 FPS or input/display latency','selected_variant':1,'variants':['011 reciprocal','exact height table','table plus exact recurrence'],'poses':len(poses),'rows':results,'physical':'NOT-RUN'}
(root/'projection-summary.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(receipt))
