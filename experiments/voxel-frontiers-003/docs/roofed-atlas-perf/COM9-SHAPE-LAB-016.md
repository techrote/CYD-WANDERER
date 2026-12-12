# COM9 · Shape Lab 016 and 128 range

12 December 2026. Exact [source 46797f46](https://github.com/techrote/CYD-WANDERER/commit/46797f46ecf4c11fd196aae080f1c61036bda8c7), tree `958873205b02c27d66faaba7ba29f01b8921a51c`. App SHA-256 `e9816c27956cacd3c50342dfc9ce5f35dec6e008fde8009e82f8ff5a4948a991`, 464,800 B. App-only write/readback verified and pre-app protected region unchanged; exact 015 rollback preserved. No other boards touched. 110,580 bytes largest free internal block observed after boot.

Paused menu, fixed camera, original 40 MHz, reworked forest texture, cached Gouraud, four-row bands, dual-core, scanlines off. Six matched windows at H, 64-cell range, order cube/wedge/triangles/triangles/wedge/cube:

| Geometry | Presented FPS (median) | Projection ms (median) | Shape checks/frame |
|---|---:|---:|---:|
| Cube | 8.01 | 71.93 | 0 |
| Diagonal half-prism | 6.61 | 95.07 | 18,911 |
| Same half-prism, triangulated diagonal quad | 5.80 | 111.97 | 18,911 |

Cube to wedge increases projection ~23 ms for this deliberate near-coverage stress view. Two triangles add another ~17 ms over the same wedge and draw the same surface. This is evidence to use sparse chamfers, or consider a cheaper analytic kernel; it is not a timing result for arbitrary mesh assets.

At A (straight trail, cubes), 48 vs. 128 ABBA: 232,115 vs. 238,020 ray steps; 98.79 vs. 100.78 ms paired projection medians; 6.43 vs. 6.35 FPS. No input drops in these windows. This is paused-menu presentation and not a claim about moving latency. Returned to H at 128 with wedges enabled, verified unpaused ticks and closed serial. Those are audition settings, not a production promotion.

```json
{
  "shapes": [
    {
      "mode": 0,
      "range": 64,
      "matched": true,
      "pose": [
        55.5,
        1,
        15.7,
        -2.2619,
        0.04,
        0
      ],
      "elapsed": 2.2462496000080137,
      "fps": 8.013357019600932,
      "ray_steps": 78145,
      "shape_checks": 0,
      "projection_us": 71872,
      "dma_wait_us": 1318,
      "input_drops": 0
    },
    {
      "mode": 1,
      "range": 64,
      "matched": true,
      "pose": [
        55.5,
        1,
        15.7,
        -2.2619,
        0.04,
        0
      ],
      "elapsed": 2.2708617000025697,
      "fps": 6.605422073912747,
      "ray_steps": 81264,
      "shape_checks": 18911,
      "projection_us": 95083,
      "dma_wait_us": 1321,
      "input_drops": 0
    },
    {
      "mode": 2,
      "range": 64,
      "matched": true,
      "pose": [
        55.5,
        1,
        15.7,
        -2.2619,
        0.04,
        0
      ],
      "elapsed": 2.2430504000076326,
      "fps": 5.79567895574516,
      "ray_steps": 81264,
      "shape_checks": 18911,
      "projection_us": 111941,
      "dma_wait_us": 1203,
      "input_drops": 0
    },
    {
      "mode": 2,
      "range": 64,
      "matched": true,
      "pose": [
        55.5,
        1,
        15.7,
        -2.2619,
        0.04,
        0
      ],
      "elapsed": 2.2379140999983065,
      "fps": 5.808980782600117,
      "ray_steps": 81264,
      "shape_checks": 18911,
      "projection_us": 111994,
      "dma_wait_us": 1319,
      "input_drops": 0
    },
    {
      "mode": 1,
      "range": 64,
      "matched": true,
      "pose": [
        55.5,
        1,
        15.7,
        -2.2619,
        0.04,
        0
      ],
      "elapsed": 2.270693200000096,
      "fps": 6.605912238605975,
      "ray_steps": 81264,
      "shape_checks": 18911,
      "projection_us": 95047,
      "dma_wait_us": 1320,
      "input_drops": 0
    },
    {
      "mode": 0,
      "range": 64,
      "matched": true,
      "pose": [
        55.5,
        1,
        15.7,
        -2.2619,
        0.04,
        0
      ],
      "elapsed": 2.246248299998115,
      "fps": 8.013361657308815,
      "ray_steps": 78145,
      "shape_checks": 0,
      "projection_us": 71985,
      "dma_wait_us": 1328,
      "input_drops": 0
    }
  ],
  "range": {
    "windows": [
      {
        "view": "A",
        "pair": 128,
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
        "elapsed": 2.1700599000032526,
        "frames": 14,
        "fps": 6.451434819831018,
        "ray_steps": 232115,
        "projection_us": 97854,
        "last_interval_us": 144000,
        "dma_wait_us": 1347,
        "input_drops": 0
      },
      {
        "view": "A",
        "pair": 128,
        "distance": 128,
        "pose": [
          3.5,
          1,
          16.5,
          1.5708,
          0.03,
          0
        ],
        "matched": true,
        "elapsed": 2.203972599992994,
        "frames": 14,
        "fps": 6.3521660841176075,
        "ray_steps": 238020,
        "projection_us": 100788,
        "last_interval_us": 146996,
        "dma_wait_us": 1363,
        "input_drops": 0
      },
      {
        "view": "A",
        "pair": 128,
        "distance": 128,
        "pose": [
          3.5,
          1,
          16.5,
          1.5708,
          0.03,
          0
        ],
        "matched": true,
        "elapsed": 2.2042875999904936,
        "frames": 14,
        "fps": 6.351258338549098,
        "ray_steps": 238020,
        "projection_us": 100777,
        "last_interval_us": 146996,
        "dma_wait_us": 1342,
        "input_drops": 0
      },
      {
        "view": "A",
        "pair": 128,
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
        "elapsed": 2.1879526999982772,
        "frames": 14,
        "fps": 6.398675803188535,
        "ray_steps": 232115,
        "projection_us": 99732,
        "last_interval_us": 145996,
        "dma_wait_us": 1348,
        "input_drops": 0
      }
    ],
    "summary": [
      {
        "view": "A",
        "pair": 128,
        "distance": 48,
        "windows": 2,
        "median_fps": 6.425055311509777
      },
      {
        "view": "A",
        "pair": 128,
        "distance": 128,
        "windows": 2,
        "median_fps": 6.351712211333353
      }
    ]
  }
}
```
