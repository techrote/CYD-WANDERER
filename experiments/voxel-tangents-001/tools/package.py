#!/usr/bin/env python3
"""Assemble source-bound offline/browser and separate-mode firmware distributions."""
from __future__ import annotations
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import time
import zipfile

ROOT = Path(__file__).resolve().parents[1]
REPO = ROOT.parents[1]
PREFIX = 'experiments/voxel-tangents-001/'
MODES = ('aviator', 'sideworld', 'isometric')
BASE = 'c6e517f8e944f3591f6745862ce76149a28e50f5'
FRAMEWORK = 'platformio/framework-arduinoespressif32@4.20017.260907+sha.dcc1105b'
BOOT_HASH = 'f94c5d786a7a8fab06ac5d10e33bf37711a6697636dc037559ea19cc410a17f0'


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def git(*args):
    return subprocess.check_output(['git', '-C', str(REPO), *args])


def identity():
    return {'commit': git('rev-parse', 'HEAD').decode().strip(),
            'tree': git('rev-parse', 'HEAD^{tree}').decode().strip()}


def source_target(folder, candidate):
    receipt_path = folder / 'build-receipt.json'
    receipt = json.loads(receipt_path.read_text())
    for name, expected in receipt['inputs'].items():
        path = ROOT / name
        if not path.is_file() or sha(path) != expected:
            raise ValueError('Build is stale against current source: ' + name)
        committed = git('show', candidate['commit'] + ':' + PREFIX + name)
        if hashlib.sha256(committed).hexdigest() != expected:
            raise ValueError('Source is not committed at the claimed candidate: ' + name)
    aggregate = hashlib.sha256(json.dumps(receipt['inputs'], sort_keys=True).encode()).hexdigest()
    if aggregate != receipt['source_sha256']:
        raise ValueError('Build source aggregate mismatch')
    for name, expected in receipt['outputs'].items():
        if sha(folder / name) != expected:
            raise ValueError('Build output changed: ' + str(folder / name))
    return {'inputs': receipt['inputs'], 'source_sha256': aggregate,
            'build_receipt_sha256': sha(receipt_path),
            'build_commit': receipt['commit'], 'build_tree': receipt['tree']}


def committed_input(relative, source):
    path = ROOT / relative
    if not path.is_file() or path.is_symlink():
        raise ValueError('Package input must be an ordinary file: ' + relative)
    digest = sha(path)
    committed = git('show', source['commit'] + ':' + PREFIX + relative)
    if hashlib.sha256(committed).hexdigest() != digest:
        raise ValueError('Package input differs from claimed Git candidate: ' + relative)
    source['package_inputs'][relative] = digest
    return path


def copy_committed(relative, destination, source):
    path = committed_input(relative, source)
    destination.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(path, destination)
    if sha(destination) != source['package_inputs'][relative]:
        raise ValueError('Package input changed while copying: ' + relative)
    source['package_files'][destination.relative_to(Path(source['_package_root'])).as_posix()] = relative


def source_document(candidate, targets, extras=None):
    source = {**candidate, 'package_inputs': {}, 'package_files': {}}
    intake_path = committed_input('evidence/intake/source-identities.json', source)
    committed_input('tools/package.py', source)
    intake = json.loads(intake_path.read_text())
    return {'format': 1, 'repository': 'https://github.com/techrote/CYD-WANDERER',
            **source, 'base': BASE, 'targets': targets,
            'donors': {'visions': intake['visions_reference'],
                       'wander_readonly': intake['wander_readonly_reference'],
                       'inspected_pr1': intake['pr1'], 'amber_rift': intake['amber_rift']},
            'extra_artifacts': extras or {}, 'physical_operations': []}


def common_files(destination, source):
    for path in sorted((ROOT / 'vendor/notices').rglob('*')):
        if path.is_file():
            copy_committed(path.relative_to(ROOT).as_posix(),
                           destination / 'licenses' / path.relative_to(ROOT / 'vendor/notices'), source)
    copy_committed('aviator/NOTICE.md', destination / 'licenses/VOXEL-LINEAGE.md', source)
    copy_committed('vendor/SOURCES.json', destination / 'licenses/DISPLAY-SOURCES.json', source)


