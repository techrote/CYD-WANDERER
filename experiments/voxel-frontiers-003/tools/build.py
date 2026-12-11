#!/usr/bin/env python3
"""Build and qualify the actual C++17 tangent cores on native and WebAssembly."""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import platform
import shlex
import shutil
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CORE = ['common/engine.cpp', 'aviator/aviator.cpp',
        'sideworld/sideworld.cpp', 'isometric/isometric.cpp']
COMMANDS = []


def run(args, **kwargs):
    command = list(map(str, args))
    COMMANDS.append(command)
    print('+ ' + shlex.join(command), flush=True)
    subprocess.run(command, cwd=ROOT, check=True, **kwargs)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def source_inputs(target):
    """Hash production dependencies; host fixtures are not web/firmware inputs."""
    paths = [ROOT / name for name in CORE]
    paths += list((ROOT / 'common').glob('*.hpp'))
    # Include authored world recipes and bounded auxiliary headers.
    for folder in ('aviator', 'sideworld', 'isometric') + (('cavern',) if target in ('host','web') else ()):
        paths += list((ROOT / folder).glob('*.hpp'))
        paths += list((ROOT / folder).glob('*.h'))
    paths += list((ROOT / 'vendor/visions/include').rglob('*.h'))
    paths += [Path(__file__)]
    if target == 'web':
        paths += [ROOT / 'platform/web.cpp', ROOT / 'cavern/cavern.cpp', ROOT / 'cavern/web.cpp'] + list((ROOT / 'web').glob('*'))
    if target in ('host', 'firmware'):
        paths += list((ROOT / 'vendor/visions/src').glob('*.cpp'))
        paths += list((ROOT / 'platform/esp32').glob('*'))
    if target == 'host':
        paths += [ROOT / 'platform/native.cpp']
        for folder in ('aviator', 'sideworld', 'isometric', 'tests', 'research', 'cavern'):
            paths += [p for p in (ROOT / folder).rglob('*')
                      if p.suffix in ('.cpp', '.hpp', '.h')]
    if target == 'firmware':
        paths += [ROOT / 'platformio.ini', ROOT / 'tools/pio_receipt.py',
                  ROOT / 'tools/elf_resources.py']
    return {str(p.relative_to(ROOT)): digest(p)
            for p in sorted(set(paths)) if p.is_file()}


def git_value(*args):
    try:
        return subprocess.check_output(['git', *args], cwd=ROOT, text=True,
                                       stderr=subprocess.DEVNULL).strip()
    except subprocess.CalledProcessError:
        return 'unavailable'


def receipt(target, out, initial, outputs, compiler, metadata=None):
    current = source_inputs(target)
    if initial != current:
        raise RuntimeError('Source changed during build; rebuild before packaging')
    data = {
        'format': 1, 'target': target,
        'commit': git_value('rev-parse', 'HEAD'),
        'tree': git_value('rev-parse', 'HEAD^{tree}'),
        'dirty': bool(git_value('status', '--porcelain', '--', '.')),
        'source_sha256': hashlib.sha256(json.dumps(current, sort_keys=True).encode()).hexdigest(),
        'inputs': current,
        'outputs': {str(p.relative_to(out)): digest(p) for p in outputs},
        'compiler': compiler, 'host': platform.platform(), 'commands': COMMANDS,
        'utc': time.strftime('%Y-%m-%dT%H:%M:%SZ', time.gmtime()),
        'physical_operations': [],
    }
    if metadata:
        data['qualification'] = metadata
    (out / 'build-receipt.json').write_text(json.dumps(data, indent=2) + '\n')


