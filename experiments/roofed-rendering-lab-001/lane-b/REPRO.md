# Reproduction and evidence custody

The candidate runtime is pinned to public commit
`f0a900e203e4637c278364235f9fdef39a9852ea`, tree
`1c2f28ce777e59a160a2d5cdf1b0b24b9753673e`. Report tools added afterward are
separate from that firmware source pin. Their exact files and hashes are in the
raw evidence bundle. No command below flashes, merges or publishes.

## Complete source-matched benchmark

The Python runner compiles separate original, scalar and mesh executables. Its
receipt includes compiler version, every flag/command, runtime/header/harness
hashes, exit codes, log paths and CPU pinning. `--witness` work runs outside the
projection/conversion timers; use separate matched timing campaigns for speed
claims. The original and scalar engines keep their own separately compiled
production path.

```bash
python3 experiments/roofed-rendering-lab-001/lane-b/run_host.py --out /tmp/rooflab-crystal --full --threaded --scene crystal --cpu 4
python3 experiments/roofed-rendering-lab-001/lane-b/run_host.py --out /tmp/rooflab-atlas --full --threaded --scene atlas --cpu 4
python3 experiments/roofed-rendering-lab-001/lane-b/run_host.py --out /tmp/rooflab-longwood --full --scene nightwood --cpu 4
python3 experiments/roofed-rendering-lab-001/lane-b/paired_pose_bench.py --a /tmp/rooflab-crystal/scalar.bin --b /tmp/rooflab-crystal/mesh.bin --out /tmp/rooflab-crystal-timing --threaded --population crystal43
python3 experiments/roofed-rendering-lab-001/lane-b/paired_pose_bench.py --a /tmp/rooflab-atlas/scalar.bin --b /tmp/rooflab-atlas/mesh.bin --out /tmp/rooflab-atlas-timing --threaded --population atlas284
```

The tight harness uses per-pose ABBA+BAAB, two warm-ups and five retained samples
per invocation. Use both binaries without `--threaded` for a serial comparison;
for the opt-in macro's serial target, compile mesh without
`CAVERN_MESH_SHADE_WORKER`. Do not compare different cohorts by pooling their
wall times or multiply ratios into a device prediction. The Linux host worker
is pinned to CPU5; caller CPU4 is the recorded lab setting. The host test requires
those CPU identifiers to be available. It does not reserve exclusive physical
cores and does not emulate target scheduling or caches.

## Standalone implementation checks

From the repository root, the following Bash array declares the same Crystal
runtime flags. `-fno-access-control` is for private host fixtures/witnesses only;
it is not a firmware build option.

```bash
LAB_FRONT=experiments/voxel-frontiers-003
LAB_LANE=experiments/roofed-rendering-lab-001/lane-b
LAB_FLAGS=(-std=c++17 -O2 -pthread -fno-fast-math -ffp-contract=off -fno-access-control
  -DCAVERN_NIGHT_FOREST=1 -DCAVERN_NIGHTWOOD_LONG=1 -DCAVERN_SHAPE_LAB=1
  -DCAVERN_CRYSTAL_RUN=1 -DCAVERN_LAB_NATIVE=1 -DCAVERN_SURFACE_MESH=1
  -DCAVERN_MESH_SHADE_WORKER=1 -I"$LAB_FRONT" -I"$LAB_FRONT/vendor/visions/include")
g++ -std=c++17 -O2 -I"$LAB_FRONT" "$LAB_LANE/test_mesh_math.cpp" -o /tmp/rooflab-math
/tmp/rooflab-math
g++ "${LAB_FLAGS[@]}" "$LAB_LANE/test_mesh_threads.cpp" "$LAB_FRONT/cavern/cavern.cpp" -o /tmp/rooflab-threads
taskset -c 4 /tmp/rooflab-threads /tmp/rooflab-threads.csv
g++ "${LAB_FLAGS[@]}" "$LAB_LANE/mesh_adversaries.cpp" "$LAB_FRONT/cavern/cavern.cpp" -o /tmp/rooflab-adversaries
taskset -c 4 /tmp/rooflab-adversaries /tmp/rooflab-adversaries.csv
g++ "${LAB_FLAGS[@]}" "$LAB_LANE/mesh_rebuild.cpp" "$LAB_FRONT/cavern/cavern.cpp" -o /tmp/rooflab-rebuild
taskset -c 4 /tmp/rooflab-rebuild /tmp/rooflab-rebuild.csv --threaded
```

The math test covers 7,058,879 assertions, both edge windings, shared edges,
near-plane clipping and 1,500 random/thin triangles. The thread test compares
serial and true joined execution at both supported row quanta, including
fallbacks. Its ten-second host join failure guard is not target timeout
recovery. The adversary CSV includes original vs reversed submission witnesses;
the companion `.reversed-hits.csv` lists exact coordinates/fields. The rebuild
probe separates first extraction, geometry changes and warm frames and checks
that those cache transitions preserve RGB and state.

The recorded serial-core AddressSanitizer/UndefinedBehaviorSanitizer smoke runs
used `ASAN_OPTIONS=detect_leaks=0` because LeakSanitizer explicitly rejected the
container's ptrace environment. The original failed LeakSanitizer log is kept;
leak detection was **not** qualified. Those sanitizer results apply to the
recorded serial core, not an unrun ESP32 sanitizer or a universal parallel race
proof. The final joined callback is also inspected in actual Xtensa disassembly
and supplementary compiler stack-usage output.

