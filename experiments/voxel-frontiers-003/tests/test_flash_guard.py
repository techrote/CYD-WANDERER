#!/usr/bin/env python3
"""Inject every process/device boundary while exercising the local flash helper.

No subprocess is launched, no esptool module is imported, and no serial port is
opened. Package mutations occur only in a fresh extracted test fixture. This
test imports the reviewed repository helper, not arbitrary packaged Python.
"""
from contextlib import ExitStack, redirect_stderr, redirect_stdout
import hashlib
import importlib.util
import io
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from types import SimpleNamespace
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
checks = []
MAC = '02:00:00:00:00:01'
PORT = 'UNITTEST-NO-PHYSICAL-DEVICE'


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec); spec.loader.exec_module(module)
    return module


def main():
    verifier = load('package_verifier_flash_test', ROOT / 'tools/verify_packages.py')
    helper = load('reviewed_flash_helper', ROOT / 'distribution/flash_verified.py')
    archive = ROOT / 'build/distributions/CYD-VOXEL-FRONTIERS-003-FIRMWARE.zip'
    work = Path(tempfile.mkdtemp(prefix='flash-guard-', dir=ROOT / 'build/package-verification'))
    extracted, _, _ = verifier.extract_fresh(archive, work)
    # The local build directory may be an external-volume symlink. Production
    # helper ROOT is canonical (__file__.resolve); give its fixture the same contract.
    extracted = extracted.resolve()
    helper.ROOT = extracted
    original_manifest = (extracted / 'package-manifest.json').read_bytes()

    def invoke(name, arguments, *, version='4.11.0', returned_mac=MAC, answer='', expected=0,
               expected_calls=0, expected_error=None, confirm_mutation=None, read_error=False):
        calls = []
        def fake_run(command, **kwargs):
            calls.append({'command': list(command), 'kwargs': kwargs})
            assert command[:3] == [sys.executable, '-m', 'esptool']
            assert command[command.index('--port') + 1] == PORT
            if 'read_mac' in command:
                if read_error: raise subprocess.CalledProcessError(2, command, stderr='Injected ROM mismatch')
                return SimpleNamespace(stdout='Injected device fixture\nMAC: ' + returned_mac + '\n', returncode=0)
            assert 'write_flash' in command, 'Unknown operation reached mocked process boundary'
            return SimpleNamespace(returncode=0)
        def fake_input(prompt):
            if confirm_mutation: confirm_mutation()
            return answer
        captured = io.StringIO()
        with ExitStack() as stack:
            stack.enter_context(patch.object(helper.subprocess, 'run', fake_run))
            version_mock = stack.enter_context(patch.object(helper.importlib.metadata, 'version', return_value=version))
            input_mock = stack.enter_context(patch('builtins.input', side_effect=fake_input))
            stack.enter_context(patch.object(sys, 'argv', ['flash_verified.py', *arguments]))
            stack.enter_context(redirect_stdout(captured)); stack.enter_context(redirect_stderr(captured))
            try:
                result = helper.main()
            except (ValueError, KeyError, SystemExit, subprocess.CalledProcessError) as error:
                assert expected_error and isinstance(error, expected_error), (name, type(error), str(error))
            else:
                assert expected_error is None and result == expected, (name, result)
            assert len(calls) == expected_calls, (name, calls)
            if '--write' not in arguments:
                assert not version_mock.called and not input_mock.called, name
        checks.append({'name': name, 'pass': True, 'mocked_subprocess_calls': calls})
        return calls

    for mode in helper.MODES:
        invoke('default local validation ' + mode, ['--mode', mode])
    write = ['--mode', 'sideworld', '--write', '--port', PORT, '--expected-mac', MAC, '--board', 'ESP32-2432S028R']
    invoke('no default mode', [], expected_error=SystemExit)
    invoke('write lacks every identity', ['--mode', 'sideworld', '--write'], expected_error=SystemExit)
    for option in ('--port', '--expected-mac', '--board'):
        stripped = write[:]; offset = stripped.index(option); del stripped[offset:offset+2]
        invoke('missing ' + option, stripped, expected_error=SystemExit)
    invalid_mac = write[:]; invalid_mac[invalid_mac.index('--expected-mac') + 1] = 'not-a-mac'
    invoke('malformed MAC', invalid_mac, expected_error=SystemExit)
    invoke('unpinned esptool', write, version='5.0.0', expected_error=ValueError)
    invoke('unexpected chip MAC', write, returned_mac='02:00:00:00:00:02', expected_calls=1, expected_error=ValueError)
    invoke('ROM/chip read rejected', write, read_error=True, expected_calls=1, expected_error=subprocess.CalledProcessError)
    invoke('typed confirmation declined', write, answer='no', expected=1, expected_calls=1)
    calls = invoke('fully explicit intended write is intercepted', write, answer='FLASH ' + MAC, expected_calls=2)
    command = calls[-1]['command']
    assert command[command.index('--chip') + 1] == 'esp32'
    assert command[command.index('--flash_freq') + 1] == '40m'
    assert command[command.index('--flash_mode') + 1] == 'dio'
    assert command[command.index('--flash_size') + 1] == '4MB'
    expected_tail = []
    for offset, name in helper.OFFSETS:
        expected_tail.extend([hex(offset), str(extracted / 'modes/sideworld' / name)])
    assert command[-8:] == expected_tail and all('erase' not in argument for argument in command)

    manifest_path = extracted / 'package-manifest.json'
    def change_manifest(edit):
        manifest = json.loads(original_manifest); edit(manifest)
        manifest_path.write_text(json.dumps(manifest))
    def restore_manifest(): manifest_path.write_bytes(original_manifest)
    image_path = extracted / 'modes/sideworld/firmware.bin'; original_image = image_path.read_bytes()
    change_manifest(lambda item: item['files'].pop('modes/sideworld/firmware.bin'))
    invoke('omitted image cannot skip hashing', write, expected_error=ValueError)
    restore_manifest()
    extra = extracted / 'UNLISTED.txt'; extra.write_text('not bound')
    invoke('extra unlisted file rejected', write, expected_error=ValueError); extra.unlink()
    nested_manifest = extracted / 'modes/sideworld/package-manifest.json'; nested_manifest.write_text('{}')
    invoke('nested manifest is not exempt from inventory', write, expected_error=ValueError); nested_manifest.unlink()
    link = extracted / 'linked-image'; link.symlink_to(image_path)
    invoke('symbolic link rejected', write, expected_error=ValueError); link.unlink()
    corrupted = bytearray(original_image); corrupted[72] ^= 1
    image_path.write_bytes(corrupted)
    invoke('changed image rejected before any device inspection', write, expected_error=ValueError)
    change_manifest(lambda item: item['files']['modes/sideworld/firmware.bin'].update(sha256=helper.sha(image_path)))
    invoke('manifest alone cannot rebind produced image', write, expected_error=ValueError)
    image_path.write_bytes(original_image); restore_manifest()
    invoke('image changed during confirmation is rechecked', write, answer='FLASH ' + MAC, expected_calls=1,
           expected_error=ValueError, confirm_mutation=lambda: image_path.write_bytes(corrupted))
    image_path.write_bytes(original_image)
    receipt_path = extracted / 'modes/sideworld/build-receipt.json'; original_receipt = receipt_path.read_bytes()
    receipt = json.loads(original_receipt); receipt['outputs']['firmware.bin'] = '0' * 64
    receipt_path.write_text(json.dumps(receipt))
    change_manifest(lambda item: item['files']['modes/sideworld/build-receipt.json'].update(
        sha256=helper.sha(receipt_path), bytes=receipt_path.stat().st_size))
    invoke('receipt cannot be rebound without SOURCE', write, expected_error=ValueError)
    receipt_path.write_bytes(original_receipt); restore_manifest()
    layout_path = extracted / 'modes/sideworld/flash-layout.json'; original_layout = layout_path.read_bytes()
    layout = json.loads(original_layout); layout['images'][3]['offset'] = '0x20000'
    layout_path.write_text(json.dumps(layout))
    change_manifest(lambda item: item['files']['modes/sideworld/flash-layout.json'].update(
        sha256=helper.sha(layout_path), bytes=layout_path.stat().st_size))
    invoke('changed flash offset rejected', write, expected_error=ValueError)
    layout_path.write_bytes(original_layout); restore_manifest()
    source_path = extracted / 'SOURCE.json'; original_source = source_path.read_bytes()
    ota_path = extracted / 'modes/sideworld/boot_app0.bin'; original_ota = ota_path.read_bytes()
    ota_path.write_bytes(b'\x00' * 8192)
    source = json.loads(original_source); source['extra_artifacts']['framework_boot_app0']['sha256'] = helper.sha(ota_path)
    source_path.write_text(json.dumps(source))
    def fake_ota_bindings(item):
        item['files']['modes/sideworld/boot_app0.bin']['sha256'] = helper.sha(ota_path)
        item['files']['SOURCE.json'].update(sha256=helper.sha(source_path), bytes=source_path.stat().st_size)
        item['source']['source_file_sha256'] = helper.sha(source_path)
    change_manifest(fake_ota_bindings)
    invoke('coherent wrong OTA data rejected by pinned digest', write, expected_error=ValueError)
    ota_path.write_bytes(original_ota); source_path.write_bytes(original_source); restore_manifest()
    result = {'format': 1, 'status': 'PASS', 'checks': len(checks), 'cases': checks,
              'helper_sha256': helper.sha(ROOT / 'distribution/flash_verified.py'),
              'test_sha256': helper.sha(Path(__file__)), 'fixture_archive_sha256': helper.sha(archive),
              'scope': 'Repository helper; all subprocess/input/version boundaries injected; fresh package fixture only',
              'real_subprocess_calls': 0, 'serial_access': False, 'physical_operations': []}
    path = ROOT / 'build/package-verification/flash-guard.json'; path.write_text(json.dumps(result, indent=2) + '\n')
    shutil.rmtree(work)  # Keep the receipt; successful disposable fixtures need no archive-sized duplicate.
    print(json.dumps({'status': 'PASS', 'checks': len(checks), 'helper_sha256': result['helper_sha256'], 'receipt': str(path)}))


if __name__ == '__main__': main()
