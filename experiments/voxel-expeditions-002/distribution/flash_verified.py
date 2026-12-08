#!/usr/bin/env python3
"""Validate locally by default. Flash only after explicit port/MAC selection and confirmation."""
from __future__ import annotations
import argparse
import hashlib
import importlib.metadata
import json
from pathlib import Path, PurePosixPath
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parent
MODES = ('aviator', 'sideworld', 'isometric')
OFFSETS = ((0x1000, 'bootloader.bin'), (0x8000, 'partitions.bin'),
           (0xe000, 'boot_app0.bin'), (0x10000, 'firmware.bin'))
BOOT_APP0_SHA256 = 'f94c5d786a7a8fab06ac5d10e33bf37711a6697636dc037559ea19cc410a17f0'
FRAMEWORK = 'platformio/framework-arduinoespressif32@4.20017.260907+sha.dcc1105b'


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def read_object(path):
    def unique(pairs):
        result = {}
        for key, value in pairs:
            if key in result:
                raise ValueError('Duplicate JSON key: ' + key)
            result[key] = value
        return result
    result = json.loads(path.read_text(encoding='utf-8'), object_pairs_hook=unique)
    if not isinstance(result, dict):
        raise ValueError('Expected JSON object: ' + path.name)
    return result


def relative_path(name):
    if not isinstance(name, str) or not name or '\\' in name:
        raise ValueError('Invalid package member path')
    path = PurePosixPath(name)
    if path.is_absolute() or path.as_posix() != name or any(part in ('.', '..') or ':' in part for part in path.parts):
        raise ValueError('Unsafe package member path: ' + name)
    return path