def host(args):
    out = ROOT / 'build' / ('sanitize' if args.sanitize else 'native')
    out.mkdir(parents=True, exist_ok=True)
    initial = source_inputs('host')
    cxx = shlex.split(args.cxx or os.environ.get('CXX', 'g++'))
    compiler = subprocess.check_output(cxx + ['--version'], text=True).splitlines()[0]
    flags = ['-std=c++17', '-Wall', '-Wextra', '-Wpedantic',
             '-fno-fast-math', '-ffp-contract=off', '-pthread',
             '-I.', '-Ivendor/visions/include']
    flags += (['-O1', '-g', '-fno-omit-frame-pointer',
               '-fsanitize=address,undefined,float-cast-overflow']
              if args.sanitize else ['-O2'])
    tests = [
        ('aviator/test_aviator.cpp', ['aviator/aviator.cpp'], [], True),
        ('aviator/test_parallel.cpp', ['aviator/aviator.cpp'], [], False),
        ('aviator/inspect_aviator.cpp', ['aviator/aviator.cpp'], [], True),
        ('aviator/test_expedition.cpp', ['common/engine.cpp','aviator/aviator.cpp'], ['-DTANGENT_ONLY=0'], True),
        ('aviator/test_contour_counters.cpp', ['common/engine.cpp','aviator/aviator.cpp'], ['-DTANGENT_ONLY=0'], False),
        ('aviator/test_discoveries.cpp', ['common/engine.cpp','aviator/aviator.cpp'], ['-DTANGENT_ONLY=0'], True),
        ('aviator/test_touch_expedition.cpp', ['common/engine.cpp','aviator/aviator.cpp'], ['-DTANGENT_ONLY=0'], True),
        ('sideworld/qualify.cpp', ['sideworld/sideworld.cpp'], [], True),
        ('sideworld/qualify_expeditions.cpp', ['sideworld/sideworld.cpp'], [], True),
        ('isometric/test_isometric.cpp', ['isometric/isometric.cpp'], [], True),
        ('isometric/test_expedition.cpp', ['isometric/isometric.cpp'], [], True),
        ('isometric/test_marker_picking.cpp', ['isometric/isometric.cpp'], [], False),
        ('tests/test_engine.cpp', CORE + ['vendor/visions/src/pipeline.cpp',
                                       'vendor/visions/src/byte_order.cpp'], [], False),
        ('tests/input_review_test.cpp', [], [], False),
        ('tests/test_progress.cpp', CORE, [], False),
        ('tests/esp32_progress_modes_test.cpp', CORE, ['-Itests/esp32_review_mocks'], False),
        ('tests/esp32_progress_test.cpp', ['common/engine.cpp','isometric/isometric.cpp'], ['-DTANGENT_ONLY=2','-Itests/esp32_review_mocks'], False),
        ('tests/esp32_review_test.cpp', ['common/engine.cpp', 'aviator/aviator.cpp',
         'vendor/visions/src/pipeline.cpp', 'platform/esp32/resource_descriptor.cpp'],
         ['-DTANGENT_ONLY=0', '-DTANGENTS_LCD_HZ=40000000',
          '-DTANGENTS_PARALLEL_ROWS=1', '-Itests/esp32_review_mocks'], False),
        ('tests/sideworld_touch_test.cpp', ['common/engine.cpp', 'sideworld/sideworld.cpp'],
         ['-DTANGENT_ONLY=1'], False),
        ('research/volumetric/test_cave.cpp', ['research/volumetric/cave.cpp'], [], True),
        ('sideworld/test_frontier.cpp', ['common/engine.cpp','sideworld/sideworld.cpp'], ['-DTANGENT_ONLY=1'], True),
        ('sideworld/test_ending_presentation.cpp', ['common/engine.cpp','sideworld/sideworld.cpp'], ['-DTANGENT_ONLY=1'], True),
        ('cavern/test_cavern.cpp', ['cavern/cavern.cpp'], [], True),
        ('cavern/test_ladder_resume.cpp', ['cavern/cavern.cpp'], [], True),
        ('cavern/test_crown_return.cpp', ['cavern/cavern.cpp'], [], False),
        ('aviator/test_stripe_band.cpp', [], [], False),
    ]
    outputs = []
    for test, sources, extra, captures in tests:
        if not (ROOT / test).is_file():
            raise RuntimeError('Missing qualification source: ' + test)
        name = Path(test).parent.name + '-' + Path(test).stem
        executable = out / name
        run(cxx + extra + flags + [test, *sources, '-o', executable])
        environment = os.environ.copy()
        if args.sanitize and args.no_leak_sanitizer:
            environment['ASAN_OPTIONS'] = 'detect_leaks=0:halt_on_error=1'
        command = [executable]
        if captures:
            capture_dir = out / (name + '-captures')
            capture_dir.mkdir(parents=True, exist_ok=True)
            command.append(capture_dir)
        log_path = out / (name + '.log')
        try:
            with log_path.open('w') as log:
                run(command, stdout=log, stderr=subprocess.STDOUT, env=environment)
        finally:
            print(log_path.read_text()[-8000:], flush=True)
        outputs += [executable, log_path]
    if not args.sanitize:
        executable = out / 'tangent-lab'
        run(cxx + flags + ['platform/native.cpp', *CORE, '-o', executable])
        run([executable, out / 'lab'])
        outputs += [executable, out / 'lab/benchmark.json']
    outputs += [p for p in out.rglob('*') if p.is_file() and p.name != 'build-receipt.json' and p not in outputs]
    receipt('host', out, initial, outputs, compiler, {
        'sanitizers': ['address', 'undefined', 'float-cast-overflow'] if args.sanitize else [],
        'leak_sanitizer_disabled': args.sanitize and args.no_leak_sanitizer,
        'scope': 'Native computation and injected ownership/input witnesses; no physical device',
    })


