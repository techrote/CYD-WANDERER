#!/usr/bin/env python3
"""Independent read-only cave archive, Git, ESP image and ELF inventory audit.

Never executes a packaged program or opens a serial device. Shares only the
existing defensive ZIP/ESP format readers, not the builder's source/resource code.
"""
from pathlib import Path, PurePosixPath
import argparse
import csv
import hashlib
import json
import re
import struct
import statistics
import subprocess
from verify_packages import (extract_fresh, json_document, require, safe_relative,
                             inspect_image, inspect_partitions, HEX40, HEX64,
                             BOOT_APP0_SHA256, MARKERS, VerificationError)

BASE = 'af09c3a8910d68a6d1b41f305efc4a26929e0617'
PREFIX = 'experiments/voxel-frontiers-003/'


def sha(data):
    return hashlib.sha256(data).hexdigest()


def git(repo, *args):
    return subprocess.check_output(['git', '-C', str(repo), *args])


def production_names(paths):
    names = {'cavern/cavern.cpp', 'platform/esp32/board.hpp', 'platform/esp32/resource_descriptor.hpp',
             'platformio.ini', 'tools/cavern_identity.py', 'tools/cavern_pio_receipt.py',
             'tools/cavern_resources.py', 'tools/elf_resources.py'}
    names.update('common/' + name for name in ('contracts.hpp', 'input.hpp', 'overlay.hpp', 'progress.hpp', 'resources.hpp'))
    for name in paths:
        p = PurePosixPath(name)
        if (p.parent.as_posix() == 'cavern' and p.suffix == '.hpp') or (
            p.parent.as_posix() == 'platform/cavern_esp32' and p.suffix in ('.cpp', '.hpp')) or (
            name.startswith('vendor/visions/include/') and p.suffix == '.h') or (
            p.parent.as_posix() == 'vendor/visions/src' and p.suffix == '.cpp'):
            names.add(name)
    require(names <= paths, 'Source tree lacks a required cave dependency')
    return names


def verify_inputs(values, expected, repo, commit):
    require(isinstance(values, dict) and set(values) == expected, 'Incomplete or widened dependency inventory')
    for name, digest in values.items():
        safe_relative(name); require(HEX64.fullmatch(str(digest)), 'Invalid input hash')
        require(sha(git(repo, 'show', commit + ':' + PREFIX + name)) == digest, 'Source blob mismatch: ' + name)
    return sha(json.dumps(values, sort_keys=True).encode())