## Registered images and motion

`mesh_walk.cpp` uses the original simulation ticks and the same frozen scene.
Without `--case` it records the 96-frame movement/turn/pitch path. `--case 734`
and `--case 800` select the already-defined benchmark cases, including their
setup ticks and interpolation alpha. Engine ticks and elapsed capture ticks are
separate CSV fields. Full hit hashes include material, axis, cell, depth bits,
diagonal and triangulated flags; they are joined against the authoritative
benchmark rows before publication.

Compile it once with the original flags (omit `CAVERN_SURFACE_MESH` and
`CAVERN_MESH_SHADE_WORKER`) and once with the mesh flags. The example commands
below assume the resulting names:

```bash
/tmp/rooflab-walk-reference /tmp/walk-reference
/tmp/rooflab-walk-mesh /tmp/walk-mesh --threaded
/tmp/rooflab-walk-reference /tmp/worst-reference --case 734
/tmp/rooflab-walk-mesh /tmp/worst-mesh --case 734
/tmp/rooflab-walk-reference /tmp/depth-reference --case 800
/tmp/rooflab-walk-mesh /tmp/depth-mesh --case 800
python3 experiments/roofed-rendering-lab-001/lane-b/render_visuals.py --reference /tmp/walk-reference --mesh /tmp/walk-mesh --out /tmp/walk-visuals --video
python3 experiments/roofed-rendering-lab-001/lane-b/render_visuals.py --reference /tmp/worst-reference --mesh /tmp/worst-mesh --out /tmp/worst-visuals --worst
```

Raw frames are little-endian RGB565, 320×240, row-major, 153,600 bytes each.
Depth files are little-endian float32 ray parameters/forward distances, with
zero for no hit. PNGs are lossless. The MP4 is labelled 10fps HOST ONLY and its
compression is never used to compute pixel/temporal differences.

`mesh_bench` accepts `--negative-pixel` and `--negative-hit`; the recorded
negative-control JSON demonstrates that both are detected while camera/scene
and the unmodified reference witness remain registered. `inspect_work.cpp`
prints integer DDA steps and mesh face/fragment/boundary/shading counters for the
shared smoke poses. These counters have different costs and are not cycle
estimates.

## Real target build, no flash

The isolated targets inherit the pinned PlatformIO/board/SDK configuration.
Select exactly one renderer target per build:

```bash
cd experiments/voxel-frontiers-003
pio run -e cyd-cavern-crystal-run-lab-mesh-parallel
pio run -e cyd-cavern-atlas-lab-mesh-parallel
```

The corresponding `-lab-mesh` environments keep shading serial. The large
plain-Longwood environment is deliberately rejected by the 98,304-byte
post-link mode-storage gate; its raw compile/link/resource evidence and runnable
host binary remain available. No limit is raised and no physical allocation
failure is inferred. The app-only package's exact SHA-256, app offset, partition
table hash, compiler/dependency hashes, source tree and original rollback hashes
are authoritative. Do not combine an app with an assumed partition layout.

The lab defaults request native landscape, HUDless, 40MHz, vertex lighting and
corner cache, SurfaceReworked32, and four-row jobs. Crystal and Atlas profiles
both request the existing projection worker; serial mesh ignores that dispatch
for mesh shading while preserving the original fallback worker. Confirm actual
job telemetry. `4` requests 40MHz; `N` requests native. Crystal `A`/`H` select
spawn/hard views, `K`/`V`/`M`/`J` select cube/wedge/triangle/hybrid, `6` selects
range64 and `7` range128. Atlas's original maximum is48 (`0`), with `1`=32,
`2`=24, `3`=18 and `5`=12; no unsupported64/128 Atlas control is invented. `v`
toggles projection sharing and `j` toggles 4/8-row batches. Read `?` state before
using toggles. Existing80MHz qualification remains unchanged and is not invoked
by these reproduction steps.

## Bundle and custody

The bundle contains all matched raw timing rows/receipts, final and historical
quality CSVs, failure/negative/overflow/ownership checks, registered raw images,
lossless selected visuals and the labelled host preview. Runnable Linux x86-64
binaries are included with hashes and dynamic-link dependencies; they are host
programs, not ESP32 emulators. In particular, the exact plain-Longwood host
artifact is preserved despite its target resource-admission HOLD.

Final clean runtime builds reproduce the timed threaded mesh binary SHA-256
`026b376363d99f858df2307c891d34d3199c556c44edab58f997991436f3e0ca`
and scalar binary
`1a8c56a43fac8ba555776658b4b1226415352f7d56b99ae17c0fce8868a2034e`
exactly. Six before/after compatibility comparisons have identical whole host
object bytes across the explicit lambda return-type fix; raw objects, commands
and compiler identity are retained. The initially dirty50fab timing receipt is
kept verbatim and accompanied by a check that all six compiled source hashes
match committed50fab81. No bad sample is removed to improve a headline.


## Replaying the initial guarded implementation

The initial timing source50fab81 is a local research checkpoint, not a claim
that a remote branch tip is identical. Starting from the published c62 serial
checkpoint, `evidence/final/c62-to-initial-guarded.patch` restores every compiled
source input recorded by that initial timing receipt. The six restored hashes
were independently checked against the receipt; see
`evidence/final/source-replay-verification.json`. The explicit-return
compatibility patch is also retained so the host before/after object comparison
can be reproduced. Apply these only in a separate research checkout; they are
historical reconstruction artifacts, not changes to the frozen f0 candidate.
