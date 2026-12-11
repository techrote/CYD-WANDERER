# COM9 dual-core Roofed Atlas 003 · stationary comparison

11 December 2026, app-only on the already matching COM9 layout. [Firmware and rollback receipt](https://github.com/techrote/CYD-WANDERER/blob/93d0846d775f148673a4d28385e7c91a74704f71/experiments/voxel-frontiers-003/docs/roofed-atlas-perf/BENCH-003.md); application `e39bb13c132706e004208b136a3436f7bbe3035f38f06472728b60d856acdda4`. Automatic reset failed with ROM status 0x13; the owner entered BOOT once. In one connection, matched chip/identity, both layout ranges, and the entire prior app before writing just app0 at 0x10000. Transfer hash and flash MD5 matched; the old exact app was retained. No writes to the table, bootloader, selector, or NVS. COM13/14 untouched.

| Lighting | Projection | Completed FPS | Median sampled projection less service (ms) | Completed frames |
| --- | --- | ---: | ---: | ---: |
| Grid | Serial | 6.178 | 98.356 | 98 |
| Grid | Dual-core | 9.575 | 51.003 | 140 |
| Flat | Serial | 7.327 | 78.531 | 112 |
| Flat | Dual-core | 11.103 | 41.039 | 168 |

ABBA twice, one stationary camp pose and exact same 162,519 ray steps per frame; sparse acquisition policy, display row worker on, serial polled sparsely, two windows per configuration. FPS from completed frame counter deltas over host wall-time, not the inverse of one reported interval. Presentation medians were ~34 ms. Across the run: no reported input drops, cumulative maximum touch acquisition gap 230 ms (not phase-specific and not touch-to-photon), minimum worker stack watermark 2,108 bytes. Raw status capture SHA-256 `e725738ef96ce2915213ca9caa99f7444aeeb18ec749cc6f82af3aa305693f9d` retained privately. 518 completed frame deltas in measured windows; timing samples are not full frame-tail distributions. No moving route or optical evidence; some simulation due ticks were dropped.

Flat+dual clears the 10 FPS floor at this pose but not the 12 FPS target; exact grid+dual is still below 10 FPS. Left COM9 with grid lighting unchanged and dual-core projection enabled for manual feel testing. The dual-core setting is volatile. Next software experiment: compare bounded job-size/partition controls at exact pixels and fixed touch-service accounting; profile joins separately before timing on board. Test HUD cost independently.
