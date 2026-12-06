# WANDERER 007 on the COM9 test board

2026-12-06 UTC. The exact 694,928-byte 007 ESP32 app, SHA-256 `7f99bcf883842e57f1452df2d9422bdc623304413bc8fd2d86f0bef998628ec8`, was installed at 0x10000 on COM9 only. Verified board identity and byte-identical partition table before write, read back and hash-verified the prior 005 app as a local rollback, and esptool verified the new flash data. No erase-all or writes to other boards.

Boot reported `ready=true`, `touch_ready=true`, `wander_perf.revision=7`, HUD closed, parallel rows and compute enabled, 16-row strip streaming, damage disabled, cap 30. Touch ready means initialization, not a physical touch test.

## Live travel (not stock benchmark mode)

Sampled status every 3.1 s at 115200 bit/s. Each read resets the normal present interval bucket. Discarded the first bucket and any bucket crossing a scene generation/transfer or a reported HUD/pause change. FPS is count divided by summed intervals. Scene slots are route slot 0 Crystal and slot 1 Basalt; internal renderer presets are 3 and 4, respectively.

| Scene | Accepted FPS range | Worst software present interval | Windows |
| --- | ---: | ---: | ---: |
| Basalt | 12.10–12.50 | 83.369 ms | 6 (229 intervals) |
| Crystal | 9.88–9.94 | 102.743 ms | 2 (60 intervals) |

Two reciprocal live transfer events: Basalt → Crystal 129.204 ms; Crystal → Basalt 103.250 ms. Input and telemetry drop counters stayed zero in these reads; the live simulation dropped-step count rose from 380 at the first accepted sample to 763 at the last. Serial telemetry does not measure optical cadence or physical touch latency, and touches were not controlled or instrumented. This cannot prove that 007 itself lowered FPS relative to 005: the 005 numbers used the stock auto-pilot benchmark, one sim step per frame, not the live travel loop. The 007 speed setting does not impose a frame cap. A later same-app A/B should isolate multiple live simulation steps and the cost of per-step projection from rendering and transport before changing timing behavior. Compare user-observed straight Basalt motion with held steering separately; yaw was unchanged.
