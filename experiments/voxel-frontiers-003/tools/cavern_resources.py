#!/usr/bin/env python3
"""Inspect the linked Xtensa cave image; never infer ESP32 FPS from host timing."""
from pathlib import Path
import argparse
import json
from elf_resources import inspect_elf


def inspect_cavern(path, *, longwood=False, nightwood=False, shape_lab=False):
    result = inspect_elf(path)
    descriptor = result['compiler_sizeof']
    if descriptor['mode'] != 3 or descriptor['mode_storage_bytes'] > (32768 if longwood else 28672):
        raise ValueError('Expected the separate bounded cave research descriptor')
    if descriptor['engine_bytes'] < descriptor['mode_storage_bytes']:
        raise ValueError('Session cannot be smaller than its owned cave')
    if descriptor['dma_strip_bytes'] != 5120 or descriptor['dma_strip_count'] != 2:
        raise ValueError('Unexpected research display buffer layout')
    steps = 224 if shape_lab else 192 if longwood else 96
    result.update({
        'scope': 'Optional separately linked research firmware; physical acceptance NOT RUN',
        'packed_volume_bytes': 12096 if shape_lab else 10752 if longwood else 6144, 'indexed_image_bytes': 19200,
        'render_dimensions': [160, 120], 'display_dimensions': [320, 240],
        'maximum_steps_per_ray': steps, 'maximum_steps_per_frame': steps * 160 * 120,
        'projection_service_calls_per_frame': 30,
        'maximum_steps_between_projection_services': steps * 160 * 4,
        'projection_service': 'Acquire and queue every four internal rows; default elapsed-work yield budget with optional every-callback comparison',
        'projection_yield_work_budget_us': 8000,
        'projection_yield_comparison': 'Serial s: delay(1) every callback with current acquisition checks',
        'projection_dispatch': 'Outside the joined projection/display frame; no 8ms input-to-motion guarantee',
        'projection_interval_bound': '8000us observed work plus one four-row chunk; physical wall time unmeasured',
        'save_namespace': None if nightwood else 'cydcave003', 'save_payload_bytes': 0 if nightwood else 64, 'save_slot_bytes': 0 if nightwood else 80,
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
