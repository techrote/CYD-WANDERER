#!/usr/bin/env python3
"""Exact-pose old/new cave pixels and adjacent ABBA/BAAB projection measurements."""
from pathlib import Path
import argparse
import csv
import hashlib
import json
import os
import platform
import re
import shlex
import shutil
import statistics
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]
BASE = '30e5e2ff0087b68e9b1b1d540323aeb16b867350'
PREFIX = 'experiments/voxel-frontiers-003/'
REFERENCE = ('cavern/cavern.cpp', 'cavern/cavern.hpp', 'common/contracts.hpp', 'common/progress.hpp')
COMPUTE = 'vendor/visions/include/visions/compute.h'
DEPENDENCIES = (*REFERENCE, COMPUTE, 'cavern/fixtures.hpp', 'cavern/compare_ray_setup.cpp', 'cavern/run_ray_setup_comparison.py')


def sha(data):
    return hashlib.sha256(data).hexdigest()


def git(*args):
    return subprocess.check_output(['git', *args], cwd=ROOT)


def inputs():
    return {name: sha((ROOT / name).read_bytes()) for name in DEPENDENCIES}


def run(command, out, stem):
    result = subprocess.run(list(map(str, command)), cwd=out, capture_output=True, text=True)
    (out / (stem + '.stdout')).write_text(result.stdout)
    (out / (stem + '.stderr')).write_text(result.stderr)
    if result.returncode:
        raise RuntimeError(stem + ' failed: ' + result.stderr[-4000:])
    return result.stdout


def materialize(out, reference):
    for variant in ('reference', 'candidate'):
        folder = out / variant; (folder / 'common').mkdir(parents=True, exist_ok=True)
        for name in REFERENCE:
            value = reference[name].decode() if variant == 'reference' else (ROOT / name).read_text()
            if name.startswith('cavern/'):
                value = value.replace('../common/', 'common/')
                value = value.replace('namespace tangents::cavern {',
                                      'namespace reference_tangents::cavern_reference {' if variant == 'reference'
                                      else 'namespace tangents::cavern_candidate {')
                destination = folder / Path(name).name
            else:
                if variant == 'reference':
                    value = re.sub(r'\btangents\b', 'reference_tangents', value)
                destination = folder / name
            destination.write_text(value)
    compute = out / 'candidate' / COMPUTE
    compute.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(ROOT / COMPUTE, compute)
    (out / 'fixtures.hpp').write_text((ROOT / 'cavern/fixtures.hpp').read_text().replace('../common/', 'candidate/common/'))
    shutil.copy2(ROOT / 'cavern/compare_ray_setup.cpp', out / 'compare.cpp')


