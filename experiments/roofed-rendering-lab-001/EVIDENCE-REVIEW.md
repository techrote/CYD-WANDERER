# Baseline and earlier-experiment review

## Authenticated identities

Both retained physical-control apps were checked as actual bytes. Original 023
is 474,368 bytes, SHA-256
`a02114f434c0633997f4d128970c7a819d7012ba57fdff1765c734e5fb373e56`;
scalar is 474,560 bytes, SHA-256
`81a6155bca928dd27bdad1b6d58dd1efcf69da56780d17e37082d927785e93b0`.
All 33 inputs in each source receipt match their exact Git commits. The original
archive SHA-256 is
`81496991758c085fd866bed4fa37f112f33def05939684c793c940f610807300`.
This authenticates retained build/physical records; it does not access the board
or establish what any board has installed now.

The executable audit and pinned trees are in
[baseline-authentication.json](evidence/baseline-authentication.json). It checks
the records at `e9c9f45b07d10bc32d5d0d95e6067de0f0896fdd`, and archived source
evidence at `c7af9f5b601f19f51c353febbefbe0ec21aebfb6`. Other sessions continue to
advance the remote native branch; this lab never substitutes its tip for these
source pins.

## Recomputed host-to-board gap

| Population | Recomputed result | Limit |
| --- | --- | --- |
| Prior host, 336 matched poses, A/B/B/A | Median paired projection ratio 0.4084719; 59.1528% reduction | Host/compiler/workload result only; warm-up unspecified in the old record |
| Original versus scalar COM9, H view, range 64 | Median projection 435.140 → 418.676 ms; 3.78361% reduction | Seven distinct presents per source, stationary, across flash sessions |
| Scalar COM9, H view, range 128 | Median projection 420.283 ms; 1,275,608 logical steps | No original-023 range-128 comparison supplied |
| Range-64 operation match | 1,267,830 logical steps in both physical windows | Confirms matched work at this pose, not identical scheduling |
| Input and simulation | Input-service high-water 202 ms; input queue drop count stays zero; dropped simulation ticks rise | Queue drops and missed simulation ticks are different metrics |

