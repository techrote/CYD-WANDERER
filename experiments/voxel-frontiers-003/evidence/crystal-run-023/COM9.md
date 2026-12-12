# Crystal Run 023 · COM9 physical mode checks

[Exact source](https://github.com/techrote/CYD-WANDERER/commit/5f83fdabb79e1142f156914df3a00e0077501f34) · app SHA-256 `a02114f434c0633997f4d128970c7a819d7012ba57fdff1765c734e5fb373e56`. ROM no-reset entry; exact current 022 app and pre-app layout checked first. Saved the touched flash span (475,136 bytes) and retained exact 022 app SHA-256 `009aedac58fc082bc13806308b11c03149073fbabcee97f9bc25fc177307a907`. Wrote only app at 0x10000. 474,368 bytes read back identically; all bytes below the app unchanged. No esptool reset attempted while COM9 was locked; automatic boot entry subsequently returned 0x13 and wrote nothing. Successful attempt followed owner BOOT/RESET.

**Host:** four direct independent executable checks passed: field pair/clean recovery (28 pairs), 75% noise retention and convergence, native interruption/fenced dispatch, portrait strip/layout/touch coordinates. At fixed view H, 556 portrait boundary pixels changed by edge refinement agreed exactly with strict native; landscape edge refinement remained 836 exact changes. No optical/camera test.

**COM9:** same H pose, range 64, hybrid, 40 MHz, seven last-present witnesses per row. Report additive stages separately: frequent serial status output inflated some total frame intervals, especially strict native, so these are not untethered play FPS.

| Mode | Traced samples | Ray steps | Median projection | Median LCD buffer conversion |
|---|---:|---:|---:|---:|
| Landscape full | 19200 | 316,394 | 117.31 ms | 4.44 ms |
| Landscape subtle noise | 14400 | 237,402 | 93.34 ms | 4.29 ms |
| Landscape native | 76800 | 1,267,830 | 435.14 ms | 6.46 ms |
| Portrait full | 9600 | 188,265 | 72.41 ms | 11.10 ms |
| Portrait native | 38400 | 755,249 | 260.57 ms | 11.36 ms |
| Portrait half | 4800 | 94,257 | 39.96 ms | 11.12 ms |
| Portrait edges | 6040 | 119,913 | 87.15 ms | 11.07 ms |
| Portrait subtle noise | 7200 | 141,659 | 60.22 ms | 11.07 ms |
| Portrait Auto at rest | 38400 | 755,249 | 261.52 ms | 11.29 ms |

Portrait native traced half the pixels of native landscape, saving ~40% projection time on this view (435.14 → 260.57 ms). The portrait control work was ~11 ms conversion at view H; the previous 022 square portrait reported 28.9 ms with a different panel implementation/layout. Subtle portrait noise projects 7,200 instead of 9,600 samples with no row comb and one-previous-frame maximum retention; visual preference is not a bench result. Zero input-drop counter increments in these stationary windows. Auto presented native at rest. Moving fallback selection is fixed in source, but a physical finger drag and actual touch-to-display behavior were not tested; host tests verified input routing only. Left the board in portrait Auto at spawn, serial closed.
