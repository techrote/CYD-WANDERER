# Crystal Run 019 · physical COM9 A/B

App-only write at 0x10000 verified byte-for-byte. Protected ranges below app matched the prior image. 018 and 017 rollback binaries were retained. Test used the exact [019 source](https://github.com/techrote/CYD-WANDERER/commit/a520dca4b557bf50dd44d850d75056fd7c9d475e).

| Stationary view | Full frames/s | Alternate fields/s | Interlace updates per row/s |
|---|---:|---:|---:|
| A, spawn | 7.31 | 11.66 | 5.83 |
| H, angled crystals | 6.89 | 11.14 | 5.57 |

Matched camera, 64-cell draw range, hybrid geometry, Gouraud detail, 40 MHz LCD, HUD on, unpaused. Two short windows per mode per view; no mode failures or touch queue drops in these short stationary windows. See [all eight samples](samples.json). Projection took roughly 108–115 ms full vs 58–63 ms per field; DMA wait increased from about 1.2 to 4.8–5.1 ms with the extra windows. Fields are not full frames; consecutive fields can represent different camera times. No scan sync, moving performance, input-to-photon or tear reduction claim. Left at spawn with interlace enabled, serial closed. Visual handoff: test same quick turn past a bright crystal edge with uppercase I toggling the path.

019 correction: the prior 018 attempt rejected gapped rows through the stream writer. 019 used the rectangle writer with no field failures in this sample. The old 018 failure is not a comparative FPS result.
