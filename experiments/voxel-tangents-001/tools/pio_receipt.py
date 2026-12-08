"""PlatformIO post-build receipt. Contains no serial or hardware operations."""
Import('env')
import json
import subprocess
import sys
from pathlib import Path

root = Path(env.subst('$PROJECT_DIR'))
sys.path.insert(0, str(root / 'tools'))
from build import source_inputs, receipt
from elf_resources import inspect_elf

initial = source_inputs('firmware')


def completed(source, target, env):
    out = Path(env.subst('$BUILD_DIR'))
    compiler = env.WhereIs(env.subst('$CXX')) or env.subst('$CXX')
    version = subprocess.check_output([compiler, '--version'], text=True).splitlines()[0]
    resource_path = out / 'resources.json'
    resource_path.write_text(json.dumps(inspect_elf(out / 'firmware.elf'), indent=2) + '\n')
    outputs = [p for p in out.iterdir() if p.is_file() and p.suffix in ('.bin', '.elf', '.map')]
    outputs.append(resource_path)
    metadata = {
        'environment': env.subst('$PIOENV'),
        'board': env.subst('$BOARD'),
        'cpu_hz': 240000000, 'lcd_spi_hz': 40000000,
        'flash_bytes': 4 * 1024 * 1024, 'psram_required': False,
        'scope': 'Compile/link/image and target sizeof only; no physical board acceptance',
    }
    receipt('firmware', out, initial, outputs, version, metadata)
    print('Exact-source firmware receipt: ' + str(out / 'build-receipt.json'))


env.AddPostAction('$BUILD_DIR/${PROGNAME}.bin', completed)