def web(args):
    out = ROOT / 'build/web'
    out.mkdir(parents=True, exist_ok=True)
    emxx = shlex.split(args.emxx or os.environ.get('EMXX', 'em++'))
    initial = source_inputs('web')
    shutil.copytree(ROOT / 'web', out, dirs_exist_ok=True)
    compiler = subprocess.check_output(emxx + ['--version'], text=True).splitlines()[0]
    run(emxx + ['-std=c++17', '-O3', '-fno-fast-math', '-ffp-contract=off',
                '-I.', '-Ivendor/visions/include', *CORE, 'platform/web.cpp',
                '--no-entry', '-sMODULARIZE=1', '-sEXPORT_NAME=createTangents',
                '-sENVIRONMENT=web', '-sFILESYSTEM=0', '-sSINGLE_FILE=1',
                '-sALLOW_MEMORY_GROWTH=0', '-sINITIAL_MEMORY=16777216',
                '-sSTACK_SIZE=131072', "-sEXPORTED_RUNTIME_METHODS=['cwrap']",
                '-o', out / 'tangents.js'])
    run(emxx + ['-std=c++17', '-O3', '-fno-fast-math', '-ffp-contract=off', '-I.', '-Ivendor/visions/include',
                'cavern/cavern.cpp', 'cavern/web.cpp', '--no-entry', '-sMODULARIZE=1',
                '-sEXPORT_NAME=createCavern', '-sENVIRONMENT=web', '-sFILESYSTEM=0',
                '-sSINGLE_FILE=1', '-sALLOW_MEMORY_GROWTH=0', '-sINITIAL_MEMORY=16777216',
                '-sSTACK_SIZE=131072', "-sEXPORTED_RUNTIME_METHODS=['cwrap']", '-o', out / 'cavern.js'])
    outputs = [p for p in out.iterdir() if p.is_file() and p.name != 'build-receipt.json']
    receipt('web', out, initial, outputs, compiler)
    print('Offline evaluator: ' + str(out / 'index.html'))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('target', choices=['host', 'web'])
    parser.add_argument('--sanitize', action='store_true')
    parser.add_argument('--no-leak-sanitizer', action='store_true',
                        help='Only for ptrace runtimes where LeakSanitizer itself cannot operate')
    parser.add_argument('--cxx')
    parser.add_argument('--emxx')
    args = parser.parse_args()
    host(args) if args.target == 'host' else web(args)


if __name__ == '__main__':
    try:
        main()
    except (RuntimeError, subprocess.CalledProcessError) as error:
        print('BUILD FAILED: ' + str(error), file=sys.stderr)
        sys.exit(1)
