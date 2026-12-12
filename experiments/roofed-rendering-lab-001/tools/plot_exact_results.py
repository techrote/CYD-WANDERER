#!/usr/bin/env python3
"""Plot retained host pose ratios, with no clipping or device extrapolation."""
import argparse
import csv
import hashlib
import json
import statistics
from pathlib import Path
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

p = argparse.ArgumentParser()
p.add_argument('--paired', type=Path, required=True)
p.add_argument('--work', type=Path, required=True)
p.add_argument('--out', type=Path, required=True)
a = p.parse_args()
paired = list(csv.DictReader(a.paired.open()))
work = {r['case']: r for r in csv.DictReader(a.work.open())}
assert len(paired) == len(work) == 812
assert {r['case'] for r in paired} == set(work)
for r in paired:
    assert r['name'] == work[r['case']]['name']
    assert int(r['control_samples']) == int(r['candidate_samples']) == 12
ratios = [float(r['ratio']) for r in paired]
enabled = [int(work[r['case']]['empty_skipped']) > 0 for r in paired]
fraction = [int(work[r['case']]['empty_skipped']) / int(work[r['case']]['logical_steps']) for r in paired]
assert sum(x > 1 for x in ratios) == 300
assert all(int(r['fp_additions_removed']) == 0 for r in work.values())
median = statistics.median(ratios)
ordered = sorted(range(len(ratios)), key=lambda i: ratios[i])
colours = ['#0b8a8f' if e else '#7a8599' for e in enabled]
plt.rcParams.update({'font.family':'DejaVu Sans', 'font.size':10, 'axes.spines.top':False,
                     'axes.spines.right':False, 'axes.labelcolor':'#243146', 'text.color':'#18263a'})
fig, axes = plt.subplots(1, 2, figsize=(13.2, 5.7), gridspec_kw={'wspace':.25})
fig.patch.set_facecolor('#f6f8fb')
for ax in axes:
    ax.set_facecolor('white')
    ax.axhline(1, color='#bc4055', linestyle='--', linewidth=1, label='Equal host projection time')
    ax.set_ylim(min(ratios)-.045, max(ratios)+.08)
    ax.grid(axis='y', color='#e5e9f0')
    ax.set_axisbelow(True)
    ax.set_ylabel('Candidate / scalar projection time')
axes[0].scatter(range(1, 813), [ratios[i] for i in ordered], c=[colours[i] for i in ordered], s=10, alpha=.75, linewidths=0)
axes[0].axhline(median, color='#243146', linewidth=.8, linestyle=':')
axes[0].set_xlabel('All 812 poses, ranked by observed ratio')
axes[0].set_title('Modest median benefit; 300 slower poses', loc='left', fontweight='bold', pad=12)
axes[0].text(.04, .94, f'Median {median:.4f}\nWorst retained ratio {max(ratios):.4f}', transform=axes[0].transAxes, va='top', fontsize=11)
for selected, label, colour in [(True,'Certified prefix used (464 poses)','#0b8a8f'),(False,'No prefix used (348 poses)','#7a8599')]:
    idx=[i for i,e in enumerate(enabled) if e == selected]
    axes[1].scatter([fraction[i]*100 for i in idx], [ratios[i] for i in idx], color=colour, s=13, alpha=.58, linewidths=0, label=label)
axes[1].set_xlabel('Logical events bypassing scalar decisions (%)')
axes[1].set_title('Less traversal bookkeeping ≠ proportional speed', loc='left', fontweight='bold', pad=12)
axes[1].legend(loc='upper right', fontsize=8, frameon=False)
fig.suptitle('Crystal Run · exact empty-prefix experiment · HOST ONLY', x=.06, ha='left', fontsize=18, fontweight='bold', y=.985)
fig.text(.06,.90,'Full native 320×240 · ABBA then BAAB · 12 measurements per backend/pose · all slow samples retained', fontsize=10)
fig.text(.06,.055,'50.48% of logical events bypass scalar decisions across this census; every original floating addition is retained.\n'
                     'Shared x86 host variability remains. These ratios are not ESP32 FPS predictions or per-pose confidence intervals.', fontsize=9, color='#42526b')
fig.subplots_adjust(left=.065,right=.98,bottom=.20,top=.81)
a.out.parent.mkdir(parents=True,exist_ok=True)
fig.savefig(a.out,dpi=170,facecolor=fig.get_facecolor())
def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()
manifest={'host_only':True,'physical_run':False,'poses':len(paired),'measurements_per_backend_pose':12,
          'median_ratio':median,'slower_poses':300,'plot_crops_outliers':False,
          'paired_sha256':sha(a.paired),'work_sha256':sha(a.work),'png_sha256':sha(a.out)}
a.out.with_suffix('.manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
print(json.dumps(manifest))