def target_comparison(compiler, out):
    commands, stacks, objects = [], {}, {}
    version = subprocess.check_output([str(compiler), '--version'], text=True).splitlines()[0]
    for variant in ('reference', 'candidate'):
        object_path = out / (variant + '-xtensa.o')
        command = [str(compiler), '-std=gnu++17', '-O2', '-DCAVERN_RETAINED_GEOMETRY=1', '-fno-fast-math', '-ffp-contract=off',
                   '-fno-exceptions', '-fno-rtti', '-mlongcalls', '-fstack-usage',
                   '-I' + str(out / 'candidate/vendor/visions/include'), '-c',
                   str(out / variant / 'cavern.cpp'), '-o', str(object_path)]
        commands.append(command); run(command, out, variant + '-xtensa-compile')
        stack_file = out / (variant + '-xtensa.su')
        stacks[variant] = [line for line in stack_file.read_text().splitlines()
                           if any(name in line for name in ('prepare(', 'startProjection(', 'projectThrough(', 'ray(', 'rayPrepared('))]
        objects[variant] = {'bytes': object_path.stat().st_size, 'sha256': sha(object_path.read_bytes())}
    result = {'result': 'PASS', 'compiler': version, 'commands': commands, 'function_stack_frames': stacks,
              'objects': objects, 'scope': 'Compiler per-function stack frames; not complete transitive call depth or physical high-water',
              'physical_operations': [], 'physical_stack_highwater': 'NOT MEASURED'}
    (out / 'target-stack.json').write_text(json.dumps(result, indent=2) + '\n')
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, default=ROOT / 'build/ray-setup')
    parser.add_argument('--cxx', default=os.environ.get('CXX', 'g++'))
    parser.add_argument('--target-compiler', type=Path)
    parser.add_argument('--target-only', action='store_true')
    parser.add_argument('--reference-commit', default=BASE,
                        help='Exact retained implementation to compare; recorded in every receipt')
    args = parser.parse_args(); out = args.output.resolve(); out.mkdir(parents=True, exist_ok=True)
    reference_commit = args.reference_commit
    initial = inputs()
    reference = {name: git('show', reference_commit + ':' + PREFIX + name) for name in REFERENCE}
    reference_inputs = {name: sha(data) for name, data in reference.items()}
    # Both old and new headers are compiled separately in distinct namespaces.
    # Only the common input contract must still agree for the explicit field bridge.
    if reference['common/contracts.hpp'] != (ROOT / 'common/contracts.hpp').read_bytes():
        raise RuntimeError('Input contract changed; review the comparison bridge explicitly')
    commit = git('rev-parse', 'HEAD').decode().strip()
    tree = git('rev-parse', 'HEAD^{tree}').decode().strip()
    dirty = bool(git('status', '--porcelain', '--', '.').strip())
    if args.target_only:
        if not args.target_compiler:
            raise RuntimeError('--target-only requires the actual target compiler')
        receipt = json.loads((out / 'build-receipt.json').read_text())
        if receipt['inputs'] != initial or receipt['commit'] != commit or receipt['tree'] != tree or dirty:
            raise RuntimeError('Target augmentation requires the unchanged clean native comparison source')
        for name, digest in receipt['outputs'].items():
            if sha((out / name).read_bytes()) != digest:
                raise RuntimeError('Native comparison output changed: ' + name)
        if (out / 'native-build-receipt.json').exists():
            raise RuntimeError('Target supplement already exists; retain it rather than overwrite')
        shutil.copy2(out / 'build-receipt.json', out / 'native-build-receipt.json')
        receipt['target_comparison'] = target_comparison(args.target_compiler.resolve(), out)
    else:
        materialize(out, reference)
        source_identity = {'reference_commit': reference_commit, 'reference_tree': git('rev-parse', reference_commit + '^{tree}').decode().strip(),
                           'reference_inputs': reference_inputs, 'candidate_inputs': initial,
                           'candidate_commit': None if dirty else commit, 'candidate_tree': None if dirty else tree,
                           'dirty': dirty, 'namespace_note': 'Old and new common headers are independently compiled; only ordinary Input fields cross namespaces'}
        (out / 'source-identity.json').write_text(json.dumps(source_identity, indent=2) + '\n')
        cxx = shlex.split(args.cxx); binary = out / ('compare.exe' if os.name == 'nt' else 'compare')
        command = cxx + ['-std=c++17', '-O2', '-DCAVERN_RETAINED_GEOMETRY=1', '-Wall', '-Wextra', '-fno-fast-math', '-ffp-contract=off',
                         '-I' + str(out / 'candidate/vendor/visions/include'),
                         'compare.cpp', 'reference/cavern.cpp', 'candidate/cavern.cpp', '-o', str(binary)]
        run(command, out, 'native-compile')
        result = json.loads(run([binary, out / 'trials.csv'], out, 'native-comparison').strip().splitlines()[-1])
        (out / 'result.json').write_text(json.dumps(result, indent=2) + '\n')
        rows = list(csv.DictReader((out / 'trials.csv').open()))
        ratios = [float(row['candidate_us']) / float(row['reference_us']) for row in rows]
        if result.get('result') != 'PASS' or len(rows) < 1000:
            raise RuntimeError('Incomplete exact-frame comparison')
        ordered = sorted(ratios)
        summary = {**result, 'geometry_recipe': 'retained-003', 'paired_samples': len(rows), 'median_candidate_over_reference': statistics.median(ratios),
                   'p05_ratio': ordered[len(rows) // 20], 'p95_ratio': ordered[int(len(rows) * .95)],
                   'median_reference_us': statistics.median(float(row['reference_us']) for row in rows),
                   'median_candidate_us': statistics.median(float(row['candidate_us']) for row in rows),
                   'adverse_samples': sum(value > 1 for value in ratios),
                   'scope': 'Hosted adjacent ABBA/BAAB, identical complete projection work; no device-yield/display time or physical FPS inference'}
        (out / 'summary.json').write_text(json.dumps(summary, indent=2) + '\n')
        receipt = {'format': 1, 'target': 'cavern-ray-setup-comparison', 'result': 'PASS',
                   'commit': commit, 'tree': tree, 'dirty': dirty, 'inputs': initial,
                   'source_sha256': sha(json.dumps(initial, sort_keys=True).encode()),
                   'reference_commit': reference_commit, 'reference_tree': source_identity['reference_tree'],
                   'reference_inputs': reference_inputs, 'compiler': subprocess.check_output(cxx + ['--version'], text=True).splitlines()[0],
                   'commands': [command, [str(binary), str(out / 'trials.csv')]],
                   'physical_operations': [], 'physical_fps': 'NOT MEASURED',
                   'geometry_recipe': 'retained-003',
                   'host': platform.platform(), 'utc': time.strftime('%Y-%m-%dT%H:%M:%SZ', time.gmtime())}
        if args.target_compiler:
            receipt['target_comparison'] = target_comparison(args.target_compiler.resolve(), out)
    if inputs() != initial:
        raise RuntimeError('Comparison source changed during execution')
    receipt['outputs'] = {str(p.relative_to(out)): sha(p.read_bytes()) for p in sorted(out.rglob('*'))
                          if p.is_file() and p.name != 'build-receipt.json'}
    (out / 'build-receipt.json').write_text(json.dumps(receipt, indent=2) + '\n')
    print(json.dumps({'result': 'PASS', 'output': str(out), 'commit': commit, 'dirty': dirty,
                      'reference': reference_commit, 'target_compiled': 'target_comparison' in receipt}, indent=2))


if __name__ == '__main__':
    main()