def validate(mode):
    if mode not in MODES:
        raise ValueError('Unknown firmware mode')
    # Inventory is derived from disk before trusting any manifest entry. In
    # particular, removing an image from the manifest cannot skip its digest.
    actual_files = set()
    for path in ROOT.rglob('*'):
        relative = path.relative_to(ROOT).as_posix()
        if path.is_symlink():
            raise ValueError('Symbolic link in package: ' + relative)
        if path.is_file() and relative != 'package-manifest.json':
            actual_files.add(relative)
        elif not path.is_dir() and not path.is_file():
            raise ValueError('Special file in package: ' + str(path.relative_to(ROOT)))
    if (ROOT / 'package-manifest.json').is_symlink():
        raise ValueError('Symbolic-link package manifest')
    manifest = read_object(ROOT / 'package-manifest.json')
    source = read_object(ROOT / 'SOURCE.json')
    if (type(manifest.get('format')) is not int or manifest['format'] != 1 or manifest.get('kind') != 'firmware' or
            type(source.get('format')) is not int or source['format'] != 1 or source.get('physical_operations') != [] or
            not isinstance(source.get('targets'), dict) or set(source['targets']) != set(MODES)):
        raise ValueError('Unexpected package identity')
    members = manifest.get('files')
    if not isinstance(members, dict) or set(members) != actual_files:
        raise ValueError('Manifest must list every extracted file exactly once, excluding itself')
    if (sha(ROOT / 'SOURCE.json') != manifest['source']['source_file_sha256'] or
            any(manifest['source'][key] != source[key] for key in ('commit', 'tree'))):
        raise ValueError('Source receipt digest mismatch')
    required = {'SOURCE.json', 'flash_verified.py', 'FLASH-GUIDE.md', 'PHYSICAL-EVALUATION.md'}
    for name in ('bootloader.bin', 'partitions.bin', 'boot_app0.bin', 'firmware.bin',
                 'firmware.elf', 'firmware.map', 'build-receipt.json', 'resources.json', 'flash-layout.json'):
        required.add('modes/' + mode + '/' + name)
    if not required <= set(members):
        raise ValueError('Selected mode is missing required bound artifacts')
    for relative, expected in members.items():
        path = ROOT.joinpath(*relative_path(relative).parts).resolve()
        if not path.is_relative_to(ROOT) or not path.is_file():
            raise ValueError('Missing or unsafe package member: ' + relative)
        if (not isinstance(expected, dict) or type(expected.get('bytes')) is not int or
                not re.fullmatch('[0-9a-f]{64}', str(expected.get('sha256', ''))) or
                path.stat().st_size != expected['bytes'] or sha(path) != expected['sha256']):
            raise ValueError('Package member changed: ' + relative)
    folder = ROOT / 'modes' / mode
    target = source['targets'][mode]
    receipt_path = folder / 'build-receipt.json'
    receipt = read_object(receipt_path)
    if (sha(receipt_path) != target['build_receipt_sha256'] or type(receipt.get('format')) is not int or
            receipt['format'] != 1 or receipt.get('target') != 'firmware' or
            receipt.get('physical_operations') != [] or receipt.get('inputs') != target['inputs'] or
            receipt.get('source_sha256') != target['source_sha256'] or
            receipt.get('commit') != target['build_commit'] or receipt.get('tree') != target['build_tree']):
        raise ValueError('Selected build receipt does not match SOURCE')
    outputs = receipt.get('outputs')
    if not isinstance(outputs, dict) or not {'bootloader.bin', 'partitions.bin', 'firmware.bin'} <= set(outputs):
        raise ValueError('Build receipt must bind every produced flash image')
    for name, expected in outputs.items():
        relative_path(name)
        member = 'modes/' + mode + '/' + name
        if member not in members or expected != members[member]['sha256']:
            raise ValueError('Build output is absent or differs from its manifest digest: ' + name)
    boot = source['extra_artifacts']['framework_boot_app0']
    ota = members['modes/' + mode + '/boot_app0.bin']
    if (boot.get('sha256') != BOOT_APP0_SHA256 or boot.get('bytes') != 8192 or
            boot.get('framework') != FRAMEWORK or boot.get('source_path') != 'tools/partitions/boot_app0.bin' or
            ota['sha256'] != boot['sha256'] or ota['bytes'] != boot['bytes']):
        raise ValueError('Copied framework OTA initialization data differs from its pinned receipt')
    layout = read_object(folder / 'flash-layout.json')
    actual = [(int(item['offset'], 0), item['file']) for item in layout['images']]
    if (actual != list(OFFSETS) or layout.get('chip') != 'esp32' or layout.get('flash_size_bytes') != 4194304 or
            layout.get('flash_mode') != 'dio' or layout.get('flash_frequency_hz') != 40000000):
        raise ValueError('Flash layout differs from the qualified four-image layout')
    for offset, name in OFFSETS:
        path = folder / name
        print(f'0x{offset:06x}  {name:16s}  {path.stat().st_size:7d} bytes  {sha(path)}')
    print('Source commit:', source['commit'])
    print('Disposition: EXPERIMENTAL / DRAFT / HOLD; physical acceptance is pending.')
    return folder


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mode', required=True, choices=MODES)
    parser.add_argument('--write', action='store_true', help='Owner-directed physical operation; requires all identity arguments and typed confirmation')
    parser.add_argument('--port', help='An explicitly verified serial port; no automatic discovery or historical default')
    parser.add_argument('--expected-mac', help='Expected classic ESP32 MAC, e.g. aa:bb:cc:dd:ee:ff')
    parser.add_argument('--board', choices=['ESP32-2432S028R'], help='Owner-confirmed classic CYD board identity')
    args = parser.parse_args()
    folder = validate(args.mode)
    if not args.write:
        print('Local validation complete. No port was opened and no hardware operation was attempted.')
        return 0
    if not args.port or not args.expected_mac or args.board != 'ESP32-2432S028R':
        parser.error('--write requires --port, --expected-mac and --board ESP32-2432S028R')
    expected = args.expected_mac.lower()
    if not re.fullmatch(r'(?:[0-9a-f]{2}:){5}[0-9a-f]{2}', expected):
        parser.error('--expected-mac must contain six hexadecimal octets')
    if importlib.metadata.version('esptool') != '4.11.0':
        raise ValueError('Use the pinned esptool==4.11.0 environment')
    tool = [sys.executable, '-m', 'esptool', '--chip', 'esp32', '--port', args.port]
    # --chip esp32 makes esptool reject a different chip family. This read is
    # reached only by an explicit --write request with a supplied board/MAC.
    read = subprocess.run(tool + ['--before', 'default_reset', '--after', 'no_reset', 'read_mac'],
                          text=True, capture_output=True, check=True)
    macs = {value.lower() for value in re.findall(r'MAC:\s*((?:[0-9a-fA-F]{2}:){5}[0-9a-fA-F]{2})', read.stdout)}
    if macs != {expected}:
        raise ValueError('Connected chip MAC differs from the expected device; no flash write was issued')
    print(f'Verified classic ESP32 on {args.port}, MAC {expected}, owner-described board {args.board}.')
    print('The LCD/touch variant cannot be identified by the ROM; the board declaration is yours.')
    phrase = 'FLASH ' + expected
    if input('Type "' + phrase + '" to write the listed experimental images: ').strip() != phrase:
        print('Cancelled. No flash write was issued. The inspection may have left the board in its bootloader.')
        return 1
    # The device inspection and interactive prompt may take time. Recheck the
    # image/receipt bytes after confirmation before constructing a write command.
    folder = validate(args.mode)
    command = tool + ['--baud', '115200', '--before', 'default_reset', '--after', 'hard_reset',
                      'write_flash', '--flash_mode', 'dio', '--flash_freq', '40m', '--flash_size', '4MB']
    for offset, name in OFFSETS:
        command += [hex(offset), str(folder / name)]
    subprocess.run(command, check=True)
    print('Write command completed. LCD, input, heap and timing acceptance still require physical evaluation.')
    return 0


if __name__ == '__main__':
    try:
        raise SystemExit(main())
    except (ValueError, KeyError, OSError, subprocess.CalledProcessError, importlib.metadata.PackageNotFoundError) as error:
        print('STOP:', error, file=sys.stderr)
        raise SystemExit(1)
