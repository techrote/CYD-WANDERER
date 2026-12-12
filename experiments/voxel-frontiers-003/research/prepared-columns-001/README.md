# Roofed prepared-ray alternatives 001

**Isolated research / Draft / HOLD. PHYSICAL NOT RUN.**

Two separate cheap projection ideas are compared with the actual prepared-ray production path from frozen Roofed008 source `738985df0dd2dbcb73e22ba2d0d1985ff9c7f600`, tree `29cac65e708a6e7ce023f02482317ab1066135f0`. The runner materializes that source twice into separate namespaces and applies exactly one generated change to the candidate. The checked-in renderer, original art, lights, geometry, controls, build defaults and board adapter are unchanged.

## Experiments

| Variant | Single change | Source-level resource cost |
|---|---|---|
| columns | Calculate screen-X times camera sine/cosine once per frame and reuse them across rows | 1,280 additional bytes per caller-owned Projection; no new framebuffer or world |
| u-table | Replace the repeated screen-X expression with the same 160 float values in a constexpr flash table | 640 bytes of readonly table; no Projection, Session or Cavern growth |

Neither changes ray stepping, UVs, light or fog quantization, material selection, perspective, surface masks or lamp pools. The table experiment is independent of the columns experiment, not cumulative. Both compare to the same full prepared-ray baseline, not the slower public ray API.

## Qualification and measurement

The independent witness records 203 deterministic poses from three complete routes, supported saved-room import, a forward wall approach and yaw/pitch sweeps. Camera values and the ordinary core Input replay are written to CSV. Named matching-pose selection includes camp, close blue wall, grazing angle, long view, ladder/connector, restoration, moving turns and paused menus. These are generated native recordings, not owner-device traces.

For each replica, 817 comparisons directly compare all 76,800 final RGB565 pixels, ray counts and save/state boundaries. This includes the original grid, uncached and cached Gouraud, the two existing optional surface effects, and selected real host thread splits. Timed replay combines stratified route samples with every explicitly named camp, close blue wall, grazing angle, long view, ladder/connector, restoration, restored import and moving-turn pose, each with HUD visible and hidden. `measurement_coverage` joins the actual timed IDs back to the recorded poses. Adjacent ABBA/BAAB samples include identical camera/alpha and work. Three executables alternate source-object link order. Row conversion is measured separately from projection. Raw trials, slower cases, p50/p95/p99 and source hashes are retained.

Local GCC 14.2 preliminary observations (first 34-pose timing selector):

| Variant | Median paired candidate / prepared baseline | Slower pairs | Added per-Projection storage |
|---|---:|---:|---:|
| columns | 0.96179 | 194 / 1,632 | 1,280 bytes |
| u-table | 0.95926 | 169 / 1,632 | 0 bytes |

The first cloud run at `055d94662078b3529dd7b8690b3dcb6391822aa3` also passed all output and target-object checks, but its 34-pose timing subset omitted several specifically named correctness poses. `FIRST-CLOUD-055d946.json` preserves that result and its raw artifact references. The corrected selector explicitly times each requested named pose in both HUD states; it changes the measurement population only.

These small gains overlap host scheduling and cache variability. The fresh exact-commit cloud run is authoritative for its own compiler and raw samples. The first columns run predates the second selectable experiment in the runner; its source/harness hashes remain in the local summary. No board speedup is claimed.

## Reproduce

From `experiments/voxel-frontiers-003`:

```sh
python research/prepared-columns-001/run.py --variant columns --output build/columns-new
python research/prepared-columns-001/run.py --variant u-table --output build/u-table-new
```

Each output directory must be new. Optional `--target-compiler` takes the exact Xtensa 8.4.0 executable. The CI workflow installs PlatformIO 6.1.18 and that compiler, compiles independent reference/candidate objects, reads target sizeof values from an object section, and records per-function stack frames and the table symbol. These are target object observations; no new linked firmware or physical stack high-water is implied.

## Decision and next physical gate

Keep both experiments isolated. The columns alternative costs two arrays on the caller's stack; the nonbanded adapter can have two Projection declarations live, so that cost can duplicate. The flash table has a better preliminary memory tradeoff, but cache contention on classic ESP32 remains unmeasured. Normal firmware gains no table, profiler or new task from this topic.

If the exact-output and target-object gates pass, the next useful experiment is a separately packaged opt-in u-table board image with the historical008 rollback, fixed 40 MHz SPI, matched poses, no continuous console logging, completed-frame intervals and touch-age/service-gap capture. Its physical gate requires unchanged Gouraud output/control feel, no new hitch, route p95/p99 and true completed LCD cadence; 12 FPS target and 10 FPS floor remain route acceptance criteria. 80 MHz is a separate empirical experiment. CPU/host elapsed time is never CYD FPS, and static stack metadata is never a physical peak-stack measurement.

