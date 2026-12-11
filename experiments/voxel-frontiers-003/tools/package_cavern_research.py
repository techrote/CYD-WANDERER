#!/usr/bin/env python3
"""Package a clean, source-bound optional cave image; performs no device operations."""
from pathlib import Path
import argparse
import hashlib
import json
import shutil
import subprocess
import tempfile
import zipfile
from cavern_identity import ROOT, inputs, fingerprint, git, digest

BASE = 'af09c3a8910d68a6d1b41f305efc4a26929e0617'
PREFIX = 'experiments/voxel-frontiers-003/'
BOOT_APP0_SHA = 'f94c5d786a7a8fab06ac5d10e33bf37711a6697636dc037559ea19cc410a17f0'


def read(path):
    return json.loads(path.read_text())


def checked_receipt(folder, name, commit, tree):
    receipt = read(folder / name)
    if receipt.get('dirty') is not False or receipt.get('commit') != commit or receipt.get('tree') != tree:
        raise RuntimeError('Receipt is not bound to the selected clean source: ' + str(folder / name))
    for relative, expected in receipt['outputs'].items():
        path = folder / relative
        if not path.is_file() or digest(path) != expected:
            raise RuntimeError('Changed or missing receipt output: ' + str(path))
    for relative, expected in receipt['inputs'].items():
        if digest(ROOT / relative) != expected:
            raise RuntimeError('Changed source dependency: ' + relative)
    return receipt


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path, default=ROOT / '.pio/build/cyd-cavern-research')
    parser.add_argument('--boot-app0', type=Path, required=True)
    parser.add_argument('--native', type=Path, default=ROOT / 'build/cavern-adapter-native')
    parser.add_argument('--sanitize', type=Path, default=ROOT / 'build/cavern-adapter-sanitize')
    parser.add_argument('--comparison', type=Path, default=ROOT / 'build/ray-setup')
    parser.add_argument('--output', type=Path, default=ROOT / 'build/distributions/CYD-ROOFED-ATLAS-004-RESEARCH.zip')
    args = parser.parse_args()
    if git('status', '--porcelain', '--untracked-files=all'):
        raise RuntimeError('Commit the complete candidate before packaging; dirty source is not deliverable')
    commit, tree = git('rev-parse', 'HEAD'), git('rev-parse', 'HEAD^{tree}')
    production = inputs()
    build = checked_receipt(args.build, 'build-receipt.json', commit, tree)
    if build['target'] != 'cavern-research-firmware' or build['source_sha256'] != fingerprint(production) or build['inputs'] != production:
        raise RuntimeError('Wrong cave firmware dependency identity')
    if build['source_sha256'].encode() not in (args.build / 'firmware.bin').read_bytes():
        raise RuntimeError('Firmware lacks its full source identity')
    for folder in (args.native, args.sanitize):
        witness = checked_receipt(folder, 'receipt.json', commit, tree)
        if witness.get('result') != 'PASS' or any(row.get('result') != 'PASS' for row in witness['results']):
            raise RuntimeError('Unsuccessful cave software witness')
    sanitizer = read(args.sanitize / 'receipt.json')
    if sanitizer.get('sanitizers') != ['address', 'undefined', 'float-cast-overflow']:
        raise RuntimeError('Required sanitizer set absent')
    comparison = checked_receipt(args.comparison, 'build-receipt.json', commit, tree)
    if (comparison.get('target') != 'cavern-ray-setup-comparison' or comparison.get('result') != 'PASS'
            or comparison.get('physical_operations') != [] or comparison.get('physical_fps') != 'NOT MEASURED'
            or comparison.get('reference_commit') != '30e5e2ff0087b68e9b1b1d540323aeb16b867350'
            or comparison.get('target_comparison', {}).get('result') != 'PASS'):
        raise RuntimeError('Required exact-pose and target-stack comparison is missing')
    if digest(args.boot_app0) != BOOT_APP0_SHA:
        raise RuntimeError('Unexpected pinned boot_app0 bytes')
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='cave-package-', dir=args.output.parent) as temporary:
        root = Path(temporary) / 'CYD-ROOFED-ATLAS-004-RESEARCH'
        (root / 'firmware').mkdir(parents=True)
        for name in ('firmware.bin', 'bootloader.bin', 'partitions.bin', 'firmware.elf',
                     'firmware.map', 'resources.json', 'build-receipt.json'):
            shutil.copy2(args.build / name, root / 'firmware' / name)
        shutil.copy2(args.boot_app0, root / 'firmware/boot_app0.bin')
        shutil.copy2(ROOT / 'distribution/CAVERN-RESEARCH-GUIDE.md', root / 'START-HERE.md')
        (root / 'docs').mkdir()
        for name in ('CROWN-RETURN.md', 'SERVICE-POLICY.md', 'INCREMENTAL-RAYS.md'):
            shutil.copy2(ROOT / 'docs/continuation-004' / name, root / 'docs' / name)
        shutil.copytree(args.native, root / 'evidence/native')
        shutil.copytree(args.sanitize, root / 'evidence/sanitize')
        shutil.copytree(args.comparison, root / 'evidence/ray-setup')
        for relative in ('vendor/SOURCES.json', 'aviator/NOTICE.md'):
            source = ROOT / relative
            if source.is_file():
                target = root / 'licenses' / relative.replace('/', '_')
                target.parent.mkdir(exist_ok=True); shutil.copy2(source, target)
        shutil.copytree(ROOT / 'vendor/notices', root / 'licenses/notices')
        repo = Path(git('rev-parse', '--show-toplevel'))
        patch = subprocess.check_output(['git', 'diff', '--binary', '--full-index', BASE, commit], cwd=repo)
        (root / 'SOURCE.patch').write_bytes(patch)
        source = {
            'format': 1, 'repository': 'https://github.com/techrote/CYD-WANDERER',
            'commit': commit, 'tree': tree, 'base_commit': BASE,
            'base_tree': git('rev-parse', BASE + '^{tree}'), 'source_prefix': PREFIX,
            'source_sha256': fingerprint(production), 'inputs': production,
            'patch_sha256': hashlib.sha256(patch).hexdigest(),
            'disposition': 'Experimental / Draft / HOLD', 'physical_acceptance': 'NOT RUN',
            'components': {'firmware.bin': '0x10000', 'bootloader.bin': '0x1000',
                           'partitions.bin': '0x8000', 'boot_app0.bin': '0xe000'},
            'physical_operations': [],
        }
        (root / 'SOURCE.json').write_text(json.dumps(source, indent=2) + '\n')
        sums = ''.join(digest(p) + '  ' + str(p.relative_to(root)) + '\n'
                       for p in sorted(root.rglob('*')) if p.is_file())
        (root / 'SHA256SUMS.txt').write_text(sums)
        manifest = {
            'format': 1, 'kind': 'cavern-research', 'source_commit': commit, 'source_tree': tree,
            'physical_acceptance': 'NOT RUN',
            'files': {str(p.relative_to(root)): {'sha256': digest(p), 'bytes': p.stat().st_size}
                      for p in sorted(root.rglob('*')) if p.is_file()},
        }
        (root / 'package-manifest.json').write_text(json.dumps(manifest, indent=2) + '\n')
        with zipfile.ZipFile(args.output, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
            for path in sorted(root.rglob('*')):
                if not path.is_file():
                    continue
                info = zipfile.ZipInfo(str(Path(root.name) / path.relative_to(root)), (2026, 12, 10, 0, 0, 0))
                info.compress_type = zipfile.ZIP_DEFLATED
                info.external_attr = 0o100644 << 16
                archive.writestr(info, path.read_bytes())
    print(json.dumps({'archive': str(args.output), 'bytes': args.output.stat().st_size,
                      'sha256': digest(args.output), 'commit': commit, 'tree': tree}, indent=2))


if __name__ == '__main__':
    main()
