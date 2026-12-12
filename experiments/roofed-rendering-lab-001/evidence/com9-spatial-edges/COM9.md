# COM9 same-frame spatial edges physical comparison

Same installed firmware, stationary H, range 128, 40 MHz LCD, dual-core 4-row coarse work, HUDless, geometry 3, surface 32, Gouraud-like lighting, exact uniform camera and full panel transfers. Sequence spatial → strict native → ordinary 160×120 → spatial; six distinct samples per mode, omit the first; 2.8 s quiet between queries. Compare firmware intervals only, not panel optical or moving FPS.

| Render mode | Traced samples | Projection p50 ms | Last completed interval p50 ms | Firmware presents/s |
|---|---:|---:|---:|---:|
| spatial-edges | 20536 | 137.03 | 151.16 | 6.62 |
| native | 76800 | 327.61 | 342.00 | 2.92 |
| full | 19200 | 90.16 | 101.00 | 9.90 |
| spatial-edges | 20536 | 137.01 | 151.16 | 6.62 |

The spatial reconstruction is about 2.26× strict-native presentation speed here, but considerably slower than the ordinary 160×120 base despite only 1,336 extra rays. The ~47 ms extra projection stage includes current serial edge ranking and re-tracing. This prototype buys some sharper edges; it is not a speed improvement over the unrefined base or a quality match to strict native. All output rows are fresh; no old fields are displayed by this algorithm. Motion and actual touch-to-visible delay remain unmeasured. Existing interval/acquisition counters are not control-latency evidence. To carry this forward, parallelize refinement or cut its selection cost and check motion against ordinary full/base.

COM9 left on this new evaluator in spatial mode. Serial X spatial, O ordinary base, N strict native. App-only byte verification passed, and protected pre-app bytes unchanged. Exact previous 483,328-byte touched span verified SHA-256 `16762ea6cb7373693c60a59c073a598ee9605279da62a22999a17babd5230750`. Other boards and CYD schedules untouched. [Captured samples](com9.json).
