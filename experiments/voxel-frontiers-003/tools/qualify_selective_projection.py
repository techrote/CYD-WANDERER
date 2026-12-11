#!/usr/bin/env python3
"""Compare separately compiled frozen #6 and selective paths; no CYD timing claim."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import shlex
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]
BASE = 'd830740d24ecd5405d8491469dba0b25e634b03a'

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def git(root, *args):
    return subprocess.check_output(['git', *args], cwd=root, text=True).strip()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline', type=Path, required=True, help='Clean frozen #6 repository root')
    parser.add_argument('--output', type=Path, default=ROOT / 'build/selective-projection')
    parser.add_argument('--cxx', default=os.environ.get('CXX', 'g++'))
    args = parser.parse_args()
    baseline = args.baseline.resolve()
    assert git(baseline, 'rev-parse', 'HEAD') == BASE, 'Wrong baseline revision'
    assert not git(baseline, 'status', '--porcelain'), 'Dirty baseline'
    assert not git(ROOT, 'status', '--porcelain'), 'Dirty candidate'
    source = ROOT / 'tests/cavern_selective_projection.cpp'
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    cxx = shlex.split(args.cxx)
    flags = ['-std=c++17', '-O2', '-fno-fast-math', '-ffp-contract=off', '-pthread',
             '-I.', '-Ivendor/visions/include']
    inputs, commands, runs = {}, [], {}
    for label, root, extra in [('frozen006', baseline / 'experiments/voxel-frontiers-003',
                               ['-DROOF_STRIP_REFERENCE_ONLY']), ('candidate008', ROOT, [])]:
        binary = out / label
        command = cxx + flags + extra + [str(source), 'cavern/cavern.cpp',
                  'vendor/visions/src/pipeline.cpp', '-o', str(binary)]
        commands.append({'cwd': str(root), 'argv': command})
        with (out / (label + '-compile.log')).open('w') as log:
            subprocess.run(command, cwd=root, stdout=log, stderr=subprocess.STDOUT, check=True)
        result = subprocess.run([str(binary), str(out / (label + '.rgb565-rays-journal.bin'))],
                                cwd=root, capture_output=True, text=True)
        (out / (label + '.log')).write_text(result.stdout + result.stderr)
        if result.returncode:
            raise RuntimeError(label + ' witness failed: ' + result.stdout + result.stderr)
        runs[label] = result.stdout.strip()
        paths = [root / 'cavern/cavern.cpp', *sorted((root / 'cavern').glob('*.hpp')),
                 *sorted((root / 'common').glob('*.hpp')), root / 'vendor/visions/src/pipeline.cpp']
        inputs[label] = {str(p.relative_to(root)): sha(p) for p in paths}
    original = (out / 'frozen006.rgb565-rays-journal.bin').read_bytes()
    candidate = (out / 'candidate008.rgb565-rays-journal.bin').read_bytes()
    if original != candidate:
        first = next((i for i, (a,b) in enumerate(zip(original,candidate)) if a!=b), min(len(original),len(candidate)))
        raise RuntimeError('Independent final RGB565/ray/save transcript mismatch at byte ' + str(first))
    manifest = {
        'schema': 1, 'result': 'PASS', 'classification': 'native witness',
        'candidate_commit': git(ROOT,'rev-parse','HEAD'), 'candidate_tree': git(ROOT,'rev-parse','HEAD^{tree}'),
        'baseline_commit': BASE, 'baseline_tree': git(baseline,'rev-parse','HEAD^{tree}'),
        'byte_for_byte_equal': True, 'transcript_bytes': len(original),
        'transcript_sha256': hashlib.sha256(original).hexdigest(), 'runs': runs,
        'source_inputs': inputs, 'witness_sha256': sha(source), 'commands': commands,
        'compiler': subprocess.check_output(cxx+['--version'],text=True).splitlines()[0],
        'host': platform.platform(), 'utc': time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime()),
        'physical_operations': [], 'physical_status': 'PHYSICAL NOT RUN', 'cyd_fps': 'NOT MEASURED',
        'limitations': ['Host threads and modeled DMA ownership; no SPI, cache, touch or FreeRTOS timing simulation.'],
    }
    (out / 'receipt.json').write_text(json.dumps(manifest,indent=2)+'\n')
    print(json.dumps({k:manifest[k] for k in ('result','candidate_commit','candidate_tree','byte_for_byte_equal','transcript_bytes','transcript_sha256','physical_status')},indent=2))

if __name__ == '__main__':
    main()
