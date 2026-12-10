#!/usr/bin/env python3
"""Check the independent image/ELF binding with a real compiled research pair."""
from pathlib import Path
import argparse
import hashlib
import json
import struct
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from verify_cavern_research import bind_application_elf, linked_resources
from verify_packages import inspect_image, VerificationError


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path, default=Path('.pio/build/cyd-cavern-research'))
    parser.add_argument('--output', type=Path, default=Path('build/cavern-binding-test.json'))
    args = parser.parse_args()
    image = (args.build / 'firmware.bin').read_bytes(); elf = (args.build / 'firmware.elf').read_bytes()
    map_data = (args.build / 'firmware.map').read_bytes()
    inspect_image(image, 'real compiled image'); bind_application_elf(image, elf)
    linked_resources(elf, map_data)
    cases = [('truncated description', image[:100], elf),
             ('wrong description marker', image[:32] + bytes(4) + image[36:], elf),
             ('different but structurally valid ELF', image, elf + b'\0')]
    # Recompute both ESP checksums after altering only its embedded ELF digest.
    # The ordinary image parser must accept this forged pair's image before the
    # independent cross-file binding rejects it.
    forged = bytearray(image); forged[0xb0:0xd0] = bytes(32)
    position, checksum = 24, 0xef
    for _ in range(forged[1]):
        length = struct.unpack_from('<I', forged, position + 4)[0]; position += 8
        for byte in forged[position:position + length]:
            checksum ^= byte
        position += length
    at = ((position + 1 + 15) // 16) * 16 - 1
    forged[at] = checksum; forged[at + 1:] = hashlib.sha256(forged[:at + 1]).digest()
    inspect_image(bytes(forged), 'rechecksummed forged ELF identity')
    cases.append(('valid ESP checksums but wrong ELF identity', bytes(forged), elf))
    rejected = []
    for name, application, executable in cases:
        try:
            bind_application_elf(application, executable)
        except VerificationError:
            rejected.append(name)
        else:
            raise AssertionError('Accepted ' + name)
    result = {'result': 'PASS', 'real_pair': 'PASS', 'rejected': rejected,
              'real_application_sha256': hashlib.sha256(image).hexdigest(),
              'real_elf_sha256': hashlib.sha256(elf).hexdigest(), 'physical_operations': []}
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(result, indent=2))


if __name__ == '__main__':
    main()
