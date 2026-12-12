#!/usr/bin/env python3
"""Reproduce wire-order parity, real-adapter ownership and host conversion A/B."""
from pathlib import Path
import argparse
import csv
import hashlib
import json
import os
import platform
import statistics
import subprocess
import time

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
ENGINE = REPO / 'experiments/voxel-frontiers-003'


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def percentile(values, q):
    values = sorted(values)
    return values[max(0, min(len(values)-1, int((len(values)-1)*q+.5)))]


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--out', type=Path, required=True)
    p.add_argument('--cxx', default='g++')
    p.add_argument('--cpu', type=int, default=6)
    p.add_argument('--sanitize', action='store_true')
    p.add_argument('--no-leak-check', action='store_true', help='Declare LeakSanitizer unavailable under an instrumented/ptrace executor; address/UB checks remain enabled')
    p.add_argument('--smoke', action='store_true')
    a = p.parse_args()
    out = a.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    compiler = subprocess.check_output([a.cxx, '--version'], text=True).splitlines()[0]
    flags = ['-std=c++17', '-fno-access-control', '-fno-fast-math', '-ffp-contract=off',
             '-DCAVERN_SCALAR_DDA=1', '-DCAVERN_LAB_NATIVE=1', '-DCAVERN_WIRE_PALETTE=1',
             '-I'+str(ENGINE), '-I'+str(ENGINE/'vendor/visions/include')]
    flags += ['-O1', '-g', '-fno-omit-frame-pointer', '-fsanitize=address,undefined,float-cast-overflow'] if a.sanitize else ['-O2']
    scenes = {
        'crystal': ['-DCAVERN_NIGHT_FOREST=1', '-DCAVERN_NIGHTWOOD_LONG=1', '-DCAVERN_SHAPE_LAB=1', '-DCAVERN_CRYSTAL_RUN=1'],
        'nightwood': ['-DCAVERN_NIGHT_FOREST=1', '-DCAVERN_NIGHTWOOD_LONG=1'],
        'atlas': [],
    }
    commands, results = [], {}
    env = os.environ.copy()
    env['ASAN_OPTIONS'] = 'halt_on_error=1:detect_leaks='+('0' if a.no_leak_check else '1')
    env['UBSAN_OPTIONS'] = 'halt_on_error=1:print_stacktrace=1'
    def run(name, command, *, expected=0):
        commands.append(command)
        started = time.monotonic()
        proc = subprocess.run(command, text=True, capture_output=True, env=env)
        elapsed = time.monotonic()-started
        (out/(name+'.log')).write_text(proc.stdout+proc.stderr)
        if proc.returncode != expected:
            raise RuntimeError(f'{name}: exit {proc.returncode}, expected {expected}; see {out/(name+".log")}')
        print(f'{name}: expected exit {expected}, {elapsed:.3f}s', flush=True)
        return proc.stdout, proc.stderr
    def pinned(command):
        return ['taskset', '-c', str(a.cpu), *command] if platform.system() == 'Linux' else command
    for scene, defines in scenes.items():
        binary = out/('wire-parity-'+scene)
        run('compile-parity-'+scene, [a.cxx, *flags, *defines, str(HERE/'wire_parity.cpp'), str(ENGINE/'cavern/cavern.cpp'), '-o', str(binary)])
        cmd = [str(binary), '--csv', str(out/('parity-'+scene+'.csv'))]
        if a.smoke:
            cmd.append('--smoke')
        stdout, _ = run('parity-'+scene, pinned(cmd))
        results[scene] = json.loads(stdout.strip().splitlines()[-1])
        _, negative = run('negative-double-swap-'+scene, pinned([str(binary), '--smoke', '--negative-double-swap']), expected=2)
        if 'wire bytes differ' not in negative:
            raise RuntimeError('Negative oracle did not fail for the intended mismatch')
        if not a.sanitize:
            bench = out/('wire-bench-'+scene)
            run('compile-bench-'+scene, [a.cxx, *flags, *defines, str(HERE/'wire_bench.cpp'), str(ENGINE/'cavern/cavern.cpp'), '-o', str(bench)])
            stdout, _ = run('bench-'+scene, pinned([str(bench), str(out/('timings-'+scene+'.csv'))]))
            rows = list(csv.DictReader((out/('timings-'+scene+'.csv')).open()))
            subsets = {}
            for hud in ('0', '1'):
                selected = [r for r in rows if r['hud']==hud]
                ratios = [float(r['ratio']) for r in selected]
                ref = [float(r['reference_conversion_swap_us']) for r in selected]
                can = [float(r['candidate_wire_conversion_us']) for r in selected]
                subsets['hudless' if hud=='0' else 'hud'] = {
                    'paired_groups': len(ratios), 'ratio_p50': statistics.median(ratios),
                    'ratio_p95': percentile(ratios,.95), 'ratio_p99': percentile(ratios,.99),
                    'slower_groups': sum(v>1 for v in ratios), 'worst_ratio': max(ratios),
                    'reference_us_p50': statistics.median(ref), 'candidate_us_p50': statistics.median(can),
                    'reference_us_p95': percentile(ref,.95), 'candidate_us_p95': percentile(can,.95),
                    'reference_us_p99': percentile(ref,.99), 'candidate_us_p99': percentile(can,.99),
                }
            results[scene]['conversion_bench'] = {'run': json.loads(stdout.strip().splitlines()[-1]), 'subsets': subsets}
    binary = out/'transport-ownership'
    run('compile-ownership', [a.cxx, *flags, *scenes['crystal'], '-DARDUINO_ARCH_ESP32=1',
        '-I'+str(HERE/'mocks'), '-I'+str(ENGINE/'tests/cavern_window_mocks'),
        str(HERE/'transport_ownership.cpp'), str(ENGINE/'cavern/cavern.cpp'),
        *[str(ENGINE/'vendor/visions/src'/f'{name}.cpp') for name in ('esp32','pipeline','byte_order')], '-o', str(binary)])
    stdout, _ = run('ownership', pinned([str(binary)]))
    results['ownership'] = json.loads(stdout.strip().splitlines()[-1])
    inputs = sorted([*HERE.glob('*.cpp'), *HERE.glob('*.py'), *HERE.glob('mocks/*.hpp'),
                     HERE.parent/'shared/workloads.hpp', *[p for p in (ENGINE/'cavern').iterdir() if p.suffix in ('.cpp','.hpp','.inc')],
                     *[p for p in (ENGINE/'common').glob('*.hpp')],
                     *[p for p in (ENGINE/'tests/cavern_window_mocks').rglob('*') if p.suffix in ('.h','.hpp')],
                     *[p for p in (ENGINE/'vendor/visions').rglob('*') if p.suffix in ('.cpp','.h')]])
    receipt = {'format': 1, 'result':'PASS', 'compiler':compiler, 'commands':commands,
               'commit':subprocess.check_output(['git','rev-parse','HEAD'],cwd=REPO,text=True).strip(),
               'tree':subprocess.check_output(['git','rev-parse','HEAD^{tree}'],cwd=REPO,text=True).strip(),
               'dirty':bool(subprocess.check_output(['git','status','--porcelain'],cwd=REPO,text=True).strip()),
               'cpu_affinity_requested':a.cpu, 'host':platform.platform(), 'smoke':a.smoke,
               'sanitizers':['address','undefined','float-cast-overflow'] if a.sanitize else [],
               'leak_check':'DISABLED explicitly: executor does not support LeakSanitizer under ptrace' if a.no_leak_check else 'Enabled for sanitizer run',
               'inputs':{str(x.relative_to(REPO)):sha(x) for x in inputs}, 'results':results,
               'outputs':{x.name:sha(x) for x in sorted(out.iterdir()) if x.is_file() and x.name!='receipt.json'},
               'physical_run':False, 'emulator_used':False,
               'limits':'Host ownership doubles cannot model SPI, DMA timing, FreeRTOS scheduling, caches, panel scanout or input-to-photon. Inherited hung-DMA/worker waits remain unqualified.',
               'utc':time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime())}
    (out/'receipt.json').write_text(json.dumps(receipt,indent=2)+'\n')
    print(out/'receipt.json', flush=True)


if __name__=='__main__':
    main()
