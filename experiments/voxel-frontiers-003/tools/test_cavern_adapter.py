#!/usr/bin/env python3
"""Build the actual cave board adapter and NVS transport against peripheral doubles."""
from pathlib import Path
import argparse
import json
import os
import platform
import shlex
import subprocess
import time
from cavern_identity import ROOT, inputs, fingerprint, digest, git


def source_inputs():
    values = inputs()
    paths = [Path(__file__), ROOT / 'tests/cavern_esp32_test.cpp',
             ROOT / 'tests/cavern_progress_test.cpp', ROOT / 'tests/cavern_service_budget_test.cpp']
    for directory in ('tests/cavern_esp32_mocks', 'tests/esp32_review_mocks'):
        paths.extend(p for p in (ROOT / directory).rglob('*') if p.is_file())
    values.update({str(p.relative_to(ROOT)): digest(p) for p in paths})
    return dict(sorted(values.items()))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--sanitize', action='store_true')
    parser.add_argument('--no-leak-sanitizer', action='store_true')
    parser.add_argument('--cxx', default=os.environ.get('CXX', 'g++'))
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    out = (args.output or ROOT / 'build' / ('cavern-adapter-sanitize' if args.sanitize else 'cavern-adapter-native')).resolve()
    out.mkdir(parents=True, exist_ok=True)
    initial = source_inputs()
    cxx = shlex.split(args.cxx)
    compiler = subprocess.check_output(cxx + ['--version'], text=True).splitlines()[0]
    flags = ['-std=c++17', '-Wall', '-Wextra', '-Wpedantic', '-fno-fast-math', '-ffp-contract=off',
             '-pthread', '-Itests/cavern_esp32_mocks', '-Itests/esp32_review_mocks',
             '-I.', '-Ivendor/visions/include', '-DTANGENTS_LCD_HZ=40000000', '-DTANGENTS_PARALLEL_ROWS=1']
    flags += ['-O1', '-g', '-fno-omit-frame-pointer', '-fsanitize=address,undefined,float-cast-overflow'] if args.sanitize else ['-O2']
    environment = os.environ.copy()
    if args.sanitize:
        environment['ASAN_OPTIONS'] = 'halt_on_error=1' + (':detect_leaks=0' if args.no_leak_sanitizer else '')
        environment['UBSAN_OPTIONS'] = 'halt_on_error=1:print_stacktrace=1'
    commands, results = [], []
    cases = (
        ('service-budget', ['tests/cavern_service_budget_test.cpp']),
        ('progress', ['tests/cavern_progress_test.cpp', 'cavern/cavern.cpp']),
        ('adapter', ['tests/cavern_esp32_test.cpp', 'cavern/cavern.cpp',
                     'vendor/visions/src/pipeline.cpp', 'platform/cavern_esp32/resource_descriptor.cpp']),
    )
    for name, sources in cases:
        binary = out / (name + '.exe' if os.name == 'nt' else name)
        command = cxx + flags + sources + ['-o', str(binary)]
        commands.append(command)
        print('+ ' + shlex.join(command), flush=True)
        with (out / (name + '-compile.log')).open('w') as log:
            subprocess.run(command, cwd=ROOT, stdout=log, stderr=subprocess.STDOUT, check=True)
        run = subprocess.run([str(binary)], cwd=ROOT, env=environment, capture_output=True, text=True)
        (out / (name + '.log')).write_text(run.stdout + run.stderr)
        print(run.stdout, end='', flush=True)
        if run.returncode:
            print(run.stderr, flush=True)
            raise RuntimeError(name + ' failed with exit ' + str(run.returncode))
        results.append(json.loads(run.stdout.strip().splitlines()[-1]))
    if source_inputs() != initial:
        raise RuntimeError('Witness source changed during execution')
    outputs = {p.name: digest(p) for p in out.iterdir() if p.is_file() and p.name != 'receipt.json'}
    receipt = {
        'format': 1, 'target': 'cavern-board-software-witness', 'result': 'PASS',
        'commit': git('rev-parse', 'HEAD'), 'tree': git('rev-parse', 'HEAD^{tree}'),
        'dirty': bool(git('status', '--porcelain', '--', '.')), 'source_sha256': fingerprint(initial),
        'inputs': initial, 'outputs': outputs, 'compiler': compiler, 'commands': commands,
        'sanitizers': ['address', 'undefined', 'float-cast-overflow'] if args.sanitize else [],
        'leak_sanitizer_disabled': bool(args.sanitize and args.no_leak_sanitizer),
        'host': platform.platform(), 'utc': time.strftime('%Y-%m-%dT%H:%M:%SZ', time.gmtime()),
        'results': results, 'physical_operations': [], 'physical_acceptance': 'NOT RUN',
        'boundary': 'Actual setup/acquisition/dispatch/frame/persistence code; mocked peripherals and scheduling clocks',
    }
    (out / 'receipt.json').write_text(json.dumps(receipt, indent=2) + '\n')
    print('Saved ' + str(out / 'receipt.json'), flush=True)


if __name__ == '__main__':
    main()
