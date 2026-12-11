# COM9 — Roofed Atlas 011 wall texture
2026-12-11 23:25 UTC. App-only flash at 0x10000, verified exact app bytes and unchanged pre-app flash. Precise 009 predecessor authenticated before write, rollback preserved. No changes to other boards. See [source-bound build and visual A/B](STRATA-011.md).
  
Matched fixed-pose sparse ABBA, camera (21.5, 1, 11.5), heading π/2, pitch 0, stationary, 132,606 ray steps, 4-row cached Gouraud dual-core projection, 40 MHz SPI and HUD visible. This compares texture bit 8 against surface mode 0, not against warm/cool 009.

| Sampling windows | Baseline | Texture |
|---|---:|---:|
| Presented FPS (two windows) | 12.128, 12.127 | 11.901, 11.911 |
| Projection samples (ms) | 63.955, 63.951 | 64.863, 64.953 |
| Input drops | 0 | 0 |

About 1 ms added to projection in this pose. Short windows, not moving-route or tail-latency qualification. Texture left enabled and serial closed. Owner still to evaluate tracking while turning and walls at grazing angles. The independent spans prototype was not flashed. Full app SHA-256 and sparse measurements follow.

```json
{
  "port": "COM9",
  "mode": "no_reset",
  "address": 65536,
  "app_bytes": 478208,
  "app_sha256": "a78edd6844799d052617448716b0f200b7bc66aa2ed9e312033ab63e4d78c63e",
  "rollback_sha256": "3377f7d67a330c42de64e291b9d3a80671c8cbba617ada875052847ba0261928",
  "saved_span_bytes": 478208,
  "unchanged_below_app": true,
  "exact_readback": true
}

{
  "samples": [
    {
      "window": "off-a",
      "pose": [
        21.5,
        1.0,
        11.5,
        1.5708,
        0.0,
        0.0,
        132606
      ],
      "matched": true,
      "frames": 27,
      "seconds": 2.2262,
      "fps": 12.128,
      "projection_us": 63955,
      "dma_wait_us": 1115,
      "drops": 0
    },
    {
      "window": "on-a",
      "pose": [
        21.5,
        1.0,
        11.5,
        1.5708,
        0.0,
        0.0,
        132606
      ],
      "matched": true,
      "frames": 26,
      "seconds": 2.1848,
      "fps": 11.901,
      "projection_us": 64863,
      "dma_wait_us": 1138,
      "drops": 0
    },
    {
      "window": "on-b",
      "pose": [
        21.5,
        1.0,
        11.5,
        1.5708,
        0.0,
        0.0,
        132606
      ],
      "matched": true,
      "frames": 26,
      "seconds": 2.1829,
      "fps": 11.911,
      "projection_us": 64953,
      "dma_wait_us": 1138,
      "drops": 0
    },
    {
      "window": "off-b",
      "pose": [
        21.5,
        1.0,
        11.5,
        1.5708,
        0.0,
        0.0,
        132606
      ],
      "matched": true,
      "frames": 27,
      "seconds": 2.2265,
      "fps": 12.127,
      "projection_us": 63951,
      "dma_wait_us": 1116,
      "drops": 0
    }
  ],
  "valid": true
}
```
