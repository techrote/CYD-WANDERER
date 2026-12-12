# Fast Atlas · 240×200 true native portrait

[App only](firmware-app-only.bin) · [build identity](build-summary.json) · [COM13 flash](COM13-flash.json) · [raw quiet comparison](COM13-abba.json). The exact stock CYD application build writes only app0 at 0x10000; bootloader, partition table and app selection/checkpoint region read back unchanged. Firmware source `6bfc84740c589b664ef7fc380c8b6f92a9cf74b1`. Preserve original commit for rollback; do not treat this as promotion or authorization to flash other boards.

| Same COM13, spawn, 80 MHz LCD | Projection p50 | Whole frame p50 | Firmware frames/s |
|---|---:|---:|---:|
| Original kernel (fast off) | 291.77 ms | 318.00 ms | 3.14 |
| SRAM kernel (fast on) | 176.17 ms | 200.50 ms | 4.99 |

ABBA, six retained frames per arm; first of each window discarded. Same board, binary, pose, scene, display clock, 423,904 ray steps and 48,000 fresh pixels. Four-row projection jobs, two cores, same textures, accent lights, scenery and UI. Projection time 39.6% lower; frame interval 37.0% lower, about 59% more frames per second. Peak observed input queue was one in this idle test, cumulative drops zero. Uncontrolled startup/reporting gap remains in lifetime acquisition stats; this does not certify physical input-to-display latency or moving-scene FPS. The new input queue coalesces identical touch samples without reordering press/release transitions. Host matched pixels/UI and ray step counters across six views including pitch and movement. Dedicated internal session now 68,976 bytes, 187,220 internal heap bytes free in the hardware capture, no PSRAM. App image 497,840 bytes. Serial `f` changes renderer only; fast was restored at the end. The new kernel uses a byte-per-cell working copy and precombined vertex/light lookup, keeping the source voxel state, exact fallback and original visual treatment. No interlace, scale fallback or pre-rendered views.