def finish(destination, kind, source, output):
    common_files(destination, source)
    for name, expected in source['package_inputs'].items():
        if sha(ROOT / name) != expected:
            raise ValueError('Package input changed during assembly: ' + name)
    source.pop('_package_root')
    (destination / 'SOURCE.json').write_text(json.dumps(source, indent=2) + '\n')
    files = sorted(p for p in destination.rglob('*') if p.is_file())
    sums = ''.join(sha(p) + '  ' + p.relative_to(destination).as_posix() + '\n' for p in files)
    (destination / 'SHA256SUMS.txt').write_text(sums)
    files = sorted(p for p in destination.rglob('*') if p.is_file())
    manifest = {
        'format': 1, 'kind': kind, 'disposition': 'Experimental / Draft / HOLD',
        'source': {**{k: source[k] for k in ('commit', 'tree')},
                   'source_file_sha256': sha(destination / 'SOURCE.json')},
        'generator': {'path': PREFIX + 'tools/package.py', 'sha256': sha(Path(__file__))},
        'files': {p.relative_to(destination).as_posix(): {'sha256': sha(p), 'bytes': p.stat().st_size}
                  for p in files},
        'physical_operations': [],
    }
    (destination / 'package-manifest.json').write_text(json.dumps(manifest, indent=2) + '\n')
    timestamp = int(git('show', '-s', '--format=%ct', source['commit']).decode())
    date = time.gmtime(max(timestamp, 315532800))[:6]
    archive = output / (destination.name + '.zip')
    with zipfile.ZipFile(archive, 'w', compression=zipfile.ZIP_DEFLATED, compresslevel=9) as bundle:
        for path in sorted(p for p in destination.rglob('*') if p.is_file()):
            entry = zipfile.ZipInfo(destination.name + '/' + path.relative_to(destination).as_posix(), date)
            entry.create_system = 3
            entry.external_attr = 0o100644 << 16
            entry.compress_type = zipfile.ZIP_DEFLATED
            bundle.writestr(entry, path.read_bytes(), compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)
    with zipfile.ZipFile(archive) as check:
        if check.testzip() is not None:
            raise ValueError('ZIP CRC verification failed')
    return {'file': str(archive), 'sha256': sha(archive), 'bytes': archive.stat().st_size,
            'kind': kind, 'source': manifest['source'], 'files': len(manifest['files']) + 1}


def browser(staging, output, candidate):
    built = ROOT / 'build/web'
    source = source_document(candidate, {'web': source_target(built, candidate)})
    destination = staging / 'CYD-VOXEL-TANGENTS-001-BROWSER'
    destination.mkdir()
    source['_package_root'] = str(destination)
    receipt = json.loads((built / 'build-receipt.json').read_text())
    for name in [*receipt['outputs'], 'build-receipt.json']:
        path = destination / name
        path.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(built / name, path)
    if not (destination / 'START-HERE.html').is_file():
        raise ValueError('Missing offline guide')
    # These are actual rendered images, separate from the playable core.
    media = destination / 'media'; media.mkdir()
    for mode, name in [('aviator', 'aviator-visual-atlas.png'),
                       ('sideworld', 'sideworld-atlas.png'),
                       ('isometric', 'isometric-atlas.png')]:
        copy_committed(mode + '/evidence/' + name, media / name, source)
    atlas = ROOT / 'evidence/browser-firefox/comparative-atlas.png'
    if atlas.is_file():
        copy_committed('evidence/browser-firefox/' + atlas.name, media / atlas.name, source)
    # Authored render recordings and normal-input traces are inspectable offline.
    for path in sorted((ROOT / 'media').rglob('*')):
        if path.is_file():
            copy_committed(path.relative_to(ROOT).as_posix(),
                           media / path.relative_to(ROOT / 'media'), source)
    for path in sorted((ROOT / 'sideworld/evidence').glob('*.gif')):
        copy_committed(path.relative_to(ROOT).as_posix(), media / 'sideworld' / path.name, source)
    for mode, pattern in [('aviator', '*-input.csv'), ('sideworld', '*-input.csv'),
                          ('isometric', '*-input-trace.jsonl')]:
        for path in sorted((ROOT / mode / 'evidence').glob(pattern)):
            copy_committed(path.relative_to(ROOT).as_posix(),
                           destination / 'traces' / mode / path.name, source)
    for path in sorted((ROOT / 'aviator/evidence').glob('*-video.json')):
        copy_committed(path.relative_to(ROOT).as_posix(), media / 'aviator' / path.name, source)
    copy_committed('aviator/evidence/source-receipt.json', media / 'aviator/source-receipt.json', source)
    copy_committed('sideworld/evidence/MANIFEST.json', media / 'sideworld/MANIFEST.json', source)
    copy_committed('sideworld/evidence/receipt.json', media / 'sideworld/receipt.json', source)
    copy_committed('isometric/evidence/qualification-receipt.json', media / 'isometric/qualification-receipt.json', source)
    return finish(destination, 'browser', source, output)


