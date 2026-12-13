#!/usr/bin/env python3
"""Inspect the linked Xtensa cave image; never infer ESP32 FPS from host timing."""
from pathlib import Path
import argparse
import json
from elf_resources import inspect_elf


def inspect_cavern(path, *, longwood=False, nightwood=False, shape_lab=False,
                   native_default=False, lab_mesh=False, wire_palette=False, portrait_demo=False, atlas_fast=False, atlas_view180=False, atlas_fullscreen=False):
    result = inspect_elf(path)
    descriptor = result['compiler_sizeof']
    if atlas_fast and (not portrait_demo or lab_mesh or longwood or wire_palette):
        raise ValueError('Fast Atlas arena is dedicated to the portrait target')
    if atlas_fullscreen and (not atlas_fast or not atlas_view180):
        raise ValueError("Expected isolated full-screen Atlas target")
    mode_limit = ((82 * 1024) if atlas_fullscreen else (70 * 1024) if atlas_fast else 98304 if lab_mesh else (32768 if longwood else 28672)) + (1024 if wire_palette else 0)
    if descriptor['mode'] != 3 or descriptor['mode_storage_bytes'] > mode_limit:
        raise ValueError('Expected the separate bounded cave research descriptor')
    if descriptor['engine_bytes'] < descriptor['mode_storage_bytes']:
        raise ValueError('Session cannot be smaller than its owned cave')
    if descriptor['dma_strip_bytes'] != 5120 or descriptor['dma_strip_count'] != 2:
        raise ValueError('Unexpected research display buffer layout')
    steps = 224 if shape_lab else 192 if longwood else 96
    world_samples = 76800 if atlas_fullscreen else 43200 if atlas_view180 else 48000 if portrait_demo else 76800 if native_default else 19200
    result.update({
        'scope': 'Optional separately linked research firmware; physical acceptance NOT RUN',
        'packed_volume_bytes': 12096 if shape_lab else 10752 if longwood else 6144, 'indexed_image_bytes': 19200,
        'render_dimensions': [240, 320] if atlas_fullscreen else [240, 180] if atlas_view180 else [240, 200] if portrait_demo else [320, 240] if native_default else [160, 120],
        'logical_base_raster_dimensions': [160, 120], 'display_dimensions': [320, 240],
        'fresh_default_world_samples': world_samples,
        'native_capability_samples': world_samples if native_default else 'Select only where supported by this source',
        'maximum_steps_per_ray': steps, 'maximum_steps_per_frame': steps * world_samples,
        'projection_service_calls_per_frame': 60 if native_default else 30,
        'maximum_steps_between_projection_services': steps * (320 if atlas_fullscreen else 180 if atlas_view180 else 200 if portrait_demo else 320 if native_default else 160) * 4,
        'storage_admission_limit_bytes': mode_limit,
        'wire_palette_extra_bytes': 1024 if wire_palette else 0,
        'mesh_lab_arena': lab_mesh,
        'atlas_fast_arena': atlas_fast,
        'atlas_fullscreen_arena': atlas_fullscreen,
        'projection_service': 'Acquire and queue every four internal rows; default elapsed-work yield budget with optional every-callback comparison',
        'projection_yield_work_budget_us': 8000,
        'projection_yield_comparison': 'Serial s: delay(1) every callback with current acquisition checks',
        'projection_dispatch': 'Outside the joined projection/display frame; no 8ms input-to-motion guarantee',
        'projection_interval_bound': '8000us observed work plus one four-row chunk; physical wall time unmeasured',
        'save_namespace': None if nightwood or portrait_demo else 'cydcave003', 'save_payload_bytes': 0 if nightwood or portrait_demo else 64, 'save_slot_bytes': 0 if nightwood or portrait_demo else 80,
        'projection_work_bounds_scope': 'Scalar fallback maximum; independent mesh stages have separate counters' if lab_mesh else 'Scalar DDA hard maximum, not executed step count',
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
