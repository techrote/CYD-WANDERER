# Bounded voxel interior research

**GO for a bounded native geometry prototype. Target display and playable
firmware are NOT QUALIFIED. Experimental / Draft / HOLD.**

This is a separate actual 3D occupancy experiment. It is not a fourth mandatory
firmware game, a replacement for either flagship, or a claim that a heightfield
can contain caves. The retained result is a small roofed gallery loop with two
inspection beacons, ordinary controls, collision, a return objective and camp
recovery. The native witness and recordings are reproducible from this source.

## Geometry and limits

The authoritative material field is 20 by 20 by 8 cells, packed at four bits per
voxel: exactly 1,600 bytes. Empty cells are real traversable space. The renderer,
body clearance, roof/floor rays, pillars and beacons read the same field.

The entry hall leads through a low throat into a taller mineral nave, around a
right-angle corridor into a southern gallery, and back through a western return
passage. A slab at y=4 has empty cells at y=3 and y=5; it therefore represents
separate empty volumes below and above the slab. This is independently checked,
together with roofs, a narrow passage, a solid pillar and both solid beacons.

Movement is planar walking at one floor elevation. There are no stairs, jumping,
free vertical flight, streamed bricks or destructive edits. The four-bit
representation could encode sixteen material values; this authored prototype
uses eight palette classes. Roofs and overhangs are genuine voxel geometry even
though the walker remains on the lower floor.

A bounded three-axis DDA visits at most 64 cells per ray and rejects invalid
origins/directions. It casts 160 by 120 perspective rays, then expands each
indexed result to a 2 by 2 display block. The quality tradeoff is explicit.
Pitch changes the actual ray direction and roof/floor intersections.

| Resident storage | Bytes |
| --- | ---: |
| Packed 3D occupancy | 1,600 |
| 160 by 120 indexed image | 19,200 |
| 256-entry RGB565 palette | 512 |
| Native complete Cave object, including state/counters | 21,368 |

The source asserts that the complete object remains within 24 KiB. The target
object compile also evaluates this bound. This is not an ELF/runtime heap receipt
for a fourth firmware image; no such image is delivered.

## Ordinary journey and controls

The controller uses the existing InputRouter with left/right turning, up/down
walking, faster/slower pitch adjustment, Action inspection, Alternate recovery
and Brake stopping. The cave assigns its own meaning to those ordinary inputs;
it does not claim aircraft physics. A single drag contact also drives the walker
and is separately checked. The retained complete journey uses binary keys through
InputRouter. It never sets position, progress, occupancy or simulation ticks.

The pilot follows sixteen authored waypoints, inspects both amber beacons and
returns to the green camp tile. Inspection requires a deliberate Action within
the beacon's bounded radius. Beacons remain solid. Recovery returns to camp and
preserves the discoveries already made. The map-assisted fixture proves control
and traversal behavior, not unaided human discoverability or physical touch feel.

The first archived qualification completed the journey but correctly detected
contact with a solid beacon while the pilot departed diagonally. The corrected
fixture stops beyond each beacon's radius-expanded corner before turning away.
Geometry and collision were unchanged. The witness also deliberately drives into
a wall, proves the body stays outside it, and recovers by an ordinary action.

## Qualification and measurement

The initial corrected native pass at source
[5f108237e7ef3c416ded699a07db62fa3936813c](https://github.com/techrote/CYD-WANDERER/commit/5f108237e7ef3c416ded699a07db62fa3936813c)
recorded 25,555 checks and a complete zero-contact 2,307-tick journey in
[Actions run 48171763732](https://github.com/techrote/CYD-WANDERER/actions/runs/48171763732).
Later captures add a file-open check; the exact delivery's test log is authoritative.

The witness compares 512 rays from four valid origins against an independently
implemented exhaustive voxel/AABB slab oracle. It covers real overhang geometry,
vertical roof/floor rays, hostile coordinates/directions, render-span guards,
actual pitch, pointer input, cancellation, deterministic replay and intercepted
hot-path allocation. Rendering and recording never advance game authority.

At the stationary entry view, that first native run cast 19,200 rays, visited
109,667 cells in total and used at most 19 DDA steps for any ray. The absolute
source bound is 1,228,800 cell visits per frame. These are operation counts,
not Xtensa cycle counts.

The same host run reported preparation p50/p95/p99 of
1,111.465 / 1,145.992 / 1,157.598 microseconds and row conversion of
44.614 / 46.621 / 46.661 microseconds after eight warm frames. It is a single
stationary-scene budget study. It is not a matched renderer speedup claim, a
worst-case scene guarantee, a browser-cadence measurement or device FPS.
The current witness retains all 56 samples, their warmup labels, frame hashes
and work counts in cave-phase-samples.csv.

Floating-point DDA can have a different cost on the classic ESP32. The separate
target-arithmetic receipt compiles the real core and retains its disassembly,
undefined helpers and static compiler stack frames. Static compilation does not
qualify runtime heap, nested task-stack maxima, LCD/DMA timing or sustained input
service. Those gates remain NOT RUN.

## Reproduce native evidence

From experiments/voxel-expeditions-002:

    python tools/build.py host
    python research/volumetric/render_review.py --print-png-base64

The review runner requires Pillow and ffmpeg. It accepts --native and --output
directories. It refuses a stale source/tree, mismatched native receipt, changed
trace or failed native witness before recording.

The capture executable replays every key transition through InputRouter again,
checks every resulting state against the witnessed CSV, and emits actual
RGB565-derived frames. A full ordinary-route MP4 samples six fixed simulation
ticks per displayed frame, approximately 10 frames per simulation second; the
last partial interval is explicitly recorded. This is accelerated offline
generation, not elapsed interactive play or physical displayed cadence.

The output contains four native 320 by 240 PNGs, a labelled atlas, the complete
route MP4, input CSV, raw phase CSV, per-frame state/pixel hashes and a research
receipt. The receipt binds the exact commit/tree, core/controller/fixture and
capture sources, native build receipt, compiler, commands and every output hash.
The optional CAVE_REVIEW_PNG log records expose those same PNG bytes for direct
visual inspection.

No board, serial port, reset or flash operation is used by this research lane.
