#!/usr/bin/env python3
"""Reproduce protected Wanderer 004 on an exact, read-only VISI0NS donor."""
from __future__ import annotations
import argparse
from datetime import datetime, timezone
import hashlib
import io
import json
from pathlib import Path, PurePosixPath
import subprocess
import tarfile
import tempfile

ROOT = Path(__file__).resolve().parents[1]
REPO = ROOT.parents[1]
DONOR_COMMIT = '8a5cab55e814993361ba0aa3724746eacaa110a4'
DONOR_TREE = 'a62b742774930d1bab8452b8bf31e7031a1d53cd'
PATCH_SHA = '1cfcc3a13087d68d8f67fa7006c13c819d97c5a1b18d2b74f767ad8e192d7d03'
WITNESS_SHA = 'eb1d35ab51b641b4f8d0a89a388591cfce35b2f1490986511c749bd15f718c17'


def sha(data):
    return hashlib.sha256(data).hexdigest()


def git(donor, *args):
    return subprocess.check_output(['git', '-C', str(donor), *args])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--donor', required=True, type=Path)
    parser.add_argument('--output', type=Path, default=ROOT / 'build/baseline-004')
    parser.add_argument('--compiler', default='g++')
    args = parser.parse_args()
    donor = args.donor.resolve()
    output = args.output.resolve()
    if output.exists() and any(output.iterdir()):
        raise SystemExit('Output must be empty; previous evidence is never overwritten.')
    output.mkdir(parents=True, exist_ok=True)
    initial = {'head': git(donor, 'rev-parse', 'HEAD').decode().strip(),
               'status': git(donor, 'status', '--porcelain').decode()}
    tree = git(donor, 'rev-parse', DONOR_COMMIT + '^{tree}').decode().strip()
    if tree != DONOR_TREE:
        raise SystemExit('Exact donor tree is unavailable.')
    patch = REPO / 'wanderer-004/stock-controls-menu-and-transfer.patch'
    witness = REPO / 'wanderer-004/host-witness.cpp'
    if sha(patch.read_bytes()) != PATCH_SHA or sha(witness.read_bytes()) != WITNESS_SHA:
        raise SystemExit('Protected original patch or host witness changed.')
    archive = git(donor, 'archive', DONOR_COMMIT, 'include', 'src', 'platformio.ini')
    receipt = {'format': 1, 'started_utc': datetime.now(timezone.utc).isoformat(),
               'donor': {'commit': DONOR_COMMIT, 'tree': tree,
                         'selected_archive_sha256': sha(archive)},
               'patch_sha256': PATCH_SHA, 'original_witness_sha256': WITNESS_SHA,
               'compiler': subprocess.check_output([args.compiler, '--version']).decode(),
               'physical_operations': [], 'result': 'NOT COMPLETED'}
    # The donor is only read. Patch application happens outside every checkout.
    with tempfile.TemporaryDirectory(prefix='cyd-original-004-') as temporary:
        source = Path(temporary)
        with tarfile.open(fileobj=io.BytesIO(archive)) as bundle:
            for member in bundle.getmembers():
                path = PurePosixPath(member.name)
                if path.is_absolute() or '..' in path.parts or not (member.isdir() or member.isfile()):
                    raise SystemExit('Unexpected source archive member: ' + member.name)
                target = source.joinpath(*path.parts)
                if member.isdir():
                    target.mkdir(parents=True, exist_ok=True)
                else:
                    target.parent.mkdir(parents=True, exist_ok=True)
                    target.write_bytes(bundle.extractfile(member).read())
        subprocess.run(['git', 'apply', '--check', str(patch)], cwd=source, check=True)
        subprocess.run(['git', 'apply', str(patch)], cwd=source, check=True)
        core = sorted(p for directory in ('app', 'kernels', 'kernel_scenes', 'population', 'display')
                      for p in (source / 'src' / directory).rglob('*.cpp') if 'esp32' not in str(p))
        receipt['patched_inputs'] = {p.relative_to(source).as_posix(): sha(p.read_bytes())
                                     for p in sorted(source.rglob('*')) if p.is_file()}
        executable = output / 'original-004-witness'
        command = [args.compiler, '-std=c++17', '-O2', '-pthread', '-Wall', '-Wextra',
                   '-fno-fast-math', '-ffp-contract=off', '-I', str(source / 'include'),
                   *map(str, core), str(witness), '-o', str(executable)]
        receipt['compile_command'] = command
        receipt['reproduction_note'] = 'Temporary paths vary; patched input hashes bind the compiled source.'
        built = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        (output / 'compile.log').write_bytes(built.stdout)
        receipt['compile_returncode'] = built.returncode
        if built.returncode == 0:
            result = subprocess.run([str(executable)], stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            (output / 'witness.log').write_bytes(result.stdout)
            receipt['run_returncode'] = result.returncode
            receipt['result'] = 'PASS' if result.returncode == 0 and result.stdout.startswith(b'PASS:') else 'FAIL'
            receipt['executable_sha256'] = sha(executable.read_bytes())
        else:
            receipt['result'] = 'FAIL'
    final = {'head': git(donor, 'rev-parse', 'HEAD').decode().strip(),
             'status': git(donor, 'status', '--porcelain').decode()}
    receipt['donor_state_before'] = initial
    receipt['donor_state_after'] = final
    receipt['donor_unchanged'] = initial == final
    receipt['finished_utc'] = datetime.now(timezone.utc).isoformat()
    receipt['logs'] = {p.name: sha(p.read_bytes()) for p in output.glob('*.log')}
    if initial != final:
        receipt['result'] = 'FAIL'
    (output / 'receipt.json').write_text(json.dumps(receipt, indent=2) + '\n')
    print(json.dumps({k: receipt[k] for k in ('result', 'donor_unchanged', 'donor')}, indent=2))
    raise SystemExit(0 if receipt['result'] == 'PASS' else 1)


if __name__ == '__main__':
    main()
