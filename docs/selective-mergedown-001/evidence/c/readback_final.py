#!/usr/bin/env python3
"""Offline readback of authenticated C artifacts; no firmware or repository edits."""
from pathlib import Path
import argparse, csv, hashlib, json, statistics, struct, subprocess, zipfile

PREFIX = 'experiments/voxel-frontiers-003/'
C = 'b1ee2a27015961520a1689d27020fd3c1ccd9785'
B = 'bf9dc27dabb87164baa7c28006404723b76c4449'
P = 'd3671e89684f48d87207556880b4f725dd112cca'
PBASE = '738985df0dd2dbcb73e22ba2d0d1985ff9c7f600'

def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest()
def percentile(values, q):
    v = sorted(values); return v[int((len(v)-1)*q)]

def main():
    p = argparse.ArgumentParser()
    p.add_argument('--repo', type=Path, required=True)
    p.add_argument('--artifacts', type=Path, required=True)
    p.add_argument('--output', type=Path, required=True)
    a = p.parse_args(); root = a.artifacts.resolve()
    def blob(commit, name): return subprocess.check_output(['git', 'show', commit+':'+name], cwd=a.repo)
    def blobsha(commit, name): return hashlib.sha256(blob(commit, name)).hexdigest()
    out = {'result': 'RUNNING', 'physical': 'PHYSICAL NOT RUN', 'core': {}, 'wasm': {}, 'research': {}}
    core = root/'core'; r = json.loads((core/'RESULT.json').read_text())
    assert r['result']=='PASS' and not r['qualification_dirty'] and r['qualification_commit']==C
    assert r['sources']['candidate']['commit']==B and not r['skip_campaigns']
    assert r['runner_sha256']==blobsha(C, 'tools/selective_independent/core.py')
    assert r['witness_sha256']==blobsha(C, 'tools/selective_independent/frames.cpp')
    for command in r['commands']:
        assert command['exit']==0
        assert sha(core/(command['label']+'.log'))==command['log_sha256']
    source_joins = 0
    for receipt in core.glob('receipts/**/build-receipt.json'):
        q = json.loads(receipt.read_text())
        for name, expected in q['inputs'].items():
            assert blobsha(q['commit'], PREFIX+name)==expected
            source_joins += 1
    out['core']={'command_logs': len(r['commands']), 'source_file_joins': source_joins,
                 'candidate': B, 'transcript': r['transcript'], 'result': 'PASS'}
    web = root/'offline-evaluator'
    for line in (web/'SHA256SUMS').read_text().splitlines():
        digest, name = line.split('  ', 1); assert sha(web/name)==digest
    wr = json.loads((web/'PACKAGE-RECEIPT.json').read_text())
    receipt = json.loads((web/'web/build-receipt.json').read_text())
    assert wr['result']=='PASS' and wr['rebuilt_outputs_equal_browser_tested_outputs']
    for name, expected in receipt['inputs'].items(): assert blobsha(B, PREFIX+name)==expected
    for name, expected in receipt['outputs'].items(): assert sha(web/'web'/name)==expected
    previous = json.loads((root/'wasm/web/build-receipt.json').read_text())
    assert receipt['inputs']==previous['inputs'] and receipt['outputs']==previous['outputs']
    out['wasm']={'result':'PASS','source_file_joins':len(receipt['inputs']),
                 'output_byte_joins':len(receipt['outputs']), 'modules':wr['modules'],
                 'browser_observations':wr['browser_observations']}
    for variant in ('columns','u-table'):
        folder = root/('prepared-'+variant+'-final')
        q = json.loads((folder/'RESULT.json').read_text())
        assert q['result']=='PASS' and q['research_commit']==P and not q['research_dirty']
        identity = q['source_identity']; assert identity['baseline_commit']==PBASE
        assert sha(folder/'only-change.patch')==identity['only_change_patch_sha256']
        for name, expected in identity['reference_inputs'].items(): assert blobsha(PBASE, PREFIX+name)==expected
        for name, key in [('compare.cpp','driver_sha256'),('run.py','runner_sha256')]:
            assert blobsha(P, PREFIX+'research/prepared-columns-001/'+name)==q[key]
        assert blob(P, PREFIX+'vendor/visions/include/visions/compute.h') == blob(PBASE, PREFIX+'vendor/visions/include/visions/compute.h')
        ratios=[]; pairs=[]; all_rows=[]
        for replica in range(3):
            rows=list(csv.DictReader((folder/f'replica-{replica}/trials.csv').open()));all_rows+=rows
            groups={}
            for row in rows: groups.setdefault((row['pose'],row['repeat'],row['hud_hidden']),[]).append(row)
            for key, group in groups.items():
                names=[x['variant'] for x in group]
                assert names in [['prepared-baseline','candidate','candidate','prepared-baseline'],['candidate','prepared-baseline','prepared-baseline','candidate']]
                assert len({x['frame_hash'] for x in group})==1 and len({x['ray_steps'] for x in group})==1
                values={v:[int(x['projection_ns']) for x in group if x['variant']==v] for v in ('prepared-baseline','candidate')}
                ratio=statistics.mean(values['candidate'])/statistics.mean(values['prepared-baseline'])
                ratios.append(ratio);pairs.append((replica,key,ratio))
        perf=q['performance'];assert len(ratios)==perf['paired_groups']
        assert statistics.median(ratios)==perf['median_candidate_over_prepared']
        assert sum(x>1 for x in ratios)==perf['slower_pairs']
        for name in ('prepared-baseline','candidate'):
            subset=[x for x in all_rows if x['variant']==name]
            for column, field in [('projection_ns','host_projection_us'),('rows_rgb565_ns','host_rgb565_rows_us')]:
                values=[int(x[column])/1000 for x in subset]
                actual={'p50':statistics.median(values),'p95':percentile(values,.95),'p99':percentile(values,.99)}
                assert actual==perf['variants'][name][field]
        for label in ('reference','candidate'):
            assert sha(folder/(label+'-xtensa.o'))==q['target_objects']['variants'][label]['object_sha256']
            su=(folder/(label+'-xtensa.su')).read_text().splitlines()
            assert all(line in su for line in q['target_objects']['variants'][label]['stack_frames'])
        raw_sizes=struct.unpack('<6I',(folder/'target-sizes.bin').read_bytes())
        assert list(raw_sizes)==list(q['target_objects']['sizeof_from_compiled_object'].values())
        for label, ids in q['measurement_coverage']['required_labels'].items():
            assert ids['correctness_pose_ids']==ids['timed_pose_ids'] and ids['timed_pose_ids']
        out['research'][variant]={'result':'PASS','source_files':len(identity['reference_inputs']),
            'paired_groups_recomputed':len(ratios),'slower_pairs':sum(x>1 for x in ratios),
            'median_ratio':statistics.median(ratios),'timed_pose_count':q['measurement_coverage']['timed_poses'],
            'all_required_named_poses_timed':True,'target_sizes_from_raw_section':raw_sizes}
    out['result']='PASS';a.output.parent.mkdir(parents=True,exist_ok=True)
    a.output.write_text(json.dumps(out,indent=2)+'\n');print(json.dumps(out,indent=2))

if __name__=='__main__': main()
