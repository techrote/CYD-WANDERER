# COM9 Roofed per-ray 002: same-board comparison

The prior app was confirmed by ROM app MD5 before installing the official Crystal combined arm. No prior flash bytes were saved. The new app's bytes and the bootloader, partition table and app bootstrap were verified after write. COM9 only; no other board touched. Source ef91b4449745d3366a6ba6ab213474d2aff6b970, app SHA-256 11e736b47c9c00040e4bda6edb543f69aa8d9ab232d147c8007de51aa20853d8, official package 16627084244. Earlier measured control was spatial deeda4dfc1128375f54cd3eeb4fc8006f0f54a9b, strict native selected where indicated, exact readback app a43d81f5…. There was no fresh A/B/A; each paired control window was measured earlier on this same board and its exact binary was still resident. This is live Crystal Run rendering, not streaming.

Median of 10 distinct completed-frame intervals per listed arm/pose after warmup, with same camera, 40 MHz LCD SPI, geometry, surface, worker state and ray work checked in matched cases. FPS is the inverse of the median telemetry interval, not optical cadence; queried counter FPS includes status logging and is retained separately in CSV. Portrait uses a 240×160 active scene plus the original controls. The branch exactness campaign was in software; unchanged ray-step counts on the hardware tests do not establish screen-pixel identity. No physical gesture or lighting sensors were used. No UI changes were made.

| Mode and pose | Prior FPS | Combined FPS | Prior→combined frame (ms) | Combined frame p95 (ms) | Combined ray samples | Projection change |
|---|---:|---:|---:|---:|---:|---:|---:|
| H128-native | 2.94 | 2.08 | 340.00 → 480.47 | 481.94 | 76800 | 43.23% |
| A64-native | 3.13 | 2.56 | 319.99 → 391.00 | 393.01 | 76800 | 23.29% |
| H128-full-landscape | 9.90 | 5.26 | 101.00 → 190.01 | 191.01 | 19200 | 98.64% |
| H128-portrait-native | 4.57 | 4.52 | 219.01 → 221.01 | 221.04 | 38400 | 0.44% |
| A64-portrait-native | — | 4.65 | — → 215.02 | 216.11 | 38400 | —% |
| A64-portrait-edge | — | 9.35 | — → 107.00 | 108.00 | 6664 | —% |

The source record is [Roofed per-ray continuation](https://github.com/techrote/CYD-WANDERER/blob/4e9f6e9292978684fa59b8384706699faefec4f3/experiments/roofed-rendering-lab-002/CONTINUATION-RESULTS.md). No production promotion is implied.
