#!/usr/bin/env python3
"""Read actual target constants and static sections from a little-endian ESP32 ELF."""
from __future__ import annotations
import argparse
import hashlib
import json
import struct
from pathlib import Path

FIELDS = ('magic', 'version', 'mode', 'engine_bytes', 'mode_storage_bytes',
          'dma_strip_bytes', 'dma_strip_count', 'worker_stack_bytes',
          'loop_stack_bytes', 'touch_queue_bytes')


def inspect_elf(path):
    data = path.read_bytes()
    if data[:6] != b'\x7fELF\x01\x01':
        raise ValueError('Expected ELF32 little endian')
    header = struct.unpack_from('<16sHHIIIIIHHHHHH', data)
    if header[2] != 94:
        raise ValueError('Expected Xtensa target, not a hosted executable')
    offset, stride, count, names_index = header[6], header[11], header[12], header[13]
    if stride != 40 or offset + stride * count > len(data):
        raise ValueError('Malformed section table')
    raw = [struct.unpack_from('<10I', data, offset + i * stride) for i in range(count)]
    names = data[raw[names_index][4]:raw[names_index][4] + raw[names_index][5]]
    def string_at(table, position):
        end = table.find(b'\0', position)
        if end < 0:
            raise ValueError('Unterminated ELF string')
        return table[position:end].decode('utf-8')
    sections = []
    for section in raw:
        name, kind, flags, address, start, size, link, info, alignment, entry_size = section
        if kind != 8 and start + size > len(data):
            raise ValueError('ELF section extends outside file')
        sections.append(dict(name=string_at(names, name), kind=kind, flags=flags,
                             address=address, offset=start, bytes=size, link=link,
                             entry_size=entry_size))
    descriptor = None
    for section in sections:
        if section['kind'] != 2:
            continue
        strings = sections[section['link']]
        table = data[strings['offset']:strings['offset'] + strings['bytes']]
        if section['entry_size'] != 16:
            raise ValueError('Unexpected ELF symbol entry size')
        for start in range(section['offset'], section['offset'] + section['bytes'], 16):
            name, address, size, info, other, section_index = struct.unpack_from('<IIIBBH', data, start)
            if string_at(table, name) != 'tangent_resource_descriptor':
                continue
            owner = sections[section_index]
            # This pinned ESP-IDF linker gives .flash.rodata the ELF WRITE flag.
            # Its mapped DROM address and section are authoritative here; it
            # is not a .dram0 allocation. Keep the flag visible in the receipt.
            if (size != 4 * len(FIELDS) or owner['name'] != '.flash.rodata' or
                    not 0x3f400000 <= address <= 0x3f800000 - size):
                raise ValueError('Resource descriptor must be the expected size in mapped flash DROM')
            begin = owner['offset'] + address - owner['address']
            values = struct.unpack_from('<' + 'I' * len(FIELDS), data, begin)
            descriptor = dict(zip(FIELDS, values))
            descriptor['elf_section'] = owner['name']
            descriptor['elf_section_flags'] = owner['flags']
            descriptor['address'] = address
            if descriptor['magic'] != 0x54474e31 or descriptor['version'] != 1:
                raise ValueError('Unknown resource descriptor schema')
    if descriptor is None:
        raise ValueError('Linked firmware lacks the resource descriptor')
    sizes = {s['name']: s['bytes'] for s in sections if s['flags'] & 2}
    static_dram = sum(sizes.get(name, 0) for name in ('.dram0.data', '.dram0.bss', '.noinit'))
    dma = descriptor['dma_strip_bytes'] * descriptor['dma_strip_count']
    return {
        'format': 1, 'elf_sha256': hashlib.sha256(data).hexdigest(),
        'target': 'classic ESP32 / Xtensa ELF32', 'compiler_sizeof': descriptor,
        'static_dram_bytes': static_dram,
        'iram_sections_bytes': sum(size for name, size in sizes.items() if name.startswith('.iram')),
        'startup_game_allocations_bytes': descriptor['engine_bytes'] + dma,
        'explicit_game_dma_and_task_stack_payload_bytes': descriptor['engine_bytes'] + dma +
            descriptor['worker_stack_bytes'] + descriptor['loop_stack_bytes'],
        'allocated_sections': sizes,
        'runtime_heap': 'NOT MEASURED: static linker data is not runtime free/minimum heap',
        'additional_runtime_costs': [
            'RTOS task control blocks and worker semaphore',
            'Arduino/ESP-IDF and peripheral driver allocations',
            'LovyanGFX SPI DMA descriptors and driver state',
            'allocator alignment/metadata and maximum simultaneous temporary storage',
        ],
        'physical_operations': [],
    }


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('elf', type=Path)
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    result = json.dumps(inspect_elf(args.elf), indent=2) + '\n'
    if args.output:
        args.output.write_text(result)
    else:
        print(result, end='')
