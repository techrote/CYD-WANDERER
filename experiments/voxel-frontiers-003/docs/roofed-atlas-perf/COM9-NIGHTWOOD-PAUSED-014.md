# COM9 Nightwood · paused 48-vs-18 ABBA

Same app as [verified flash](COM9-NIGHTWOOD-014.md). 11 Dec 2026. Fixed poses with simulation paused and its existing menu overlay visible, 40 MHz, cached Gouraud, 4-row bands, parallel projection and forest textures. No firmware changes. Eight complete windows, matching pose, renderer settings and within-window ray-step count; no reported input drops.

| View | Ray steps 48 → 18 | Median projection 48 → 18 | Observed FPS 48 → 18 |
|---|---:|---:|---:|
| A, long trail | 225,862 → 208,861 (−7.5%) | 92.19 → 91.46 ms | 6.40 → 6.44 |
| B, dense stand | 203,351 → 203,351 | 90.73 → 90.68 ms | 6.48 → 6.48 |

Leave 48 as default: shrinking the view saved less than 1 ms on A and had no practical effect on B. This is a short paused-menu benchmark, not active-play FPS or motion-quality qualification. Next: isolate game-open projection and shading with the HUD held fixed, rather than shortening the trail indiscriminately.

Left COM9 at the trailhead (view A) and 48 cells. Verified the simulation tick counter advancing after unpause, then closed serial.

```json
{
  "windows": [
    {
      "view": "A",
      "pair": 18,
      "distance": 48,
      "pose": [
        3.5,
        1,
        16.5,
        1.5708,
        0.03,
        0
      ],
      "matched": true,
      "elapsed": 2.187118099987856,
      "frames": 14,
      "fps": 6.401117525422031,
      "ray_steps": 225862,
      "projection_us": 92184,
      "last_interval_us": 145004,
      "dma_wait_us": 1386,
      "input_drops": 0
    },
    {
      "view": "A",
      "pair": 18,
      "distance": 18,
      "pose": [
        3.5,
        1,
        16.5,
        1.5708,
        0.03,
        0
      ],
      "matched": true,
      "elapsed": 2.173044100010884,
      "frames": 14,
      "fps": 6.442575187466227,
      "ray_steps": 208861,
      "projection_us": 91453,
      "last_interval_us": 143999,
      "dma_wait_us": 1399,
      "input_drops": 0
    },
    {
      "view": "A",
      "pair": 18,
      "distance": 18,
      "pose": [
        3.5,
        1,
        16.5,
        1.5708,
        0.03,
        0
      ],
      "matched": true,
      "elapsed": 2.1730626999924425,
      "frames": 14,
      "fps": 6.442520043277486,
      "ray_steps": 208861,
      "projection_us": 91460,
      "last_interval_us": 143999,
      "dma_wait_us": 1403,
      "input_drops": 0
    },
    {
      "view": "A",
      "pair": 18,
      "distance": 48,
      "pose": [
        3.5,
        1,
        16.5,
        1.5708,
        0.03,
        0
      ],
      "matched": true,
      "elapsed": 2.1874593000102323,
      "frames": 14,
      "fps": 6.400119078757037,
      "ray_steps": 225862,
      "projection_us": 92191,
      "last_interval_us": 145004,
      "dma_wait_us": 1387,
      "input_drops": 0
    },
    {
      "view": "B",
      "pair": 18,
      "distance": 48,
      "pose": [
        11.5,
        1,
        16.5,
        0,
        0.1,
        0
      ],
      "matched": true,
      "elapsed": 2.158806799998274,
      "frames": 14,
      "fps": 6.485063878810829,
      "ray_steps": 203351,
      "projection_us": 90732,
      "last_interval_us": 143140,
      "dma_wait_us": 1384,
      "input_drops": 0
    },
    {
      "view": "B",
      "pair": 18,
      "distance": 18,
      "pose": [
        11.5,
        1,
        16.5,
        0,
        0.1,
        0
      ],
      "matched": true,
      "elapsed": 2.1595553000079235,
      "frames": 14,
      "fps": 6.482816161247936,
      "ray_steps": 203351,
      "projection_us": 90672,
      "last_interval_us": 143126,
      "dma_wait_us": 1395,
      "input_drops": 0
    },
    {
      "view": "B",
      "pair": 18,
      "distance": 18,
      "pose": [
        11.5,
        1,
        16.5,
        0,
        0.1,
        0
      ],
      "matched": true,
      "elapsed": 2.1588712000084342,
      "frames": 14,
      "fps": 6.484870426705078,
      "ray_steps": 203351,
      "projection_us": 90695,
      "last_interval_us": 143136,
      "dma_wait_us": 1390,
      "input_drops": 0
    },
    {
      "view": "B",
      "pair": 18,
      "distance": 48,
      "pose": [
        11.5,
        1,
        16.5,
        0,
        0.1,
        0
      ],
      "matched": true,
      "elapsed": 2.1588467999972636,
      "frames": 14,
      "fps": 6.484943720887348,
      "ray_steps": 203351,
      "projection_us": 90718,
      "last_interval_us": 143126,
      "dma_wait_us": 1387,
      "input_drops": 0
    }
  ],
  "summary": [
    {
      "view": "A",
      "pair": 18,
      "distance": 48,
      "windows": 2,
      "median_fps": 6.4006183020895335
    },
    {
      "view": "A",
      "pair": 18,
      "distance": 18,
      "windows": 2,
      "median_fps": 6.442547615371856
    },
    {
      "view": "B",
      "pair": 18,
      "distance": 48,
      "windows": 2,
      "median_fps": 6.485003799849089
    },
    {
      "view": "B",
      "pair": 18,
      "distance": 18,
      "windows": 2,
      "median_fps": 6.483843293976507
    }
  ]
}
```
