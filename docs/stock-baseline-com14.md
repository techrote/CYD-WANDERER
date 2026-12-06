# COM14 stock visuomotor baseline

2026-12-06. [Unmodified VISI0NS source](https://github.com/techrote/CYD-VISI0NS/tree/8a5cab55e814993361ba0aa3724746eacaa110a4), default classic-ESP32 `cyd` environment. Firmware bytes: 684,592, SHA-256 `89e5e80dc44b96419f6d20219c557a038dddaca7f0921822bbab4d3079db7abd`. The clean tracked checkout was sparse, so the upstream metadata script fell back to `source-archive:dirty` because its fingerprint includes OTA files outside the sparse paths. Do not use this as a source-attested distribution bin. No source was edited and the upload verified each of the four regions. COM13 was untouched.

Stock serial commands selected the original RENAISSANCE preset 0 / Tidal palette 2 / default seed 1380273729, HUD off. Two `bench 72` runs at the 40 MHz LCD clock, 8-row strips, cap disabled; the built-in benchmark steps once per presented frame. Both runs reproduced the same software-raster hash `19eca33e600a9bdd` and state hash `1f8113adb9f160c8`. This verifies the data path before transport, not photons or physical touch. The owner is invited to verify the panel directly.

| Configuration | Present-interval median | p95 | Median rate |
| --- | ---: | ---: | ---: |
| Stock window, serial projection | 75943 µs | 76080 µs | 13.17 fps |
| Stock stream, parallel projection | 58995 µs | 59030 µs | 16.95 fps |

The installed application switched to stock preset 1 and back to preset 0 through the existing no-reset selector: 78467 and 88777 µs, respectively. Tracking loops, input arbitration, VRAM/strips, source shaders, and scene internals remain VISI0NS-owned. Performance figures apply to #90 under these conditions, not the LCD's theoretical limit.

## Wanderer scope

Three input zones: hold left/right to steer along an arc; center tap toggles forward/reverse once per press. No player stop or speed adjustment. A valid in-scene exit submits a request to the original selector only after the simulation step; the original release fence and display invalidation remain authoritative. No re-created scenes, render pipeline, external asset loader, HUD or menu required.
