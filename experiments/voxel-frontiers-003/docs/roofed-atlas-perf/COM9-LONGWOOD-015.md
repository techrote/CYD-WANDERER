# COM9 Longwood · 48 / 64 / 96 physical range benchmark

12 December 2026, around 00:05 UTC. Exact [source 377e5bfb](https://github.com/techrote/CYD-WANDERER/commit/377e5bfb54afb45b7f88c7624c30e659aa2f7361), tree `65a89960015b4367c50c7c26778441490f489c07`. App `8d52036161a11da8c571f28856fb911c797de7dc309dbde12ff3f9ae7ef972b8`, 461,504 B, app-only flash at 0x10000; full app readback and the unchanged pre-app region verified. Exact 014 rollback preserved, no other boards. Runtime reported 110,580 bytes for largest internal heap block after boot.

Paused-menu, matched camera, cached Gouraud, 4-row bands, dual-core, scanlines off, reworked forest textures, 40 MHz. Two ABBA pairs per view with 48 as shared control. All 16 windows valid; 15/15/15 completed frames per window for view A and 16/16/16 for B, no drops.

| View | Ray steps 48 / 64 / 96 | Approximate observed FPS 48 / 64 / 96 |
|---|---:|---:|
| A long trail | 232,115 / 234,576 / 236,891 | 6.74 / 6.70 / 6.69 |
| B dense stand | 202,838 / 202,838 / 202,838 | 7.10 / 7.10 / 7.10 |

No meaningful measured penalty from longer range in these two short tests. Different total elapsed times and one-frame sampling granularity matter at this cadence; do not promote a faster-than-baseline claim. Projection probes remained within roughly 1 ms of their neighbors. This is not active-play or panel motion qualification. Returned range to 48, placed the player at F, confirmed resumed simulation and closed serial. [Controls and previews](NIGHTWOOD-015.md).

```json
{
  "windows": [
    {
      "view": "A",
      "pair": 64,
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
      "elapsed": 2.227472400001716,
      "frames": 15,
      "fps": 6.734090173233323,
      "ray_steps": 232115,
      "projection_us": 98167,
      "last_interval_us": 138975,
      "dma_wait_us": 1605,
      "input_drops": 0
    },
    {
      "view": "A",
      "pair": 64,
      "distance": 64,
      "pose": [
        3.5,
        1,
        16.5,
        1.5708,
        0.03,
        0
      ],
      "matched": true,
      "elapsed": 2.2393153000011807,
      "frames": 15,
      "fps": 6.6984760922198365,
      "ray_steps": 234576,
      "projection_us": 98158,
      "last_interval_us": 139040,
      "dma_wait_us": 1581,
      "input_drops": 0
    },
    {
      "view": "A",
      "pair": 64,
      "distance": 64,
      "pose": [
        3.5,
        1,
        16.5,
        1.5708,
        0.03,
        0
      ],
      "matched": true,
      "elapsed": 2.23900020000292,
      "frames": 15,
      "fps": 6.699418785215133,
      "ray_steps": 234576,
      "projection_us": 97095,
      "last_interval_us": 138040,
      "dma_wait_us": 1583,
      "input_drops": 0
    },
    {
      "view": "A",
      "pair": 64,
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
      "elapsed": 2.2266482999984873,
      "frames": 15,
      "fps": 6.736582512833388,
      "ray_steps": 232115,
      "projection_us": 98157,
      "last_interval_us": 139024,
      "dma_wait_us": 1596,
      "input_drops": 0
    },
    {
      "view": "A",
      "pair": 96,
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
      "elapsed": 2.226627100011683,
      "frames": 15,
      "fps": 6.736646652652928,
      "ray_steps": 232115,
      "projection_us": 98155,
      "last_interval_us": 139024,
      "dma_wait_us": 1597,
      "input_drops": 0
    },
    {
      "view": "A",
      "pair": 96,
      "distance": 96,
      "pose": [
        3.5,
        1,
        16.5,
        1.5708,
        0.03,
        0
      ],
      "matched": true,
      "elapsed": 2.2411942000035197,
      "frames": 15,
      "fps": 6.692860440195876,
      "ray_steps": 236891,
      "projection_us": 97985,
      "last_interval_us": 139004,
      "dma_wait_us": 1583,
      "input_drops": 0
    },
    {
      "view": "A",
      "pair": 96,
      "distance": 96,
      "pose": [
        3.5,
        1,
        16.5,
        1.5708,
        0.03,
        0
      ],
      "matched": true,
      "elapsed": 2.2406784999911906,
      "frames": 15,
      "fps": 6.694400825490571,
      "ray_steps": 236891,
      "projection_us": 97985,
      "last_interval_us": 139004,
      "dma_wait_us": 1583,
      "input_drops": 0
    },
    {
      "view": "A",
      "pair": 96,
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
      "elapsed": 2.2272337999893352,
      "frames": 15,
      "fps": 6.734811585596368,
      "ray_steps": 232115,
      "projection_us": 98155,
      "last_interval_us": 139024,
      "dma_wait_us": 1597,
      "input_drops": 0
    },
    {
      "view": "B",
      "pair": 64,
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
      "elapsed": 2.252250899997307,
      "frames": 16,
      "fps": 7.104004265252655,
      "ray_steps": 202838,
      "projection_us": 91630,
      "last_interval_us": 131013,
      "dma_wait_us": 1602,
      "input_drops": 0
    },
    {
      "view": "B",
      "pair": 64,
      "distance": 64,
      "pose": [
        11.5,
        1,
        16.5,
        0,
        0.1,
        0
      ],
      "matched": true,
      "elapsed": 2.251953600003617,
      "frames": 16,
      "fps": 7.104942126682496,
      "ray_steps": 202838,
      "projection_us": 91635,
      "last_interval_us": 131013,
      "dma_wait_us": 1603,
      "input_drops": 0
    },
    {
      "view": "B",
      "pair": 64,
      "distance": 64,
      "pose": [
        11.5,
        1,
        16.5,
        0,
        0.1,
        0
      ],
      "matched": true,
      "elapsed": 2.2523698000004515,
      "frames": 16,
      "fps": 7.103629253063503,
      "ray_steps": 202838,
      "projection_us": 92487,
      "last_interval_us": 132013,
      "dma_wait_us": 1604,
      "input_drops": 0
    },
    {
      "view": "B",
      "pair": 64,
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
      "elapsed": 2.25333779999346,
      "frames": 16,
      "fps": 7.100577640887415,
      "ray_steps": 202838,
      "projection_us": 92635,
      "last_interval_us": 132013,
      "dma_wait_us": 1602,
      "input_drops": 0
    },
    {
      "view": "B",
      "pair": 96,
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
      "elapsed": 2.2516434999997728,
      "frames": 16,
      "fps": 7.10592063086435,
      "ray_steps": 202838,
      "projection_us": 91630,
      "last_interval_us": 131013,
      "dma_wait_us": 1602,
      "input_drops": 0
    },
    {
      "view": "B",
      "pair": 96,
      "distance": 96,
      "pose": [
        11.5,
        1,
        16.5,
        0,
        0.1,
        0
      ],
      "matched": true,
      "elapsed": 2.252819499990437,
      "frames": 16,
      "fps": 7.102211251308823,
      "ray_steps": 202838,
      "projection_us": 92639,
      "last_interval_us": 132013,
      "dma_wait_us": 1602,
      "input_drops": 0
    },
    {
      "view": "B",
      "pair": 96,
      "distance": 96,
      "pose": [
        11.5,
        1,
        16.5,
        0,
        0.1,
        0
      ],
      "matched": true,
      "elapsed": 2.252716100003454,
      "frames": 16,
      "fps": 7.102537243807806,
      "ray_steps": 202838,
      "projection_us": 91631,
      "last_interval_us": 131013,
      "dma_wait_us": 1602,
      "input_drops": 0
    },
    {
      "view": "B",
      "pair": 96,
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
      "elapsed": 2.251659000001382,
      "frames": 16,
      "fps": 7.105871715028865,
      "ray_steps": 202838,
      "projection_us": 91629,
      "last_interval_us": 131013,
      "dma_wait_us": 1602,
      "input_drops": 0
    }
  ],
  "summary": [
    {
      "view": "A",
      "pair": 64,
      "distance": 48,
      "windows": 2,
      "median_fps": 6.735336343033355
    },
    {
      "view": "A",
      "pair": 64,
      "distance": 64,
      "windows": 2,
      "median_fps": 6.698947438717484
    },
    {
      "view": "A",
      "pair": 96,
      "distance": 48,
      "windows": 2,
      "median_fps": 6.735729119124648
    },
    {
      "view": "A",
      "pair": 96,
      "distance": 96,
      "windows": 2,
      "median_fps": 6.693630632843224
    },
    {
      "view": "B",
      "pair": 64,
      "distance": 48,
      "windows": 2,
      "median_fps": 7.102290953070035
    },
    {
      "view": "B",
      "pair": 64,
      "distance": 64,
      "windows": 2,
      "median_fps": 7.104285689873
    },
    {
      "view": "B",
      "pair": 96,
      "distance": 48,
      "windows": 2,
      "median_fps": 7.105896172946608
    },
    {
      "view": "B",
      "pair": 96,
      "distance": 96,
      "windows": 2,
      "median_fps": 7.1023742475583145
    }
  ]
}
```
