# COM9 native certified-span A/B · 03:45 UTC

**Reject this existing shortcut as a native Crystal Run acceleration**, not a renderer or gameplay rejection. Exact source used: `1e579c617395fd44cb869ee819696d10527cc40b` (scalar app currently in use), Linux host GCC 14.2 O2, no FMA contraction/fast math. Nothing was connected to COM9, flashed, reset, changed or physically timed in this run.

Matched one direct render and one existing certified horizontal span render at each of 336 320×240 strict-native frames. Seven camera views, four geometry modes, 12/32/64/128 ranges, stationary and two interpolated moving samples. Actual banded-frame path, 8-row output strip, 4-row serial projection jobs, same vertex light/reworked texture without cosmetic scanline modulation. 25,804,800 RGB565 output pixels compared exactly. Zero mismatches; gameplay state digest unchanged. There is no substitute renderer or partial-resolution output.

| Geometry | Witnesses | Exact certified samples | Median matched host projection ratio vs direct |
|---|---:|---:|---:|
| Cubes | 84 | 1,529,864 of 6,451,200 (23.7%) | 1.132× |
| Wedges | 84 | 0 | 1.000× |
| Triangles | 84 | 0 | 1.005× |
| Hybrid | 84 | 0 | 0.999× |

The existing certificate only enters the cube path. Even there, certifying the common cell walk plus remaining shading costs more than direct projection on this host; the best expected result for the actual shaped scene from this path is no benefit. Host order alternates ABBA/BAAB at the same sample on one pinned CPU; copy-to-display and LCD not measured. Do not convert these numbers into board FPS, or remove wedges to make the shortcut applicable. No new firmware staged.

**Reproduce**: compile [span-ab.cpp](span-ab.cpp) inside voxel-frontiers against the exact `cavern/cavern.cpp` with `g++ -O2 -std=c++17 -fno-fast-math -ffp-contract=off -DCAVERN_NIGHT_FOREST -DCAVERN_NIGHTWOOD_LONG -DCAVERN_SHAPE_LAB -DCAVERN_CRYSTAL_RUN -DCAVERN_SCALAR_DDA -Icavern -Ivendor/visions/include`; pin one CPU. [Raw CSV](results.csv) retains all matched pairs. Next prioritize an actually shaped fast path or known bound processing, not another cube-only certificate. Keep current app and rollback as-is.
