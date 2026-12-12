# Frozen benchmark contract — revision 1

## Identity and controls

Research source: `1e579c617395fd44cb869ee819696d10527cc40b`; original control:
`5f83fdabb79e1142f156914df3a00e0077501f34`. The former adds optional scalar DDA,
its witness and provenance support. It is not the later branch tip.

Retained original app SHA-256:
`a02114f434c0633997f4d128970c7a819d7012ba57fdff1765c734e5fb373e56`.
Retained physically compared scalar app SHA-256:
`81a6155bca928dd27bdad1b6d58dd1efcf69da56780d17e37082d927785e93b0`.
Rebuilt images have their own hashes and are never relabelled as these images.

Primary output is fresh native landscape **320×240 RGB565**, 76,800 samples,
no field retention, upscaling or edge-only sampling. Eight display rows per strip;
four projection rows per job; original perspective with focal length 220;
cached vertex lighting and `SurfaceReworked` (32); original palette/material
mapping; no certified scanline spans. HUD off and on are separate named cases.
Visual walkthrough default is HUDless where `Session::bootControl()` supports it.

Clock control: ESP32 240 MHz, configured LCD 40 MHz, 4 MiB flash, no PSRAM.
80 MHz is a separate board/path qualification, not a setting inferred from other
projects. No radio, new save format, partition change or altered collision.

## Mandatory scene and camera population

`shared/workloads.hpp` is the executable input contract. Each record freezes the
scene kind, view, geometry, range, input tick count, interpolation, HUD state and
camera override. Scene/material, camera/game state and exported save hashes are
recorded independently of implementation work counters.

| Population | Required coverage |
| --- | --- |
| Crystal Run | Seven original views, including spawn and hard H (view 6); cube, wedge, triangle, hybrid; ranges 12, 32, 64, 128 |
| Nightwood | Original Nightwood scene build, real built-in views; native exposure flag applied equally to both paths |
| Roofed Atlas | Original overlapping lower/upper passages and Crown Return; lab native gate applied equally |
| Synthetic stacked fixture | Same XZ area occupied by two traversable passages; open edge exposing both, narrow slit, opposing shaped cells |
| Fixed gameplay replay | Original tick at 60 Hz, fixed input sequence, speeds 8 and 12 cells/s on Crystal Run; stationary, high-speed crossing, moving turn and wall contact |
| Camera stress | Full 360° yaw sweep, steep legal pitch −0.6/+0.6 radians, turn near a wall, interpolation alpha 0.37 |
| Ray stress | Axis ties and adjacent representable values, almost-zero direction, diagonal cell boundaries, short range ending at a hit, narrow gaps and shared surfaces |

Synthetic scene edits are host fixtures, not the accepted exploration scene.
They cannot replace real Crystal Run/Nightwood performance evidence. Any backend
fallback is counted and reported. No failed/slow pose is silently excluded.

## Exactness and image evidence

Before timing, each contender declares **exact**, **bounded visual difference**,
or **deliberately different presentation**. Exact claims require byte equality of
all RGB565 samples; first hit, material, face, depth bits and shape flags;
sample count; movement and scene hashes; and native strip ownership. A one-pixel
corruption and a hit-material corruption must make the comparator fail.

Approximate paths retain registered reference/candidate pairs and difference
images. Report changed pixels, maximum channel error and depth/occlusion
counterexamples, plus visual checks for cracks, holes, shimmer, contour, fog and
lighting. A small aggregate error does not excuse a missing roof or wrong room.
Interlaced or temporally reused pixels never count as fresh native frames.

## Timing and resource accounting

Host runs use GCC strict floating point (`-O2 -fno-fast-math -ffp-contract=off`),
one recorded allowed CPU, explicit warm-up and repeated matched ABBA/BAAB order.
Keep raw trials, machine/compiler identity, flags, source fingerprints, actual
sample count, every slower pose and missing sample. p50/p95/p99 use a declared
method; small-sample tails are labelled as such.

Separate representation build, projection/traversal, shading when independently
instrumented, clipping, sort/binning, conversion, worker join, LCD submit/wait,
completed-present interval, input-service gap, queue drops and dropped simulation
ticks. If a stage is fused, report it as fused; do not invent a split.
Instrumentation overhead has its own label and cannot be mixed into normal
timing without disclosure.

Record firmware flash, static internal/IRAM, configured DMA and task storage,
compiler stack estimates, representation capacity and peak host allocation.
Runtime peak internal/DMA free heap, largest blocks, and stack high-water remain
**physical not run** unless a board actually measures them. Emulator reports
must name their CPU/peripheral coverage and omissions.

153,600 payload bytes/frame require at least **30.72 ms at 40 MHz** or **15.36 ms
at 80 MHz**, excluding command/CS/gaps. A transaction ownership lifetime can
include overlapped CPU work; it is not wire occupancy. A completed DMA presents
data to the controller; it is not an optical scanout or input-to-photon measure.

## Ownership and failure contract

No writer may touch a live DMA buffer. Each strip's projection jobs join before
conversion; no output may remain in a retired strip. Queue errors cannot fall
through to overwriting buffers. All active worker joins and transport waits
must be bounded. An inherited unbounded driver contract is an unresolved
mandatory gate and requires HOLD; documenting it does not waive the requirement.
Preserve scalar
fallback and frozen simulation across a frame. Exact contenders must pass both
HUD states and unchanged gameplay/save fingerprints.

The inherited Crystal Run CAV3 export / CRY1 import mismatch stays separate. Host
fixtures may characterize it, but this mission does not repair saves or touch NVS.

## Later manual physical A/B

Use only one isolated candidate at a time, with its supplied app hash, exact
target/partition assumptions and separately preserved original rollback. No
physical operation is authorized by this lab.

For a later owner-authorized test: confirm board/path and 40 MHz; select native
landscape, hybrid, reworked cached Gouraud, four-row jobs, eight-row strips and
matching HUD. Start at spawn, then the hard H view. Compare ranges 64 and 128,
hold still, full-turn, look to both pitch limits, cross a branch at speed 8 then
12, approach a shaped wall, reverse and turn. Repeat A/B/B/A with equal warm-up
and telemetry cadence. Record all completion intervals, service gaps, input
drops, simulation tick drops, heap/stack and visible seams or delayed input.
Use a camera/photodiode only if claiming optical latency. Abandon any candidate
that corrupts output, loses a roof/gap, changes motion/saves, overwrites an owned
strip or repeatedly worsens the hard cases without a useful quality tradeoff.
