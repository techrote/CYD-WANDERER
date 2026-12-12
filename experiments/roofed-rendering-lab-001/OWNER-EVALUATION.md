# Later owner evaluation — native roof lab 001

**Draft/HOLD. This document describes a later, separately authorized physical
comparison. No board, DevRig, flash, merge or promotion occurred in this lab.**

Use the final delivery manifest to select an app, its exact public source,
PlatformIO environment and app SHA-256. Every package is app-only. Its target
and partition assumptions must match the board before a later install. Retain
the original 023 rollback app with SHA-256
`a02114f434c0633997f4d128970c7a819d7012ba57fdff1765c734e5fb373e56`.
The old physically compared scalar app is
`81a6155bca928dd27bdad1b6d58dd1efcf69da56780d17e37082d927785e93b0`.
Neither hash describes a newly rebuilt control.

## Comparison order

Begin with the **new Crystal native scalar control and the exact empty-prefix image**.
They exercise one narrow rendering change while preserving
the first-hit and RGB565 contract. The mesh is the second comparison: it has a
different raster/depth presentation and must be judged visually as well as by
timing. The wire-palette image is a separate optional third comparison against
the scalar control. Do not combine these implementations for this evaluation.

The final recommendation may reject a candidate as a speed winner even while
retaining its runnable research example. Host gains are not expected board
percentages. The previous 59.15% host projection reduction corresponded to only
3.78% in the supplied stationary COM9 comparison.

The current empty-prefix host result is modestly lower only in Crystal's
median; Atlas and plain Longwood regress. Their images remain reproducible
negative comparisons, not recommended replacements. Atlas mesh is a useful
separate visual/device experiment: its serial host cohort improves, while the
equally joined cohort does not establish a speed or consistency win.

## Start from recorded settings

New lab images boot native landscape 320×240, HUDless, at the existing 40 MHz
control clock. They retain the original camera, motion and save rules. For
Crystal Run, the read-only serial status should show these settings after a
completed present:

| Setting | Required value |
| --- | --- |
| Presented raster and samples | `native`, 76,800 |
| LCD / CPU | 40,000,000 Hz / 240,000,000 Hz |
| Geometry | Hybrid, `geometry_presented: 3` |
| Lighting | Vertex lighting on, corner cache on, `surface_last_present: 32` |
| Jobs and strips | Four projection rows per job; eight display rows per strip |
| Temporal fields | `last_field: -1`; adaptive presentation off |
| HUD | HUDless first; repeat selected poses with HUD on |
| Movement | Original collision; cruise setting 8, then a separately recorded cruise-12 route. Record actual pose speed independently. |

The mesh may use the projection worker only for its joined shading phase; its
actual job count and join time must be read from the completed-frame telemetry.
The renderer's requested toggle is not proof that a worker was used.

| Comparison | Control projection | Mesh projection/shading | RGB565 row worker |
| --- | --- | --- | --- |
| Default equally joined | `projection_parallel_requested: true`, actual jobs present | Joined-mesh image, request true, `mesh_projection_worker_count: 1` on active frames | Same requested and observed state in both arms |
| Serial backend comparison | Request false, actual projection jobs zero | Serial-mesh image, `mesh_projection_worker_count: 0` | Same state in both arms; this is separate from projection |

Inspect `?` before toggling `v` (projection) or `t` (row conversion). Do not
compare a serial control with a joined candidate and describe it as a matched
backend speedup. Count scalar fallbacks separately from active mesh frames.

On a fresh lab Crystal image, `4NJW6A` selects 40 MHz, native, hybrid, cruise 8,
range 64 and the stationary spawn pose. Selecting `A` resets actual pose speed
to zero; `W` selects cruise speed and does not start movement. `?` prints status.
These are selection commands, not a
timing capture by themselves. The lowercase lighting/cache/worker keys toggle
state, so inspect status before using them; do not blindly send a toggle string.
The retained original rollback boots a different presentation and requires its
own documented layout selection before comparison.

Atlas uses the existing save namespace. Record whether a save was restored and
the exact initial camera. The existing two-tap restart menu can establish a
fresh game if the owner chooses; this research does not change that behavior or
repair the separate CAV3/CRY1 mismatch. Crystal/Nightwood controls do not open the
Atlas namespace. Never erase all flash merely to establish a rendering test.

## Stationary and moving sequence

Use the same board, power, clock, firmware toolchain, telemetry cadence and
starting state for A/B/B/A. Decide the warm-up and sample count before observing
which image looks faster. Keep every subsequent completion, including slow
ones, queue drops and missed simulation ticks.

