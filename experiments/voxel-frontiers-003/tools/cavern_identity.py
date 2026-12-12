"""Exact production dependency inventory for the optional cave research image."""
from pathlib import Path
import hashlib
import json
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def inputs():
    paths = [
        ROOT / 'platform/esp32/board.hpp',
        ROOT / 'platform/esp32/resource_descriptor.hpp',
        ROOT / 'platformio.ini',
        ROOT / 'tools/cavern_identity.py',
        ROOT / 'tools/cavern_pio_receipt.py',
        ROOT / 'tools/cavern_resources.py',
        ROOT / 'tools/elf_resources.py',
    ]
    # Independent lab renderers may be separate translation units or included
    # implementation fragments. Both are compiled source and must be bound.
    paths += list((ROOT / 'cavern').glob('*.cpp'))
    paths += list((ROOT / 'cavern').glob('*.hpp'))
    paths += list((ROOT / 'cavern').glob('*.inc'))
    paths += [ROOT / 'common' / name for name in
              ('contracts.hpp', 'input.hpp', 'overlay.hpp', 'progress.hpp', 'resources.hpp')]
    paths += list((ROOT / 'platform/cavern_esp32').glob('*.cpp'))
    paths += list((ROOT / 'platform/cavern_esp32').glob('*.hpp'))
    paths += list((ROOT / 'vendor/visions/include').rglob('*.h'))
    paths += list((ROOT / 'vendor/visions/src').glob('*.cpp'))
    return {str(p.relative_to(ROOT)): digest(p) for p in sorted(set(paths))}


def fingerprint(values):
    return hashlib.sha256(json.dumps(values, sort_keys=True).encode()).hexdigest()


def git(*args):
    return subprocess.check_output(['git', *args], cwd=ROOT, text=True).strip()
