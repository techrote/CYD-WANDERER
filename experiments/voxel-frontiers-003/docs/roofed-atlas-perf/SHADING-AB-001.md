# Roofed Atlas flat lighting A/B — software checkpoint 001

Frozen on-board control: d830740d24ecd5405d8491469dba0b25e634b03a (tree
53878ffbd48dfea922ca06c543ccde8edd56f0fb). Its original cavern.cpp,
cavern.hpp and board main.cpp SHA-256 matched the published control manifest.
This isolated branch does not replace the reference build or change scene
geometry, controls, save records, scheduler budgets, projection resolution, or
the LCD path.

The candidate defaults to original grid lighting on boot. In the optional
cavern adapter only, serial g switches ordinary voxel faces to flat palette
lighting, omitting the fractional grid edge tests; the first-hit material,
face-axis and distance fog are retained. Material 6 uses the exact original
shading path so that ladder rails/rungs and instrument accents do not change.
Status ? reports both the requested mode and the last-present mode so a g?
sequence cannot mislabel the frame immediately before the switch. The choice
is deliberately not saved. Switch back with g or boot the unchanged reference
artifact on a separately designated test board after any future trial.

## Verified on host only

- Three fixture routes completed, 490 matched poses, alternating ABBA/BAAB.
  The default grid frame-hash, state hash, ray-step counts and callback count
  match the separately compiled original on all poses. The matched hashes
  cover 37,632,000 RGB565 samples; this is not a direct byte-by-byte cross-
  binary comparison. Each A/B pose preserves the same save bytes and
  simulation state and produces 30 callbacks. Median 6,394 of 76,800 output
  pixels changed per flat frame; this is an intended lighting change.
- GCC 14.2.0 x86_64, O2 and no fast math, host projection only: median
  flat/grid ratio 0.786, p05 0.580, p95 1.007, 27/490 adverse pairs. Median
  difference about 254 microseconds. No real touch, yield timing or LCD
  transfer is included. The result merits a physical A/B but does not predict
  ESP32 FPS or establish the 10 FPS floor.
- The actual board loop compiled and ran with peripheral doubles, including
  the g selector and timing labels: 81 adapter, 148 progress and 33 service
  checks passed. Host-only; no board operation, target artifact or physical
  approval is asserted by this checkpoint.

Raw observations and the summary are in
[evidence/roofed-atlas-perf/shading-ab-001](../../evidence/roofed-atlas-perf/shading-ab-001).
On either source checkout, run in experiments/voxel-frontiers-003. Copy the
benchmark harness to the control checkout for the first command only:

    g++ -O2 -std=c++17 -fno-fast-math -ffp-contract=off -DROOF_REFERENCE         tests/cavern_shading_ab.cpp cavern/cavern.cpp -o /tmp/roof-control
    /tmp/roof-control > baseline.csv
    g++ -O2 -std=c++17 -fno-fast-math -ffp-contract=off         tests/cavern_shading_ab.cpp cavern/cavern.cpp -o /tmp/roof-candidate
    /tmp/roof-candidate > candidate.csv
    python tools/test_cavern_adapter.py --output /tmp/roof-adapter

Compare route, tick, state, grid_hash, ray_steps, max_steps and callbacks on
each row. Derive timing ratios from the per-pose means of the two flat and
two grid timings. The matched original binary is deliberately not timed as
part of the same-image ablation.

## Next qualification

Build the pinned PlatformIO cyd-cavern-research package and authenticate the
application, layout and rollback. On the approved test board only, start with
budgeted service and the same row-worker setting for both modes. Hold the
camera and poses fixed for an ABBA comparison at camp, near wall, long view
and a ladder; use the status field for completed presents, exclude switch
straddles and warm-up. Then compare a matched moving sequence. Capture
projection minus service, completed LCD intervals and wall-clock presents,
touch input gaps/drops, and simulated vs dropped ticks. Confirm the same
ladder affordances in both modes and repeat original-mode measurements.
Ambitious physical target 12 FPS; floor 10 FPS. If this saves too little,
prioritize identical-pixel dual-core ray rows instead of discarding detail.