| Segment | Procedure and observations |
| --- | --- |
| Spawn | Select `A`, range `6` (64), hybrid `J`; hold still, then repeat range `7` (128). Record roofs, shading, strips and inputs. |
| Hard H | Select `H`; verify camera near x=62.5, feet=1, z=14.5, heading=1.2881, pitch=0.14, speed=0. Repeat 64 and 128. |
| Shapes | Repeat spawn and H with `K` cubes, `V` wedges, `M` triangulated faces and `J` hybrid. The scene and sample count stay recorded. |
| Full turn | Turn through 360 degrees in each direction. Pause near 45-degree diagonals and inspect thin silhouettes. |
| Pitch | Look to both legal pitch limits (about −0.6 and +0.6 radians). Inspect floor/ceiling overlap and branch readability. |
| Fast crossing | Traverse the branch junction at `W` speed 8 and `S` speed 12; reverse and turn near a wall. Record collisions and response delay. |
| Stationary finish | Hold still after movement. Check that remaining pixel changes cease instead of retaining temporal shimmer. |
| HUD | Use `u` once for the alternate HUD state, verify status, repeat spawn/H. Restore HUDless for the visual walkthrough. |
| Atlas / Nightwood | Use their separately named native images and controls, record starting pose/save, repeat roof/stack and long-view checks. Never substitute the shaped Nightwood fixture for plain Longwood. |

The exact scripted host path is in `shared/workloads.hpp`; the mesh's continuous
96-frame route uses the same original tick/collision functions. Manual movement
is for usability and visual assessment. It does not establish identical timing
work unless the observed camera trajectory and input sequence also match.

## Capture and interpret telemetry

Capture the complete serial text, including the source fingerprint and failed
or incomplete presents. Polling `?` can itself affect scheduling. Use equal
polling cadence across images and keep that cadence in the record. Repeating a
poll of one completed frame is not an additional frame sample. A gap in observed
frame numbers is a sampling gap, not evidence that those frames failed.

After capture, the offline helper reads only an existing file:

```bash
python3 experiments/roofed-rendering-lab-001/tools/summarize_serial.py capture.txt --out capture-summary --expected-samples 100
```

Use `--warmup-observed N` only for a predeclared warm-up of observed samples in
each settings group. The helper preserves all snapshots, counts duplicates,
malformed lines, sampling gaps and declared sample shortfalls, and separates
settings groups. It reports the median and range for small samples rather than
pretending seven correlated presents establish population p95/p99. With 100 or
more observations it adds explicitly labelled nearest-rank p95/p99.

Read these quantities separately:

- **Scalar projection** includes traversal and shading. There is no invented
  split between them. Mesh extraction, clipping, raster and shading have their
  own stage counters.
- **Join, conversion, LCD submit and explicit wait** are separately observed;
  overlapping intervals must not be added as if sequential.
- **Transaction ownership** spans submission to observed completion and can
  include CPU work while DMA has already finished. It is not wire occupancy.
- **Completed interval** is cadence at the application boundary. It is neither
  optical scanout nor input-to-photon latency.
- **Input queue drops, dropped simulation ticks and service-gap high-water**
  describe different failures. A zero input-drop count does not establish smooth
  motion or prompt touch response.
- **Heap minima, largest internal/DMA blocks and stack high-water** must be
  recorded on the actual board. The ELF/static budget is not a runtime peak.

40 MHz remains the control. The existing `8` qualification command is a separate
40→80→40 readback experiment with a limited lease; it is not required for the
first renderer comparison. Keep its result separate and never infer success
from a different CYD, panel or project.

## Rejection and containment

Reject an exact candidate if any RGB565 sample, first-hit record, movement/save
state or strip ownership differs under the matched contract. Reject a mesh
candidate for missing roofs, interior holes, wrong-room occlusion, moving cracks
or objectionable silhouette/fog/lighting differences, even if aggregate pixel
error is small. Keep the known diagonal boundary counterexamples visible.

Reject a performance claim if it depends on dropped bad samples, different
clocks, a reduced world, changed shading, fields counted as full frames, or
host/emulator percentages applied to board FPS. A candidate that repeatedly
worsens the hard poses without a useful owner-visible tradeoff is a failed
speed experiment, regardless of its best pose.

The inherited driver and worker joins contain unbounded waits. A simple timeout
would not prove that borrowed DMA/frame storage is released. This remains an
unresolved mandatory gate and a reason for HOLD; the new packages are controlled
research images, not a qualified fault-recovering firmware release.