def linked_resources(data, map_data):
    require(len(data) >= 52 and data[:7] == b'\x7fELF\x01\x01\x01', 'Not ELF32 little endian')
    require(struct.unpack_from('<HH', data, 16) == (2, 94), 'Not an executable Xtensa ELF')
    offset = struct.unpack_from('<I', data, 32)[0]
    stride, count, name_index = struct.unpack_from('<HHH', data, 46)
    require(stride == 40 and 0 < count and name_index < count and offset + stride * count <= len(data), 'Invalid ELF section table')
    sections = [struct.unpack_from('<10I', data, offset + i * stride) for i in range(count)]
    names_section = sections[name_index]
    require(names_section[4] + names_section[5] <= len(data), 'ELF section strings overrun')
    names = data[names_section[4]:names_section[4] + names_section[5]]
    def string(table, position):
        require(position < len(table), 'ELF string index invalid')
        end = table.find(b'\0', position); require(end >= 0, 'Unterminated ELF string')
        return table[position:end].decode('ascii')
    section_names, allocated = [], {}
    for entry in sections:
        name = string(names, entry[0]); section_names.append(name)
        require(entry[1] == 8 or entry[4] + entry[5] <= len(data), 'ELF section overrun')
        if entry[2] & 2:
            allocated[name] = entry[5]
    require(b'Memory Configuration' in map_data and b'Linker script and memory map' in map_data, 'Missing linker map')
    require(b'8tangents6cavern6Cavern' in data and b'8tangents6cavern6Cavern' in map_data, 'Missing actual volumetric class')
    for marker in MARKERS.values():
        require(marker not in data and marker not in map_data, 'Unexpected other game in separate cave image')
    fields = ('magic', 'version', 'mode', 'engine_bytes', 'mode_storage_bytes', 'dma_strip_bytes',
              'dma_strip_count', 'worker_stack_bytes', 'loop_stack_bytes', 'touch_queue_bytes')
    descriptor = None
    for table in sections:
        if table[1] != 2:
            continue
        require(table[9] == 16 and table[5] % 16 == 0 and table[6] < len(sections), 'Invalid ELF symbols')
        owner = sections[table[6]]
        require(owner[4] + owner[5] <= len(data), 'ELF symbol strings overrun')
        strings = data[owner[4]:owner[4] + owner[5]]
        for position in range(table[4], table[4] + table[5], 16):
            name, address, size, _, _, index = struct.unpack_from('<IIIBBH', data, position)
            if string(strings, name) != 'tangent_resource_descriptor':
                continue
            require(descriptor is None and index < len(sections), 'Duplicate or invalid descriptor')
            section = sections[index]; within = address - section[3]
            require(size == 40 and section_names[index] == '.flash.rodata' and 0x3f400000 <= address <= 0x3f800000 - 40,
                    'Descriptor not in expected mapped flash')
            require(0 <= within and within + size <= section[5], 'Descriptor outside owning section')
            descriptor = dict(zip(fields, struct.unpack_from('<10I', data, section[4] + within)))
            descriptor.update(elf_section='.flash.rodata', elf_section_flags=section[2], address=address)
    require(descriptor is not None, 'Missing compiler descriptor')
    require((descriptor['magic'], descriptor['version'], descriptor['mode']) == (0x54474e31, 1, 3), 'Wrong descriptor schema or game')
    require(0 < descriptor['mode_storage_bytes'] <= descriptor['engine_bytes'] <= 28672, 'Cave storage bound violated')
    require((descriptor['dma_strip_bytes'], descriptor['dma_strip_count'], descriptor['worker_stack_bytes'],
             descriptor['loop_stack_bytes'], descriptor['touch_queue_bytes']) == (5120, 2, 4096, 8192, 384), 'Unexpected buffer/task/queue layout')
    return {
        'compiler_sizeof': descriptor, 'allocated_sections': allocated, 'elf_sha256': sha(data),
        'static_dram_bytes': sum(allocated.get(n, 0) for n in ('.dram0.data', '.dram0.bss', '.noinit')),
        'iram_sections_bytes': sum(v for k, v in allocated.items() if k.startswith('.iram')),
        'startup_game_allocations_bytes': descriptor['engine_bytes'] + 10240,
        'explicit_game_dma_and_task_stack_payload_bytes': descriptor['engine_bytes'] + 10240 + 4096 + 8192,
    }


def bind_application_elf(application, elf):
    require(len(application) >= 208 and application[32:36] == b'\x32\x54\xcd\xab', 'Application description is missing')
    require(application[0xb0:0xd0] == hashlib.sha256(elf).digest(),
            'Application embedded ELF digest does not match packaged ELF')


