#!/usr/bin/env python3
"""Inspect the linked Xtensa cave image; never infer ESP32 FPS from host timing."""
from pathlib import Path
import argparse
import json
from elf_resources import inspect_elf


def inspect_cavern(path):
    result = inspect_elf(path)
    descriptor = result['compiler_sizeof']
    if descriptor['mode'] != 3 or descriptor['mode_storage_bytes'] > 28672:
        raise ValueError('Expected the separate bounded cave research descriptor')
    if descriptor['engine_bytes'] < descriptor['mode_storage_bytes']:
        raise ValueError('Session cannot be smaller than its owned cave')
    if descriptor['dma_strip_bytes'] != 5120 or descriptor['dma_strip_count'] != 2:
        raise ValueError('Unexpected research display buffer layout')
    result.update({
        'scope': 'Optional separately linked research firmware; physical acceptance NOT RUN',
        'packed_volume_bytes': 6144, 'indexed_image_bytes': 19200,
        'render_dimensions': [160, 120], 'display_dimensions': [320, 240],
        'maximum_steps_per_ray': 96, 'maximum_steps_per_frame': 1843200,
        'projection_service_calls_per_frame': 30,
        'maximum_steps_between_projection_services': 61440,
        'projection_service': 'Acquire and queue only; one delay(1) per four internal rows',
        'save_namespace': 'cydcave003', 'save_payload_bytes': 64, 'save_slot_bytes': 80,
        'physical_frame_rate': 'NOT MEASURED',
        'physical_input_gap': 'NOT MEASURED',
        'physical_power_loss_recovery': 'NOT RUN',
    })
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('elf', type=Path)
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    data = json.dumps(inspect_cavern(args.elf), indent=2) + '\n'
    if args.output:
        args.output.write_text(data)
    else:
        print(data, end='')
