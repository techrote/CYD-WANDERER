# COM9 Nightwood 014 · flash and initial range readback

11 December 2026, around 23:54 UTC. Source [ee8dd5eb](https://github.com/techrote/CYD-WANDERER/commit/ee8dd5eb2fd761b46b3f4f698272357c845a6f7d), tree `497e446a73720c72984ccfa53e67102690e64f55`. Exact prior 013 app and retained layout verified before app-only write; full new app readback and unchanged pre-app flash verified. No other boards touched. Firmware does not open the Roofed Atlas progress namespace.

* View A, 48 cells, still camera: 225,862 steps, matches host. One observed 9.75 FPS window, not an A/B.
* Next A/18 window is **invalid**, because camera state/ray population was not fixed. Do not use its FPS, projection or steps for comparison. The tool deliberately stopped. A short diagnostic verified 18 was requested and presented; a different position than A's anchor explained the invalid population. No FPS ranking.
* View B diagnostic: 18 and 48 both presented, both 203,351 steps at the anchor. This is not a timed speed result.
* Returned to view A and 48 cells with serial closed. The paused repeated performance trial has not run. Next: freeze the pose before sampling, hold the UI and worker modes equal, reject any movement, and run matched ABBA for A and B. Label paused-menu timing separately from active play.

See [range controls and host matrix](NIGHTWOOD-014.md).

```text
{
  "port": "COM9",
  "mode": "no_reset",
  "address": 65536,
  "app_bytes": 473504,
  "app_sha256": "b78b2579489a4c85fb40e953c55f2885e5637428ce6aede20be38ea6ee5b68f6",
  "rollback_sha256": "61fdd0ed4ff762e34b96b5dca98fc15555038daff38302a3507b2754f8e8b78d",
  "saved_span_bytes": 482192,
  "unchanged_below_app": true,
  "exact_readback": true
}
{
  "windows": [
    {
      "view": "A",
      "pair": 18,
      "distance": 48,
      "pose": [
        3.5,
        1.0,
        16.5,
        1.5708,
        0.03,
        0.0
      ],
      "matched": true,
      "elapsed": 2.153849700000137,
      "frames": 21,
      "fps": 9.749983947347237,
      "ray_steps": 225862,
      "projection_us": 80690,
      "last_interval_us": 95000,
      "dma_wait_us": 1168,
      "input_drops": 0
    },
    {
      "view": "A",
      "pair": 18,
      "distance": 18,
      "pose": [
        3.5,
        1.0,
        16.5,
        1.5708,
        0.03,
        0.0
      ],
      "matched": false,
      "elapsed": 2.238590799999656,
      "frames": 23,
      "fps": 10.274320791456631,
      "ray_steps": 228188,
      "projection_us": 82463,
      "last_interval_us": 96400,
      "dma_wait_us": 1125,
      "input_drops": 0
    }
  ],
  "summary": [
    {
      "view": "A",
      "pair": 18,
      "distance": 48,
      "windows": 1,
      "median_fps": 9.749983947347237
    }
  ]
}
```
