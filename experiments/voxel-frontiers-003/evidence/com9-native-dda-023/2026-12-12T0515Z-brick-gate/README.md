# COM9 native research · flat brick lookup gate (rejected)

05:15 UTC slot · Host-only matched comparison on exact scalar DDA `1e579c617395fd44cb869ee819696d10527cc40b`. The offline [brick coverage witness](https://github.com/techrote/CYD-WANDERER/commit/22b9cd6abf29d0a20f35a9da5f26880aabe9aa6a) found 4×1×4 horizontal blocks were the useful size. This run replaces a per-cell material test with a conservative full-brick reject when the table says empty; it does not skip DDA events. Host measurement uses a static one-time immutable table for the exact Crystal Run world; it is not safe for general mutable layouts. Table bytes: 3,024. Nothing installed or run on COM9.

All 336 strict 320×240 frames, 25,804,800 RGB565 pixels and direct per-pixel hit tuples matched. RGB565 `ee8bec829a3132cd`, hits `9fbb5e1469b1c30c`, state/services/work/save `8266a6825b4396f0`. One-pixel and exact-hit mutations diverge only in their designated oracle. No change to prepared ray arithmetic, distance cap, tie handling, movement, or save mismatch. No new app binary.

| Window | Mode | Median projection µs | p95 µs |
|---|---|---:|---:|
| a1 | Exact installed path | 6341.8 | 7901.0 |
| b1 | Flat brick gate | 7363.7 | 8904.7 |
| b2 | Flat brick gate | 7509.6 | 8926.4 |
| a2 | Exact installed path | 6583.6 | 7959.9 |

The midpoint of the two medians is about **15% slower** with the gate. Treat this as rejection on the tested host, not ESP32 cycles or device FPS. Adding coarse address/branch work to an already cheap occupancy read did not pay. No alternate codec, resolution reduction, adaptive mode or save repair was bundled. A different candidate should skip multiple proven steps per setup or improve compute elsewhere; do not stage this gate for COM9.

[Patch generator](insert.py) and [1,344 timing witnesses](timing.csv). Run from the `experiments/voxel-frontiers-003` directory of the pinned source, then build this and the original `cavern.cpp` with GCC 14.2.0, C++17 `-O2 -fno-fast-math -ffp-contract=off -fno-access-control`, `-DCAVERN_NIGHT_FOREST=1 -DCAVERN_NIGHTWOOD_LONG=1 -DCAVERN_SHAPE_LAB=1 -DCAVERN_CRYSTAL_RUN=1 -DCAVERN_SCALAR_DDA=1 -Icavern -Ivendor/visions/include` and `cavern/native_dda_witness.cpp`. Verify complete stdout equality and negatives, then compare A-B-B-A with `taskset -c 4 APP bench`.
