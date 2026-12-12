# Crystal Run 020 · COM9 raster comparison

Verified app-only write and exact readback; pre-app flash ranges untouched. Firmware SHA-256 `dc185272e3ac905e9d9248ba1f8ccfdadd13225c8a75f9400cf1361b98d0e1a9` from da4b0cc0b76b6e8b45a516687800d9c254aad080. See [sweep data](samples.json). Short stationary H pose, hybrid geometry, 64-cell range, weathered lights and HUD held constant.

| Mode | 40 MHz | 80 MHz | Per-pixel fresh updates at 80 MHz |
|---|---:|---:|---:|
| Full | 6.85 | 6.89 | 6.89 |
| Noise | 11.64 | 11.77 | 5.89 |
| Clean half-height | 10.37 | 11.40 | 11.40 |
| Row interlace | 10.74 | 11.56 | 5.78 |

Rates are completed presents per second (fields for interlace). Three patterns at each clock had zero readback mismatches; median pure GRAM writes 36.35→20.97 ms, but much of the live transfer already overlaps projection. Conversion ~3.4–3.8 ms. Native 320×240 passed the host strip test, but on board the long projection filled the queue (31 high-water, 17 dropped events before the safety pause), so no valid steady native FPS. No drop in the short completed A/B windows. No claims about moving FPS, optical artifacts or input-to-photon. Returned to 40 MHz at spawn with noise selected; serial released.