def find_boot_app0(argument):
    if argument:
        path = argument.resolve()
    else:
        core = Path(os.environ.get('PLATFORMIO_CORE_DIR', Path.home() / '.platformio'))
        path = core / 'packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin'
    if not path.is_file() or path.stat().st_size != 8192 or sha(path) != BOOT_HASH:
        raise ValueError('Pinned framework boot_app0.bin is missing or differs from the verified artifact')
    return path


def firmware(staging, output, candidate, boot_argument):
    boot = find_boot_app0(boot_argument)
    targets = {mode: source_target(ROOT / '.pio/build' / ('cyd-' + mode), candidate) for mode in MODES}
    source = source_document(candidate, targets, {'framework_boot_app0': {
        'sha256': sha(boot), 'bytes': boot.stat().st_size, 'framework': FRAMEWORK,
        'source_path': 'tools/partitions/boot_app0.bin'}})
    destination = staging / 'CYD-VOXEL-TANGENTS-001-FIRMWARE'
    destination.mkdir()
    source['_package_root'] = str(destination)
    for mode in MODES:
        built = ROOT / '.pio/build' / ('cyd-' + mode)
        folder = destination / 'modes' / mode
        folder.mkdir(parents=True)
        receipt = json.loads((built / 'build-receipt.json').read_text())
        for name in [*receipt['outputs'], 'build-receipt.json']:
            shutil.copy2(built / name, folder / name)
        shutil.copy2(boot, folder / 'boot_app0.bin')
        layout = {'format': 1, 'chip': 'esp32', 'flash_size_bytes': 4194304,
                  'flash_mode': 'dio', 'flash_frequency_hz': 40000000,
                  'images': [{'offset': offset, 'file': name} for offset, name in
                             [('0x1000', 'bootloader.bin'), ('0x8000', 'partitions.bin'),
                              ('0xe000', 'boot_app0.bin'), ('0x10000', 'firmware.bin')]]}
        (folder / 'flash-layout.json').write_text(json.dumps(layout, indent=2) + '\n')
    for name in ('flash_verified.py', 'FLASH-GUIDE.md', 'PHYSICAL-EVALUATION.md'):
        copy_committed('distribution/' + name, destination / name, source)
    (destination / 'requirements-flashing.txt').write_text('esptool==4.11.0\n')
    return finish(destination, 'firmware', source, output)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('kind', choices=['browser', 'firmware', 'all'])
    parser.add_argument('--output', type=Path, default=ROOT / 'build/distributions')
    parser.add_argument('--boot-app0', type=Path)
    args = parser.parse_args()
    output = args.output.resolve(); output.mkdir(parents=True, exist_ok=True)
    staging = output / ('staging-' + str(time.time_ns()))
    staging.mkdir()
    candidate = identity()
    results = []
    if args.kind in ('browser', 'all'):
        results.append(browser(staging, output, candidate))
    if args.kind in ('firmware', 'all'):
        results.append(firmware(staging, output, candidate, args.boot_app0))
    (output / 'package-build-receipt.json').write_text(json.dumps({'format': 1, 'packages': results}, indent=2) + '\n')
    print(json.dumps(results, indent=2))


if __name__ == '__main__':
    try:
        main()
    except (ValueError, OSError, KeyError, subprocess.CalledProcessError) as error:
        raise SystemExit('PACKAGE FAILED: ' + str(error))
