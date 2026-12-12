# Independent surface renderer — implementation checkpoints

Draft/HOLD. Physical board not run. No flash, save, camera, movement, collision or scene changes.

`CAVERN_SURFACE_MESH=1` selects a separate native 320×240 renderer. The implementation extracts voxel surfaces and actual triangular-prism diagonals from the existing `Cavern` material grid, greedily merges coplanar equal-material cube faces, clips them in camera space, then uses 4-bit-subpixel integer edge functions and an eight-row floating inverse-depth buffer. One winning surface per pixel is shaded through the existing material/lighting functions. All 76,800 native pixels are freshly shaded. Unsupported raster, invalid origin, nonempty origin or face-arena overflow retains the original renderer for the whole frame.

## Classification

**Bounded visual difference, under investigation.** This is not an exact DDA replacement. Screen edges snap to 1/16 pixel; near clipping is at forward depth 0.0001 cell; plane intersections use direct division instead of DDA repeated additions; the DDA triangle epsilon and axis tie rule are not reproduced at all edges. Shading/material equations and continuous prism geometry are retained, but raster coverage/depth/face identity at boundaries can differ. The initial same-pose Crystal spawn/H native images differ at 102–120 of 76,800 RGB565 pixels. This narrow observation is not a general quality bound; broader stress/registered image evidence follows.

## Quick representation bake-off

These are measured extraction counts on source `1e579c617395fd44cb869ee819696d10527cc40b`, not timings or board predictions.

| Scene | Geometry | Naive exposed-face descriptors | Shape-aware greedy descriptors |
| --- | --- | ---: | ---: |
| Crystal Run | Cubes | 10,608 | 3,292 |
| Crystal Run | Wedge/triangle/hybrid | 14,581 | 4,644 |
| Roofed Atlas | Cubes | — | 525 |
| Original Nightwood | Cubes | — | 4,053 |
| Longwood Shape Lab | Shapes | — | 15,298 |

A pure single-floor/ceiling sector representation cannot represent the required stacked passages in one sector. Adding stacked portal openings, clipping and per-pixel depth remains possible, but it would require a new scene decomposition and most of the same clipping/depth machinery. The direct surface route preserves the already authoritative voxel/shape topology and gives a small bounded implementation experiment. This is an engineering inference, not proof that all portal systems are slower.

Default capacity is 6,144 descriptors. Each uses four bytes plus two bytes of per-frame strip bounds. The depth/winner stripe uses 15,360 bytes. Total extra arena is 52,224 bytes; the initial host `sizeof(Cavern)` is 84,736 bytes. Longwood needs a separately labelled capacity of 16,384 (additional arena 113,664 bytes) or falls back. There is no silent scene reduction and no dynamic allocation. Extraction reuses the inactive indexed-image memory for its largest 4,032-byte mask; each camera frame clips the face list again and records strip bounds. Allocation/stack fitness on ESP32 still requires the target build/audit.

## Implemented examples

- `cavern/mesh_raster.hpp`: convex near/frustum clipping, projection, 1/16-pixel coordinates, top-left edge ownership and integer incremental coverage.
- `cavern/mesh_backend.inc`: exact shape-aware face construction, greedy planar merge, strip-local depth and original material/light evaluation.
- `lane-b/mesh_compare.cpp`: registered full-native image pair generation, preliminary pixel differences and stage counters.