The source record explicitly says console polling cadence changed across the
original/scalar sessions. Therefore total completion intervals from those two
sessions are not a clean A/B. The scalar record's roughly 435–437 ms completion
intervals are sparse presents, not optical FPS or a moving-route guarantee.
Source: [physical native record](https://github.com/techrote/CYD-WANDERER/blob/e9c9f45b07d10bc32d5d0d95e6067de0f0896fdd/experiments/voxel-frontiers-003/evidence/com9-native-dda-023/2026-12-12T0245Z/COM9.md).

The older 019 “full frames” entry below means a complete update of its
**160×120 internal raster**, as declared by `RenderWidth`/`RenderHeight` at
source `a520dca4b557bf50dd44d850d75056fd7c9d475e`. It is not the lab's 76,800-ray
native output. Its alternate-field cadence is also a separate temporal metric.
Those rates must not share an unlabeled native-320×240 FPS chart.

## Earlier paths and why they are not repeated

| Source / path | Evidence reviewed | Consequence for this lab |
| --- | --- | --- |
| [PR #18](https://github.com/techrote/CYD-WANDERER/pull/18), source `1203d486942acb042391a7ff7b08b4cff2f1bb4e` | Draft scalar experiment based on 020 arithmetic; its own different app hash and host campaigns | Reuse only the already-transplanted scalar control at `1e579c6`; do not call PR #18's binary the physically tested 023 scalar |
| [Carried Y mask HOLD](https://github.com/techrote/CYD-WANDERER/blob/79b46cfda90b34ebd1a641b04db6e73dde9e915f/experiments/voxel-frontiers-003/evidence/com9-native-offline/2026-12-12T0400Z-carried-y-occupancy/README.md) | Exact 336-frame output; paired host ratio 1.0092; drift larger than nominal change | No demonstrated win; do not repeat per-cell Y-mask bookkeeping |
| [Certified cube spans](https://github.com/techrote/CYD-WANDERER/blob/c7af9f5b601f19f51c353febbefbe0ec21aebfb6/experiments/voxel-frontiers-003/evidence/com9-native-dda-023/2026-12-12T0345Z-certified-spans/README.md) | Exact native output, cube median ratio 1.132; zero span coverage for shaped modes | Reject as a shaped-roof acceleration; lane A instead proves empty space before any hit |
| [Inline shaped hit](https://github.com/techrote/CYD-WANDERER/blob/c7af9f5b601f19f51c353febbefbe0ec21aebfb6/experiments/voxel-frontiers-003/evidence/com9-native-dda-023/2026-12-12T0415Z-shaped-clip-inline.md) | Exact output; median host ratio about 1.401, including slower cube mode | Keep shaped work out of the scalar hot loop; code layout/register cost requires measurement |
| [Prepared columns](https://github.com/techrote/CYD-WANDERER/blob/d3671e89684f48d87207556880b4f725dd112cca/experiments/voxel-frontiers-003/research/prepared-columns-001/README.md) | Two separate setup ideas; early approximately 4% host gains with slower cases and missing named poses later corrected | +1,280-byte column state and 640-byte U-table remain separate ideas, not established board gains |
| [Roofed 008 selective integration](https://github.com/techrote/CYD-WANDERER/blob/bf9dc27dabb87164baa7c28006404723b76c4449/docs/selective-mergedown-001/B-ROOFED-DECISION.md) | Joined projection/strip mechanics isolated on Frontiers #6; exact source packaging and stack receipts corrected | Preserve the ownership lessons; its original art, controls, resolution and app are different from 023 |
| [Older scanline COM9](https://github.com/techrote/CYD-WANDERER/blob/1e579c617395fd44cb869ee819696d10527cc40b/experiments/voxel-frontiers-003/docs/roofed-atlas-perf/COM9-SCANLINE-013.md) | 19,200-sample view; projection about 68.49 → 72.52–73.45 ms, only 7.625% certified samples | The apparent span opportunity in broad host routes did not establish a board win |
| [019 fields](https://github.com/techrote/CYD-WANDERER/blob/1e579c617395fd44cb869ee819696d10527cc40b/experiments/voxel-frontiers-003/evidence/crystal-run-019-com9/README.md) | Spawn 7.31 full frames/s versus 11.66 fields/s; each row updates 5.83 times/s. H 6.89 versus 11.14 fields/s / 5.57 row updates/s | Keep temporal presentations on separate charts. They are not fresh native frames; the failed 018 stream-gap toggle supplies no interlaced FPS result |
| [020 raster/clock test](https://github.com/techrote/CYD-WANDERER/blob/1e579c617395fd44cb869ee819696d10527cc40b/experiments/voxel-frontiers-003/evidence/crystal-run-020-com9/README.md) | 40/80 MHz pure GRAM median 36.35/20.97 ms, but full-render cadence 6.85/6.89. Native test hit queue high-water 31 and 17 dropped events before safety pause | Existing overlap reduces the benefit of a faster LCD bus. Native queue failure is retained; 80 MHz evidence applies only to that board/path |

## Fresh parent control qualification

The shared benchmark applies the original scene and tick rules to 812 Crystal
cases, including both HUD states, all shapes, ranges 12/32/64/128, full yaw,
legal steep pitch, original high-speed input replay and a separately named
stacked fixture. Original 023 and scalar source executables directly compare:

- **124,723,200 RGB565 bytes** (62,361,600 pixels).
- **2,743,910,400 first-hit witness bytes**, recording hit/material/face/cell,
  depth bits, shape flags, logical steps and shape-check counts.
- State, scene, exported-save, sample and strip-ownership identities.
- Independent one-pixel and hit-material corruptions, both detected.

The streams are drained through bounded, frame-aligned FIFOs rather than retained
as multi-gigabyte files. Raw frame manifests, SHA-256 digests, negative controls
and source/compiler receipts are in
[parent-control-qualification](evidence/parent-control-qualification).
Concurrent correctness-run timings are not used for performance rankings.
All 284 Atlas fixture poses also pass the authentic traversability check.

An early development version of the FIFO comparator allowed a read to cross a
frame boundary and could deadlock against the second stream. Its self-check
timed out, with no benchmark result. The committed helper bounds each read to its
current frame and passes both the 812-case comparison and corruption controls.

## Separate unresolved issues

The inherited CAV3 export / CRY1 import mismatch remains characterized and
unchanged. Firmware does not repair saves or touch NVS for this research.
The existing worker/driver blocking contracts are separately audited in lane C;
normal ownership-model tests do not prove recovery from a hardware or worker
hang. Target packages are compiled/validated images, not evidence of a new
physical boot, input-to-photon result or complete device acceptance.
