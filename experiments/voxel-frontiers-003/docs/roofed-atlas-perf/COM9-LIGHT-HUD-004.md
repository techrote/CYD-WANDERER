# COM9 · vertex light and HUD 004 measurement

[Software and rollback receipt](https://github.com/techrote/CYD-WANDERER/blob/167b9c871d94cd9c99d66d4f921bb2dd9dd456fd/experiments/voxel-frontiers-003/docs/roofed-atlas-perf/BENCH-004.md). App-only flash, verified previous 003 image, compatible identity, partition table and boot-selection bytes. No save or layout write. App transfer and read verification passed.

| Lighting | HUD | Completed FPS | Sampled LCD interval (ms) | Projection less service (ms) | Presentation (ms) |
| --- | --- | ---: | ---: | ---: | ---: |
| Flat | Visible | 10.703 | 83.064 | 41.904 | 33.894 |
| Flat | Hidden | 10.807 | 82.009 | 41.779 | 33.750 |
| Vertex | Visible | 9.426 | 94.991 | 51.347 | 33.918 |
| Vertex | Hidden | 9.480 | 93.996 | 51.232 | 33.760 |

Two HUD ABBA comparisons, 588 completed frame deltas and eight status points per window at identical camp pose and 162,519 ray steps. Dual-core projection and row worker on; sparse service unchanged. First FPS column uses completed counter deltas over measured wall windows. Interval and stage columns use window sample medians, averaged over an equal pair; neither optical scanout nor continuous frame-tail evidence. Raw capture SHA-256 `c17ab5605ebf9324ad623328ed982be8f51eadfda8590ec95b6d94750b0ec004` retained privately. No input drops reported on final status. Serial `u` exercises the firmware's BOOT action, but a physical button and moving touch feel were not observed here.

Hiding HUD saves about one millisecond per sampled interval, without reducing 34 ms full-screen presentation. Vertex mode costs about 9.4 ms of projection against flat at this pose, misses the 10 FPS floor, and remains an optional visual experiment. COM9 left in vertex + dual-core, HUD visible so the owner can test the BOOT toggle. COM13/14 untouched.