def verify_comparison(folder, repo, commit, tree):
    receipt = json_document(folder / 'build-receipt.json')
    require(receipt.get('format') == 1 and receipt.get('target') == 'cavern-ray-setup-comparison'
            and receipt.get('result') == 'PASS' and receipt.get('dirty') is False,
            'Missing clean successful ray-setup producer')
    require(receipt.get('commit') == commit and receipt.get('tree') == tree, 'Stale ray-setup candidate')
    require(receipt.get('physical_operations') == [] and receipt.get('physical_fps') == 'NOT MEASURED', 'Unsupported comparison physical claim')
    names = {'cavern/cavern.cpp', 'cavern/cavern.hpp', 'common/contracts.hpp', 'common/progress.hpp',
             'cavern/fixtures.hpp', 'cavern/compare_ray_setup.cpp', 'cavern/run_ray_setup_comparison.py',
             'vendor/visions/include/visions/compute.h'}
    require(verify_inputs(receipt['inputs'], names, repo, commit) == receipt['source_sha256'], 'Comparison candidate fingerprint differs')
    reference_commit = '30e5e2ff0087b68e9b1b1d540323aeb16b867350'
    require(receipt.get('reference_commit') == reference_commit and receipt.get('reference_tree') ==
            git(repo, 'rev-parse', reference_commit + '^{tree}').decode().strip(), 'Comparison reference identity differs')
    verify_inputs(receipt['reference_inputs'], {'cavern/cavern.cpp', 'cavern/cavern.hpp', 'common/contracts.hpp', 'common/progress.hpp'}, repo, reference_commit)
    compute_name = 'vendor/visions/include/visions/compute.h'
    require((folder / 'candidate' / compute_name).read_bytes() == git(repo, 'show', commit + ':' + PREFIX + compute_name),
            'Materialized compute contract differs from exact candidate source')
    source_identity = json_document(folder / 'source-identity.json')
    for name, value in {'reference_commit': reference_commit, 'reference_tree': receipt['reference_tree'],
                        'reference_inputs': receipt['reference_inputs'], 'candidate_inputs': receipt['inputs'],
                        'candidate_commit': commit, 'candidate_tree': tree, 'dirty': False}.items():
        require(source_identity.get(name) == value, 'Comparison materialization identity differs: ' + name)
    # Audit the actual separately compiled sources, not only the advertised Git
    # dependency list. Namespace changes are the sole permitted transformation.
    for variant, selected in (('reference', reference_commit), ('candidate', commit)):
        for name in receipt['reference_inputs']:
            expected = git(repo, 'show', selected + ':' + PREFIX + name).decode()
            if name.startswith('cavern/'):
                expected = expected.replace('../common/', 'common/').replace(
                    'namespace tangents::cavern {',
                    'namespace reference_tangents::cavern_reference {' if variant == 'reference'
                    else 'namespace tangents::cavern_candidate {')
                target = folder / variant / Path(name).name
            else:
                if variant == 'reference':
                    expected = re.sub(r'\btangents\b', 'reference_tangents', expected)
                target = folder / variant / name
            require(target.read_text() == expected, 'Compiled comparison source differs: ' + variant + '/' + name)
    require((folder / 'compare.cpp').read_bytes() == git(repo, 'show', commit + ':' + PREFIX + 'cavern/compare_ray_setup.cpp'),
            'Compiled comparison producer differs from selected source')
    expected_fixture = git(repo, 'show', commit + ':' + PREFIX + 'cavern/fixtures.hpp').decode().replace('../common/', 'candidate/common/')
    require((folder / 'fixtures.hpp').read_text() == expected_fixture, 'Compiled ordinary-control fixture differs')
    actual = {str(p.relative_to(folder)): sha(p.read_bytes()) for p in folder.rglob('*')
              if p.is_file() and p.name != 'build-receipt.json'}
    require(receipt.get('outputs') == actual, 'Ray-setup receipt does not cover exact output inventory')
    summary = json_document(folder / 'summary.json'); result = json_document(folder / 'result.json')
    require(result.get('result') == 'PASS' and result.get('physical_fps') == 'NOT MEASURED', 'Incomplete exact-frame result')
    require(result.get('matched_frames', 0) >= 5000 and result.get('ordinary_ticks', 0) >= 13000, 'Incomplete ordinary route/yaw/pitch population')
    require(result.get('compared_pixels') == result['matched_frames'] * 320 * 240, 'Compared pixel population differs')
    require(result.get('service_callbacks') == result['matched_frames'] * 30 * 2, 'Service callback population differs')
    require(result.get('reference_bytes') == result.get('candidate_bytes') and 0 < result['candidate_bytes'] <= 28672, 'Unexpected persistent cave growth')
    for name, value in result.items():
        require(summary.get(name) == value, 'Summary changed exact-frame result: ' + name)
    with (folder / 'trials.csv').open() as stream:
        rows = list(csv.DictReader(stream))
    require(len(rows) >= 1000 and len(rows) == summary.get('paired_samples'), 'Paired timing population differs')
    require(len(rows) == result['matched_frames'] // 3 and
            [int(row['frame']) for row in rows] == list(range(3, result['matched_frames'] + 1, 3)),
            'Paired timing omitted or duplicated matched poses')
    require({int(row['route']) for row in rows} == {0, 1, 2, 3}, 'Missing traversal or turning population')
    ratios = []
    for row in rows:
        reference, candidate = float(row['reference_us']), float(row['candidate_us'])
        require(reference > 0 and candidate > 0 and reference < 1e9 and candidate < 1e9, 'Invalid paired timing')
        require(0 < int(row['ray_steps']) <= 1843200 and 0 < int(row['max_ray_steps']) <= 96, 'Invalid matched ray work')
        require(int(row['baab']) in (0, 1) and int(row['route']) in range(4), 'Unknown comparison order/route')
        ratios.append(candidate / reference)
    ordered = sorted(ratios)
    measurements = {'median_candidate_over_reference': statistics.median(ratios),
                    'p05_ratio': ordered[len(rows) // 20], 'p95_ratio': ordered[int(len(rows) * .95)],
                    'median_reference_us': statistics.median(float(row['reference_us']) for row in rows),
                    'median_candidate_us': statistics.median(float(row['candidate_us']) for row in rows)}
    for name, value in measurements.items():
        require(abs(float(summary.get(name, -1)) - value) <= max(1e-9, abs(value) * 1e-9), 'Summary statistic differs from raw pairs: ' + name)
    require(summary.get('adverse_samples') == sum(value > 1 for value in ratios), 'Adverse timing samples were discarded')
    target = receipt.get('target_comparison', {})
    require(target.get('result') == 'PASS' and target.get('physical_operations') == [] and
            target.get('physical_stack_highwater') == 'NOT MEASURED', 'Missing actual target compile/stack boundary')
    require(json_document(folder / 'target-stack.json') == target, 'Target supplement differs from receipt')
    for variant in ('reference', 'candidate'):
        obj = (folder / (variant + '-xtensa.o')).read_bytes()
        require(obj[:7] == b'\x7fELF\x01\x01\x01' and struct.unpack_from('<HH', obj, 16) == (1, 94), 'Comparison object is not Xtensa ELF32')
        require(target['objects'][variant] == {'bytes': len(obj), 'sha256': sha(obj)}, 'Target object inventory differs')
        frames = [line for line in (folder / (variant + '-xtensa.su')).read_text().splitlines()
                  if 'prepare(' in line or 'ray(' in line or 'rayPrepared(' in line]
        require(frames == target['function_stack_frames'][variant] and frames, 'Target stack rows differ')
    return {'result': 'PASS', 'reference_commit': reference_commit, **result, **measurements,
            'paired_samples': len(rows), 'adverse_samples': summary['adverse_samples'],
            'target_stack_frames': target['function_stack_frames'], 'physical_fps': 'NOT MEASURED'}


def verify(archive, repo, output):
    root, inventory, total = extract_fresh(archive, output)
    manifest = json_document(root / 'package-manifest.json')
    require(manifest.get('format') == 1 and manifest.get('kind') == 'cavern-research', 'Wrong archive kind')
    require(manifest.get('physical_acceptance') == 'NOT RUN', 'Unsupported physical claim')
    require(manifest.get('files') == {k: v for k, v in inventory.items() if k != 'package-manifest.json'}, 'Manifest inventory/hash mismatch')
    sums = {}
    for line in (root / 'SHA256SUMS.txt').read_text().splitlines():
        digest, name = line.split('  ', 1); safe_relative(name)
        require(name not in sums and HEX64.fullmatch(digest), 'Invalid/duplicate SHA list')
        sums[name] = digest
    require(sums == {k: v['sha256'] for k, v in inventory.items() if k not in ('SHA256SUMS.txt', 'package-manifest.json')}, 'SHA list differs from extracted bytes')
    source = json_document(root / 'SOURCE.json'); commit, tree = source.get('commit', ''), source.get('tree', '')
    require(HEX40.fullmatch(commit) and HEX40.fullmatch(tree), 'Invalid commit/tree')
    require(source.get('base_commit') == BASE and source.get('source_prefix') == PREFIX, 'Wrong reconstruction base/prefix')
    require(source.get('physical_acceptance') == 'NOT RUN' and source.get('physical_operations') == [], 'Unsupported device operations')
    require(source.get('components') == {'firmware.bin': '0x10000', 'bootloader.bin': '0x1000',
            'partitions.bin': '0x8000', 'boot_app0.bin': '0xe000'}, 'Unexpected installation offsets')
    require(manifest['source_commit'] == commit and manifest['source_tree'] == tree, 'Manifest source differs')
    require(git(repo, 'rev-parse', commit + '^{tree}').decode().strip() == tree, 'Git tree mismatch')
    require(git(repo, 'rev-parse', BASE + '^{tree}').decode().strip() == source['base_tree'], 'Base tree mismatch')
    patch = (root / 'SOURCE.patch').read_bytes()
    require(sha(patch) == source['patch_sha256'] and patch == git(repo, 'diff', '--binary', '--full-index', BASE, commit), 'Reconstruction patch differs from exact Git source')
    all_paths = git(repo, 'ls-tree', '-r', '--name-only', commit).decode().splitlines()
    paths = {name[len(PREFIX):] for name in all_paths if name.startswith(PREFIX)}
    production = production_names(paths)
    identity = verify_inputs(source['inputs'], production, repo, commit)
    require(identity == source['source_sha256'], 'Incorrect source fingerprint')
    firmware = root / 'firmware'
    build = json_document(firmware / 'build-receipt.json')
    require(build.get('target') == 'cavern-research-firmware' and build.get('dirty') is False and
            build.get('commit') == commit and build.get('tree') == tree, 'Firmware is not selected clean source')
    require(build['inputs'] == source['inputs'] and build['source_sha256'] == identity, 'Firmware dependency mismatch')
    require(build['qualification']['physical_acceptance'] == 'NOT RUN', 'Firmware physical claim unsupported')
    expected_packages = {'espressif32': '7.1.3', 'framework-arduinoespressif32': '4.20017.260907+sha.dcc1105b',
                         'toolchain-xtensa-esp32': '8.4.0+2021r2-patch5', 'tool-esptoolpy': '2.41100.260830',
                         'tool-scons': '4.40801.0'}
    require(set(build.get('resolved_packages', {})) == set(expected_packages), 'Resolved toolchain inventory missing')
    for name, version in expected_packages.items():
        item = build['resolved_packages'][name]
        require(item.get('version') == version and HEX64.fullmatch(str(item.get('manifest_sha256', ''))), 'Wrong resolved toolchain package: ' + name)
    for name, digest in build['outputs'].items():
        safe_relative(name); require(sha((firmware / name).read_bytes()) == digest, 'Changed compiled output: ' + name)
    application = inspect_image((firmware / 'firmware.bin').read_bytes(), 'cave application')
    bootloader = inspect_image((firmware / 'bootloader.bin').read_bytes(), 'bootloader')
    require(identity.encode() in (firmware / 'firmware.bin').read_bytes(), 'Application lost full source fingerprint')
    require(sha((firmware / 'boot_app0.bin').read_bytes()) == BOOT_APP0_SHA256, 'Wrong OTA selection bytes')
    partitions = inspect_partitions((firmware / 'partitions.bin').read_bytes())
    app = next((p for p in partitions if p['name'] == 'app0'), None)
    require(app is not None and app['offset'] == 0x10000 and app['bytes'] == 1310720 and application['bytes'] <= app['bytes'], 'App exceeds qualified slot')
    require(bootloader['bytes'] <= 0x7000, 'Bootloader overlaps partition table')
    elf = (firmware / 'firmware.elf').read_bytes()
    bind_application_elf((firmware / 'firmware.bin').read_bytes(), elf)
    facts = linked_resources(elf, (firmware / 'firmware.map').read_bytes())
    resources = json_document(firmware / 'resources.json')
    for key, value in facts.items():
        require(resources.get(key) == value, 'Resource receipt disagrees with ELF: ' + key)
    require(resources.get('physical_frame_rate') == 'NOT MEASURED', 'Unsupported physical frame rate')
    witness_names = production | {'tools/test_cavern_adapter.py', 'tests/cavern_esp32_test.cpp', 'tests/cavern_progress_test.cpp', 'tests/cavern_service_budget_test.cpp'}
    witness_names |= {name for name in paths if name.startswith(('tests/cavern_esp32_mocks/', 'tests/esp32_review_mocks/'))}
    witnesses = {}
    for kind in ('native', 'sanitize'):
        folder = root / 'evidence' / kind; receipt = json_document(folder / 'receipt.json')
        require(receipt.get('result') == 'PASS' and receipt.get('dirty') is False and receipt.get('commit') == commit and receipt.get('tree') == tree, 'Stale/failed witness')
        require(verify_inputs(receipt['inputs'], witness_names, repo, commit) == receipt['source_sha256'], 'Witness source fingerprint differs')
        require(receipt.get('physical_operations') == [] and receipt.get('physical_acceptance') == 'NOT RUN', 'Witness exceeds peripheral-double boundary')
        for name, digest in receipt['outputs'].items():
            safe_relative(name); require(sha((folder / name).read_bytes()) == digest, 'Changed witness output')
        require(len(receipt.get('results', [])) == 3 and all(r.get('result') == 'PASS' for r in receipt['results']), 'Missing successful budget/transport/adapter witnesses')
        if kind == 'sanitize':
            require(receipt.get('sanitizers') == ['address', 'undefined', 'float-cast-overflow'], 'Sanitizer gate missing')
        witnesses[kind] = {'results': receipt['results'], 'leak_sanitizer_disabled': receipt['leak_sanitizer_disabled']}
    require((root / 'START-HERE.md').read_bytes() == git(repo, 'show', commit + ':' + PREFIX + 'distribution/CAVERN-RESEARCH-GUIDE.md'), 'Guide differs from selected source')
    comparison = verify_comparison(root / 'evidence/ray-setup', repo, commit, tree)
    return {'result': 'PASS', 'archive': str(archive.resolve()), 'sha256': sha(archive.read_bytes()),
            'extracted_root': str(root), 'files': len(inventory), 'uncompressed_bytes': total,
            'commit': commit, 'tree': tree, 'source_sha256': identity, 'application': application,
            'bootloader': bootloader, 'partitions': partitions, 'linked_resources': facts,
            'witnesses': witnesses, 'ray_setup_comparison': comparison,
            'physical_acceptance': 'NOT RUN', 'physical_operations': []}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path)
    parser.add_argument('--repo', type=Path, default=Path(__file__).resolve().parents[3])
    parser.add_argument('--output', type=Path, default=Path('build/cavern-package-verification'))
    args = parser.parse_args(); args.output.mkdir(parents=True, exist_ok=True)
    try:
        result = verify(args.archive, args.repo, args.output)
    except Exception as error:
        (args.output / 'failed-verification.json').write_text(json.dumps({'result': 'FAIL', 'error': str(error)}, indent=2) + '\n')
        raise
    (args.output / 'independent-verification.json').write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps({key: result[key] for key in ('result', 'commit', 'tree', 'files', 'sha256')}, indent=2))


if __name__ == '__main__':
    main()