No external source code was copied. The edge-function construction is an original implementation of the mathematical approach described by [Pineda, 1988](https://people.csail.mit.edu/ericchan/bib/pdf/p17-pineda.pdf). The separation of geometry setup, coverage and fragment shading also appears in [Laine and Karras, 2011](https://research.nvidia.com/sites/default/files/pubs/2011-08_High-Performance-Software-Rasterization/laine2011hpg_paper.pdf); that paper studies GPUs, and no GPU throughput result is applied to ESP32.

## Remaining before recommendation

Matched complete workloads, selected-surface first-hit witnesses, negative controls, near ties/steep pitch/stacked overlap, fixed-point shared-edge/crack tests, sanitizers, repeatable matched CPU timing and target compilation are not yet completed by this checkpoint. The preliminary harness's total reference interval includes mesh preparation before it disables the path, so its initial timings must not be used as an A/B performance claim. A corrected, separately built reference benchmark will replace it.


## Corrected coverage and cached shading checkpoint

The first fixed-point rasterizer had real T-junction holes despite modest RGB differences. Its initial failure CSV is retained in `evidence/checkpoint1/initial-edge-failures.csv`. Conservative edge coverage followed by a continuous world-face boundary check removed those holes on the full Crystal campaign: 812 cases, 62,361,600 pixels, zero missing hits and zero interior occlusion errors. Eight extra boundary hits remain at range 12. The worst exact yaw has 217 first-hit metadata differences and 307 RGB565 differences; this remains a **bounded-difference research path**, not exact rendering.

A continuous 96-frame route uses the original 60 Hz tick/collision code, six ticks per captured frame. It crosses the branch junction, reaches pitch -0.6/+0.6 and records two collision events. Source and candidate motion/scene/save hashes match; all 7,372,800 pixels are fresh native samples. There are zero holes, extra hits or interior occlusion errors. RGB differs at 264 pixels in total, with at most 12 changed pixels in a frame. There are 56 additional color transitions at pixels where the reference color stays constant while moving; the final 12 stationary frames are stable, with zero extra transitions. A 10 fps host preview is a capture presentation, not measured board cadence.

The first matched scalar/mesh timing campaign is preserved before optimization. Profiling found duplicate face decoding and ray reconstruction in mesh shading, plus repeated per-pixel division for horizontal planes whose `dy` is constant across a row. The current implementation caches the winner's decoded face, evaluates horizontal-plane distance once per row/level, and transforms/clips each face once per owned eight-row strip instead of twice through the DDA worker's four-row quantum. Input acquisition still occurs after each four shaded rows and within bounded face scans. This optimization changes no geometry or shading formula; old/new byte and first-hit comparisons are required before its performance result is admitted.


## Joined shading checkpoint

The optional `CAVERN_MESH_SHADE_WORKER=1` build reuses the existing synchronous
`ComputeExecutor` after each strip's coverage and depth selection finish. It
shares only immutable geometry, winner and lighting data; the two tasks own
disjoint indexed rows. The caller joins each four-row batch, reduces counters,
then services touch. No new task, queue or framebuffer is introduced. The
published serial checkpoint remains independently buildable at public commit
`c62a30a70f0056e81139533f0137b473a11d7735` (local `3bd25e5`, tree
`c0ff779757f185429b3b6c4c3fbdd7869bc210ea`).

The first full real-thread test compared all 812 Crystal cases at both four-row
and eight-row quanta: 1,624 serial/threaded frame pairs, 124,723,200 RGB565
samples, and 73,080 real worker jobs. All RGB bytes and selected mesh-hit hashes
matched. Twenty-four original workload cases use whole-frame reference
fallback because the origin voxel has nonzero material; a shaped voxel may
still contain traversable air. Those cases are retained and labelled; fallback
hit witnesses use the reference ray. No mutation of simulation, scene or save,
no worker acquisition callback, and no use of a retired stripe were observed.
The continuous 96-frame original-tick route also exactly matches the previous
serial mesh's RGB bytes and every motion/scene/save/quality CSV field.

The target's existing executor and display driver contain indefinite waits.
This research does not claim bounded failure recovery: a timeout cannot release
memory that a still-running worker or DMA operation owns. Normal-path joins and
host retirement checks are qualified; unresolved target wait bounds remain a
mandatory **Draft/HOLD** gate. The host's ten-second test timeout is a test
failure guard, not an ESP32 emulator or device recovery implementation.

The supplied Crystal and Atlas lab target profiles both request projection
parallelism at boot (Atlas inherits `CAVERN_STRATA_DEMO=1`). The `v` command
toggles the request. Confirm requested state and actual
`projection_worker_jobs`/`shade_worker_batches` before A/B measurement; do not
toggle unconditionally or infer execution from the target name.
