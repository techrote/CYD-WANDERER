"""Pinned optional research build identity and linked resource receipt."""
Import('env')
from pathlib import Path
import json
import hashlib
import platform
import subprocess
import sys
import time
from platformio.package.manager.tool import ToolPackageManager

root = Path(env.subst('$PROJECT_DIR'))
sys.path.insert(0, str(root / 'tools'))
from cavern_identity import inputs, fingerprint, git, digest
from cavern_resources import inspect_cavern

initial = inputs()
identity = fingerprint(initial)
out = Path(env.subst('$BUILD_DIR'))
out.mkdir(parents=True, exist_ok=True)
header = out / 'cavern_build_identity.hpp'
contents = '#pragma once\n#define CAVERN_SOURCE_SHA256 "' + identity + '"\n'
if not header.exists() or header.read_text() != contents:
    header.write_text(contents)
env.Append(CPPPATH=[str(out)])


def completed(source, target, env):
    if inputs() != initial:
        raise RuntimeError('Research source changed during compilation')
    binary = out / 'firmware.bin'
    if identity.encode() not in binary.read_bytes():
        raise RuntimeError('Linked cave firmware lost its full source fingerprint')
    resources = out / 'resources.json'
    target_env = env.subst('$PIOENV')
    def define_names():
        values = env.get('CPPDEFINES', [])
        return {str(value[0]) if isinstance(value, (tuple, list)) else str(value).split('=')[0]
                for value in values}
    definitions = define_names()
    crystal = 'CAVERN_CRYSTAL_RUN' in definitions
    longwood = crystal or 'CAVERN_NIGHTWOOD_LONG' in definitions
    nightwood = crystal or 'CAVERN_NIGHT_FOREST' in definitions
    shape_lab = crystal or 'CAVERN_SHAPE_LAB' in definitions
    native_default = 'CAVERN_LAB_NATIVE_DEFAULT' in definitions
    lab_mesh = 'CAVERN_SURFACE_MESH' in definitions
    wire_palette = 'CAVERN_WIRE_PALETTE' in definitions
    if sum(name in definitions for name in ('CAVERN_SURFACE_MESH', 'CAVERN_WIRE_PALETTE', 'CAVERN_EMPTY_BRICKS')) > 1:
        raise RuntimeError('Lab backends must remain isolated target images')
    resources.write_text(json.dumps(inspect_cavern(out / 'firmware.elf',
        longwood=longwood, nightwood=nightwood, shape_lab=shape_lab,
        native_default=native_default, lab_mesh=lab_mesh, wire_palette=wire_palette), indent=2) + '\n')
    outputs = [p for p in out.iterdir() if p.is_file() and p.suffix in ('.bin', '.elf', '.map')]
    outputs.append(resources)
    compiler = env.WhereIs(env.subst('$CXX')) or env.subst('$CXX')
    resolved_packages = {}
    platform_owner = env.PioPlatform()
    for name in ('framework-arduinoespressif32', 'toolchain-xtensa-esp32', 'tool-esptoolpy', 'tool-scons'):
        package_dir = (ToolPackageManager().get_package(name).path if name == 'tool-scons'
                       else platform_owner.get_package_dir(name))
        manifest = Path(package_dir) / 'package.json'
        value = json.loads(manifest.read_text())
        resolved_packages[name] = {'version': value['version'], 'manifest_sha256': digest(manifest)}
    platform_manifest = Path(platform_owner.get_dir()) / 'platform.json'
    resolved_packages['espressif32'] = {'version': json.loads(platform_manifest.read_text())['version'],
                                       'manifest_sha256': digest(platform_manifest)}
    build_environment = {
        'environment': target_env,
        'declared_build_flags': env.GetProjectOption('build_flags'),
        'expanded_definitions': sorted(str(value) for value in env.get('CPPDEFINES', [])),
        'ccflags': list(map(str, env.get('CCFLAGS', []))),
        'cxxflags': list(map(str, env.get('CXXFLAGS', []))),
        'linkflags': list(map(str, env.get('LINKFLAGS', []))),
        'source_filter': env.GetProjectOption('build_src_filter'),
    }
    receipt = {
        'format': 1, 'target': 'cavern-research-firmware',
        'commit': git('rev-parse', 'HEAD'), 'tree': git('rev-parse', 'HEAD^{tree}'),
        'dirty': bool(git('status', '--porcelain', '--', '.')),
        'source_sha256': identity, 'inputs': initial,
        'outputs': {p.name: digest(p) for p in outputs},
        'compiler': subprocess.check_output([compiler, '--version'], text=True).splitlines()[0],
        'resolved_packages': resolved_packages,
        'build_environment': build_environment,
        'build_environment_sha256': hashlib.sha256(json.dumps(build_environment, sort_keys=True).encode()).hexdigest(),
        'environment': env.subst('$PIOENV'), 'host': platform.platform(),
        'utc': time.strftime('%Y-%m-%dT%H:%M:%SZ', time.gmtime()),
        'qualification': {
            'cpu_hz': 240000000, 'lcd_spi_hz': 40000000, 'flash_bytes': 4194304,
            'psram_required': False, 'physical_operations': [],
            'physical_acceptance': 'NOT RUN', 'scope': 'Compiled/linked separate experimental image only',
        },
    }
    (out / 'build-receipt.json').write_text(json.dumps(receipt, indent=2) + '\n')
    print('Source-bound optional cave research image: ' + str(binary))


env.AddPostAction('$BUILD_DIR/' + '$' + '{PROGNAME}.bin', completed)
