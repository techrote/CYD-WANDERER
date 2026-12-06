# Amber Rift: side-canyon evaluator

Separate experimental WANDERER build. The pinned VISI0NS base is `8a5cab55e814993361ba0aa3724746eacaa110a4`. Apply [the preserved WANDERER 008 overlay](../wanderer-008/stock-heading-trials.patch) first, then `rift-chasms.patch`. Build with `pio run -e cyd-wanderer-rift-chasms`. Regular `cyd-wanderer` does not enable this terrain pass. The [original COM13 images and hashes](../wanderer-008/com13-preserved/) are the rollback source and are not replaced by this directory.

Use FX #55 (The Amber Rift, Ember palette), WANDERER travel mode, with the HUD closed. Left/right touch steers; touch the centre to reverse. The reference seed is 1464816204.

## Map and scope

Three roughly perpendicular side entrances per bank, with a reconnecting canyon loop and a separate fork on each side. Seeded offsets, bends, widths and erosion change the exact map across seeds. The original river and all cells within eight squares of its centreline are unchanged. The ordinary canyon cross-section is retained: low floor, terraced walls and occasional crystal. Branches curve beyond their initial view rather than opening into a basin. The map still wraps in both axes.

Only terrain generation for #55 changes. The camera, steering, wall slide/stop logic, projection, palettes, LCD transport and scene selection are inherited from 008. The new pass runs once at world creation and uses the existing height/material arrays, not an extra map.

## Evidence

- ESP32 build passed (Espressif32 7.1.3, Arduino-ESP32 dcc1105b, Xtensa GCC 8.4.0). Flash app image size 702,768 bytes. `firmware.bin` is app-only, for the existing compatible 008 partition layout at 0x10000; do not write it as a full flash image.
- Native witness: 64 seeds with six distinct mouths of at least eight traversable cells in width; 3,496–4,191 new traversable cells per seed, all connected to the start. The original river core was unchanged across all 64 and arena use stayed at 101,376 bytes. On the reference seed the actual 008 steering update completed six 90-degree entries with release/heading hold; equivalent stock movements stopped at the wall.
- [Native turn views](turn-comparison.png): stock left, chasms right, north mouth top and south mouth bottom. These are actual renderer captures, not edited mockups. [Top-down height/collision view](layout.png): light ochre is floor below the wall threshold. The opening at an image edge continues on the opposite edge.
- Target build and native qualification do not establish physical FPS or owner visual acceptance. Any on-device results will be recorded separately.

## Reproduce the native witness

With the patched tree, run `prepare-witness.py <path to patched source>` from a writable scratch directory with `witness.cpp` beside it. It creates a host-only copy of the renderer with access to its fields and suppression of the automatic carve so the same binary can compare before/after. It extracts only the source scene registry data for linking. Compile as C++17 with `-DVISIONS_RIFT_SIDE_CHASMS=1`, the engine's include path, and these translation units: `witness.cpp`, `registry-subset.cpp`, `src/population/sine.cpp`, `src/kernels/sine_table.cpp`, `src/app/palette.cpp`. Run the resulting executable, then run `render-previews.py` to produce the two PNGs.


## COM14 hardware smoke test (2026-12-06)

- Physical CYD MAC ending 15:b4, confirmed independently of the port number. The preserved original steering board ending da:40 was not written.
- Wrote the published 702,768-byte app at 0x10000 only. Esptool verified the written hash and rebooted normally. The running board reported voxelworld preset 1 / FX #55 / seed 1464816204, travel active, HUD off and touch ready.
- Four fresh moving telemetry windows: 20.409–20.808 FPS, 150 completed frame intervals in total, zero reported simulation/input/telemetry drops. Position moved along the main canyon with heading held at 0. These are steady straight-travel samples, not a minimum FPS guarantee when turning or exploring side canyons. No touch inputs were injected during this check.
- Raw evidence: [flash log](com14-flash.txt) and [live telemetry](com14-live.jsonl).
