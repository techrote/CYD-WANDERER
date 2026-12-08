# Interleaved host comparison

All seven scenes passed exact Reference/Balanced image and authoritative-state checks on all 128 frames. Isometric Fast also matched Balanced pixels and work on every frame.

Each quality has 120 retained frames after eight warmups. The execution order rotates every frame, giving each quality 40 runs in each position. Rows timing excludes image hashing and parity work. Tick and scene-reset measurements are separate.

These are shared-host computation timings, without LCD transfer, physical input or display pacing. They do not establish board FPS. Original sequential-block evidence is retained; its row timer included hashing, so absolute old/new values differ in scope.

| Scene | Reference p50 ms | Balanced p50 ms | Fast p50 ms | Paired Ref/Bal median ratio |
| --- | ---: | ---: | ---: | ---: |
| AMBER RIFT AIRWAYS | 0.587 | 0.642 | 0.475 | 0.943 |
| CRYSTAL TIDELANDS | 0.395 | 0.452 | 0.356 | 0.907 |
| FOUNDRY SKYLINE | 0.472 | 0.508 | 0.400 | 0.948 |
| PRISM CUT | 2.465 | 0.817 | 0.787 | 2.958 |
| MYCELIAL VAULT | 3.216 | 1.260 | 0.732 | 2.572 |
| RELAY FOUNDRY | 3.065 | 0.982 | 0.922 | 3.097 |
| Relay Mesa | 5.431 | 0.949 | 0.926 | 5.828 |

Isometric Balanced/Fast is an exact algorithm and pixel alias. Its paired ratio is p50 1.034, p95 1.712, p99 2.434; variation between these names is measurement noise, not an algorithmic gain.

Aviator Fast doubles depth sampling steps. Sideworld Fast omits front-face micro-detail shading. Both produce measured pixel differences; their speed differences must not be presented as equal-quality optimization.

The JSON includes p50/p95/p99, extrema, means, mode work counters, construction and timer overhead. The CSVs preserve every timed sample, rotated position, seed, fixed input, tick, image hash and Fast image difference.
