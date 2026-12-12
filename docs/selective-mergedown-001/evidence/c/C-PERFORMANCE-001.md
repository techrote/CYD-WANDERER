# Roofed prepared-ray alternatives: paired performance report

**Isolated research / Draft / HOLD. PHYSICAL NOT RUN.**

The two changes preserve every compared final RGB565 pixel in native witnesses. Both reduce median hosted projection time modestly in this experiment. The 640-byte read-only screen-u table is the preferred next investigation because it avoids the 1,280-byte-per-Projection RAM/stack cost of the horizontal-product cache. This is a memory decision, not a claim that the table is faster than the cache. Neither result establishes a CYD speedup.

## Exact baseline and attribution

Baseline app source is full historical Roofed008 `738985df0dd2dbcb73e22ba2d0d1985ff9c7f600`, tree `29cac65e708a6e7ce023f02482317ab1066135f0`. Final research source is `d3671e89684f48d87207556880b4f725dd112cca`, tree `3cc68fd9aaaba0626a1c18f32beaeb9a4167c161`, [run 48903436658](https://github.com/techrote/CYD-WANDERER/actions/runs/48903436658). It adds research/evidence/workflow files only. Normal source, scenes, original effect art, lighting, input and firmware defaults are untouched.

Each variant separately materializes the same prepared-ray production baseline, compiles reference and changed code into independent namespaces, and applies one generated patch. `columns` precomputes screen-X times camera sine/cosine once per projection. `u-table` replaces only the repeated 160 screen-X expressions with their identical constexpr float table. The second does not include the first. The public per-ray API is not the performance baseline. No coherent-span shortcut, UV approximation, new material mask, lighting variant or quantization change is mixed into either comparison.

Compiler flags are `-O2 -fno-fast-math -ffp-contract=off`, C++17. Both sides use identical work and flags. Each group is adjacent ABBA or BAAB; the average of its two candidate samples is divided by the average of its two baseline samples. Three executables alternate source-object link order. Fixed ordinary-input route replay and camera/alpha snapshots are retained in CSV. Local GCC 14.2 and hosted GCC 13.3 are separate observations; their absolute timings must not be pooled or interpreted as target cycles.

## Pose and output coverage

Every replica checks 203 deterministic poses across three complete routes, room restoration/import, forward wall approach, yaw/pitch sweep and modal states. There are 817 independent full-frame comparisons, 62,745,600 final RGB565 pixels per replica, across original grid, uncached Gouraud, cached Gouraud and the two existing optional surface effects. Ray counts, maximum ray steps and save/state boundaries also agree. Selected real host-thread splits preserve output. Equivalent frame identity is `3452486697223936460` in all replicas and both experiments.

The corrected timing cohort contains 58 poses, each with HUD on and HUD off, eight paired repetitions and three executable replicas: 2,784 paired groups and 5,568 individual samples per side. Timing uses the existing cached Gouraud style. The named cases are explicitly included, not inferred from the correctness set:

| Requested case | Timed recorded pose IDs | HUD |
|---|---|---|
| Camp | 0, 65, 125 | On and off |
| Close blue wall | 21; first-hit material 1, wall axis and distance below 1.5 checked | On and off |
| Grazing angle | 3; conservative axis/direction predicate | On and off |
| Long view | 1; center-ray distance above 12 | On and off |
| Ladder / connector | 5 | On and off |
| Restoring a room | 14, 24, 34, 73, 87, 103, 136, 145, 155 | On and off |
| Restored room import | 15, 25, 35, 74, 88, 104, 137, 146, 156 | On and off |
| Moving turn / wall turn | 184 / 183 | On and off |

Additional stratified route and yaw/pitch samples remain included. Raw poses record position, feet height, heading, pitch, speed, interpolation alpha, restoration state and center-hit properties. These are generated native recordings, not physical owner traces. Their identity and all timed HUD states were rejoined from raw CSV. Each trial retains equivalent frame hash and ray count.

## All observed paired outcomes

The first local and first hosted cohorts used a 34-pose stratified timing subset. They had full 203-pose correctness coverage but omitted several specifically named poses from timing. Their results are retained as prior observations, not silently relabelled. The final local and hosted cohorts use the same corrected 58-pose selector.

| Cohort | Variant | Median candidate / prepared | Ratio p05 / p95 | Slower groups / all groups |
|---|---|---:|---:|---:|
| Preliminary local / 34 poses | columns | 0.961789 | 0.880931 / 1.031148 | 194 / 1632 |
| Preliminary local / 34 poses | u-table | 0.959261 | 0.895150 / 1.029268 | 169 / 1632 |
| First hosted / 34 poses | columns | 0.942223 | 0.921282 / 0.960840 | 6 / 1632 |
| First hosted / 34 poses | u-table | 0.951054 | 0.915374 / 0.981761 | 22 / 1632 |
| Corrected local / 58 poses | columns | 0.973955 | 0.890483 / 1.058235 | 655 / 2784 |
| Corrected local / 58 poses | u-table | 0.955245 | 0.873596 / 1.043984 | 333 / 2784 |
| Final hosted / 58 poses | columns | 0.944075 | 0.913903 / 0.964612 | 17 / 2784 |
| Final hosted / 58 poses | u-table | 0.945491 | 0.908462 / 0.984411 | 47 / 2784 |

Final hosted medians correspond to about 5.6% and 5.5% lower host projection time for columns and u-table respectively. The noisier matched local cohort showed about 2.6% and 4.5%, with 655 and 333 slower groups. These observations preserve negative groups and environment sensitivity. They are not estimates of board FPS or guarantees that every route/pose becomes faster. Variants ran in separate jobs, so their absolute times are not a direct head-to-head ranking.

## Projection distributions

All values are **host microseconds**, p50 / p95 / p99, collected around projection preparation. The p50 is the median; p95 and p99 use the recorded lower order statistic at `floor((n-1)*q)`. These are descriptive distributions of this finite repeated cohort, not confidence intervals.

| Cohort | Variant | Prepared baseline p50 / p95 / p99 | Candidate p50 / p95 / p99 |
|---|---|---:|---:|
| Preliminary local / 34 poses | columns | 1434.423 / 1943.166 / 2178.756 | 1375.220 / 1877.057 / 2103.805 |
| Preliminary local / 34 poses | u-table | 1401.744 / 1853.035 / 2046.440 | 1349.447 / 1805.722 / 1966.724 |
| First hosted / 34 poses | columns | 1433.481 / 1808.136 / 1877.698 | 1348.965 / 1707.613 / 1782.018 |
| First hosted / 34 poses | u-table | 1324.418 / 1750.743 / 1889.353 | 1254.495 / 1673.893 / 1813.708 |
| Corrected local / 58 poses | columns | 1332.700 / 1870.517 / 2078.757 | 1305.439 / 1831.549 / 2078.256 |
| Corrected local / 58 poses | u-table | 1349.265 / 1863.166 / 2248.391 | 1291.294 / 1799.222 / 2131.466 |
| Final hosted / 58 poses | columns | 1396.925 / 1836.396 / 1974.999 | 1319.870 / 1743.169 / 1877.665 |
| Final hosted / 58 poses | u-table | 1354.156 / 1822.466 / 1943.985 | 1280.305 / 1728.868 / 1837.735 |

## RGB565 row output distributions

All values are host microseconds. This measures the same 240 output-row conversions after projection, including Session HUD output. It does not measure strip upload, LCD completion or SPI DMA.

| Cohort | Variant | Prepared baseline p50 / p95 / p99 | Candidate p50 / p95 / p99 |
|---|---|---:|---:|
| Preliminary local / 34 poses | columns | 36.495 / 55.022 / 78.096 | 36.669 / 54.712 / 72.068 |
| Preliminary local / 34 poses | u-table | 35.633 / 41.442 / 61.502 | 35.943 / 41.933 / 63.365 |
| First hosted / 34 poses | columns | 58.514 / 66.765 / 71.517 | 60.736 / 69.086 / 74.429 |
| First hosted / 34 poses | u-table | 39.675 / 45.408 / 52.568 | 38.192 / 45.497 / 54.331 |
| Corrected local / 58 poses | columns | 35.373 / 41.272 / 65.788 | 35.523 / 41.722 / 75.974 |
| Corrected local / 58 poses | u-table | 35.383 / 43.815 / 89.283 | 35.448 / 45.608 / 82.784 |
| Final hosted / 58 poses | columns | 66.918 / 75.145 / 86.247 | 64.803 / 72.405 / 85.996 |
| Final hosted / 58 poses | u-table | 63.614 / 74.596 / 88.213 | 61.591 / 71.546 / 86.552 |

Row-conversion work is unchanged. Some row distributions regress, especially in noisier local tail samples. They are retained rather than attributed to a renderer improvement. Any combined end-to-end claim requires matched board data.

## Target object resource witness

Pinned Xtensa compiler is `xtensa-esp32-elf-g++ 8.4.0`, crosstool-NG esp-2021r2-patch5, installed through PlatformIO 6.1.18. CI compiled actual independent reference/candidate target objects with fixed flags and `-fstack-usage`. Target `sizeof` values are read from raw compiled `.rodata` bytes, not inferred from the x86 ABI. This is object evidence, not a linked experimental firmware build.

| Property | Prepared baseline | Columns | u-table |
|---|---:|---:|---:|
| Target Projection | 100 bytes | 1,380 bytes | 100 bytes |
| Target Session | 27,796 bytes | 27,796 bytes | 27,796 bytes |
| Target Cavern | 27,704 bytes | 27,704 bytes | 27,704 bytes |
| Extra read-only screen-u table | None | None | 640 bytes; actual `.rodata` symbol size 0x280 |
| `prepare` compiler stack frame | 192 bytes | 1,456 bytes | 192 bytes |
| `startProjection` frame | 160 bytes | 176 bytes | 160 bytes |
| `projectThrough` frame | 128 bytes | 128 bytes | 128 bytes |
| Projection callback frame | 208 bytes | 224 bytes | 208 bytes |

The columns arrays add 1,280 bytes per caller-owned Projection. A source path with two live Projection declarations can duplicate that extra storage; the actual wrapper frame already includes its object. The measured `prepare` frame rises by 1,264 bytes after compiler layout. These are not additive transitive peaks, and no physical high-water was measured. The table has no object-size growth, but ESP32 flash-cache traffic and contention remain unmeasured. Object file byte size is not app flash consumption; neither experiment has a newly linked candidate app or measured heap peak.

The classic ESP32 target is dual 240 MHz, no PSRAM, 4 MB device flash. The baseline uses 160×120 internal indexed rendering, expanded to 320×240 RGB565. The existing volume is 6,144 bytes and indexed image 19,200 bytes. Normal frozen008 firmware retains its existing two 5,120-byte DMA strips and worker/loop stack allocations; the research adds no world or framebuffer duplication. B separately rebuilt full008 firmware (app 473,968 bytes in the 1,310,720-byte partition); that is a source rebuild, not the original physically flashed binary and not either experiment.

## What was not measured and why it remains held

The historical 010 diagnostic design was read at `f723eb6cf728ee38da614788c81310ea39e686e0`, `docs/roofed-atlas-perf/PROJECTION-DIAGNOSTIC-010.md`. It separates sampled traversal and shade/write cycles, dispatch, lane wait and post-caller join under a separate diagnostic target. Its controls and instrumentation must not enter normal firmware. This work used phase-level native timing and prior historical evidence to choose a cheap projection-only hypothesis; it did not reproduce that diagnostic on a board.

| Quantity | Classification in this handoff |
|---|---|
| Final RGB565, ray counts, save/state identity, route and HUD cases | Native witness |
| Projection and RGB565-row p50/p95/p99 | Host elapsed observation |
| Target type sizes, table section, per-function stack frames | Compiled Xtensa object witness |
| Offline C++ WASM/DOM controls | Browser observation, not device emulation |
| Ray traversal vs shading/palette subphase cycles | Unmeasured here |
| Both cores' active/idle fractions, enqueue/dispatch/join distribution | Unmeasured here; host thread correctness is not board timing |
| Strip assembly/write/DMA overlap, completed LCD intervals | Unmeasured here |
| Physical touch-service gap and input-age distribution | Unmeasured here; no 8 ms input-to-motion guarantee |
| Physical peak heap/stack, flash-cache contention, power recovery | Unmeasured here |

At 240 MHz, the 12 FPS frame budget is 83.333 ms or 20.0 million elapsed cycles per core; the 10 FPS floor permits 100 ms or 24.0 million cycles per core. Forty/48 million combined cycles are only theoretical full-utilization budgets for two cores, not available speedup or measured work. A 320×240×16-bit frame at 40 MHz has 30.72 ms ideal wire time before commands; exposed DMA wait is only its nonoverlapped part. No host timing was converted into board FPS. 80 MHz remains a separate empirical option.

The historical COM9 Gouraud anchor is a fixed-pose record, not end-to-end acceptance. Its sparse throughput-derived interval (about 80.19 ms from 12.47 FPS) differs from the displayed dense interval medians 77.105/77.101 ms. Console pressure produced adverse hitches and below-floor throughput; continuous logging must not be used to judge the new experiment. Historical projection around 64 ms is a prior bottleneck clue, not a new measurement and not interchangeable with this native timing distribution.

The next defensible step is a separately packaged opt-in u-table target, exact original/full008 rollback in hand, 40 MHz, matched camp/wall/grazing/long/connector/restoration/turn routes, both HUD states, paired order and sparse delayed result collection. Require unchanged visual orientation cues, no final-output drift, no stale/modal input or new hitch, measured input-age tails and memory high-water, and completed-frame performance against 12 FPS target / 10 FPS floor. Any failure restores the exact matching baseline. No such image was flashed or promoted here.

## Evidence and rollback

The generated `only-change.patch`, source identities, all raw trial/replay/pose CSV, target objects, `.su` data and compiled-size bytes are in each final run artifact. `C-LOCAL-RAW.json.gz` preserves all local cohorts, including prior imperfect timing coverage and negative groups. `C-PERFORMANCE-DATA.json` gives exact unrounded summaries. `C-ARTIFACTS.json` pins IDs, SHA256 and byte sizes. `readback_final.py` independently recomputes each paired result from raw CSV and verifies source/target hashes. Revert the research branch or simply omit the generated patch to return to frozen008; normal firmware was never edited.

Per-pose and per-HUD p50/p95/p99 are in `C-PER-POSE.json`, recomputed from all three corrected-cohort CSV replicas with exact raw-file SHA256 references. Each side has 48 samples per pose/HUD; each paired summary has 24 groups. These remain host elapsed distributions.
