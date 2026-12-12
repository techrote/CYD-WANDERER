# Roofed rendering lab 001 — results and decision

**Draft/HOLD. No board, DevRig, flash, merge, release promotion or cross-repository change.**

This investigation delivers isolated implementations of an exact empty-space
accelerator, a genuinely different surface renderer, and an exact wire-order
conversion experiment. It does not establish a new ESP32 performance winner.
The inherited foreground worker and peripheral waits still fail the mandatory
bounded-wait requirement. Valid target images and successful normal-path
ownership checks do not waive that failure.

The useful result is a source-pinned comparison set with falsifiable hypotheses,
registered visual differences, reproducible host workloads and ESP32 build
receipts. The existing renderer remains the fallback. Camera, collision,
movement, scene construction and save behavior remain authoritative; the known
CAV3 export / CRY1 import problem is unchanged.

Implementation reports and retained failures are pinned separately: [A exact culling](https://github.com/techrote/CYD-WANDERER/tree/db00d4aeb81c4dd968f9c4190cead898efa8349c/experiments/roofed-rendering-lab-001/lane-a), [B surface renderer](https://github.com/techrote/CYD-WANDERER/tree/9079bdd6fe2132716f0a0508b9d0c418a335b1a6/experiments/roofed-rendering-lab-001/lane-b), and [C target/transport](https://github.com/techrote/CYD-WANDERER/tree/fa052afc520bfeab8e1dcceab66aea7344995ee5/experiments/roofed-rendering-lab-001/lane-c). The packaged runtime sources are in [SOURCE-PINS.json](SOURCE-PINS.json); the later evidence commits do not change them.

## Read the results in the correct order

| Candidate | Classification and actual work removed | Host evidence | Decision |
| --- | --- | --- | --- |
| Authentic scalar control | Full native 320×240; original shaped-cell DDA and lighting | Parent verifies original/scalar RGB565, first-hit, movement, scene, save and strip equivalence on 812 Crystal cases | Reference and rollback provenance remain separate from new builds |
| A: empty camera prism | Exact in the qualified domain. Skips axis selection, bounds and occupancy decisions in a certified empty prefix; retains every original floating addition | Median paired projection ratio 0.97519 across 812 Crystal poses; 300 poses slower; pooled p99 30.369→30.391 ms. Atlas and Longwood regress separately | First narrow Crystal comparison to evaluate later; modest, inconsistent host gain, no device speed claim |
| B: surface mesh, serial or joined shading | Different numerical rasterization, with measured edge differences. Replaces volume walking with real surfaces, clipping, coverage and strip depth | Crystal 43-pose ratios: serial 1.09721, equally threaded 1.449. Atlas 284-pose ratios: serial 0.91449, equally threaded 1.04967 | Viable true-3D research backend; Atlas serial has a host benefit, but neither scene establishes an equally threaded speed or consistency win |
| C: wire-order palettes | Exact wire bytes. Removes the dedicated 76,800-pixel byte-swap pass for HUDless native output; preserves guarded ordinary conversion | Crystal conversion-only median paired ratio 0.85042; p99 ratio 2.85116 and 17/256 slower groups | Small, separate work-removal experiment; projection and LCD device benefit unmeasured |

Ratios are candidate/reference: below one is faster. They describe different
declared host populations and must not be plotted as comparable board FPS.
In particular, a conversion-only ratio is not a full-render speedup. All slow
samples remain in the evidence. The deliverable [build matrix](BUILD-MATRIX.md)
contains thirteen separately linked apps; the large Longwood mesh admission
failure is retained without an owner package.

## Baseline authentication and the host-to-board gap

Both original retained apps were checked as bytes, not inferred from a branch
name. All 33 source inputs in each retained receipt match their exact Git
commits. The source trees and independent authentication commands are in
[EVIDENCE-REVIEW.md](EVIDENCE-REVIEW.md) and
[baseline-authentication.json](evidence/baseline-authentication.json).

| Identity | Source commit | Retained app SHA-256 |
| --- | --- | --- |
| Original Crystal Run 023 | `5f83fdabb79e1142f156914df3a00e0077501f34` | `a02114f434c0633997f4d128970c7a819d7012ba57fdff1765c734e5fb373e56` |
| Physically compared scalar DDA | `1e579c617395fd44cb869ee819696d10527cc40b` | `81a6155bca928dd27bdad1b6d58dd1efcf69da56780d17e37082d927785e93b0` |

Recomputing the supplied COM9 hard-H windows gives **435.140→418.676 ms**
projection: **3.78361% lower**, with 1,267,830 logical crossings in both
range-64 windows. There are only seven distinct presents per source, at one
stationary pose, with different console polling cadence across sessions. The
older 336-pose host experiment reported a **59.1528%** median reduction. These
are different populations and environments; the large host percentage did not
transfer to the supplied board observation. No new board timing was obtained.

Scalar range 128 has a separate 420.283 ms median, without a supplied original
range-128 control. The scalar record also contains a 202 ms input-service
high-water and rising dropped simulation ticks despite zero input-queue-drop
increments. Those failures are retained. Transaction ownership, frame
completion, physical scanout and input-to-photon are different quantities.

Clean cloud rebuilds of the historical source produced different app hashes.
The 528-byte size difference was localized to twelve embedded SDK `__FILE__`
paths, each 44 bytes shorter; executable code/IRAM/static-DRAM sizes matched.
That explains a byte difference but does not turn a rebuild into the retained
flashed app. Every new package has its own source and binary identity.

## What the literature changed about the implementation

The full annotated table, memory estimates, counterexamples and licence review
are in lane A's [decision matrix](https://github.com/techrote/CYD-WANDERER/blob/db00d4aeb81c4dd968f9c4190cead898efa8349c/experiments/roofed-rendering-lab-001/lane-a/DECISION-MATRIX.md).
It distinguishes source facts, derived guarantees, engineering inference and
measurement. No external rendering code was copied.

The [Amanatides–Woo traversal](https://www.eecs.yorku.ca/~amana/research/grid.pdf)
supports arbitrary 3D directions, but this renderer's exact-output contract also
includes binary32 addition order and tie behavior. That is why candidate A
replays each addition rather than jumping directly to a mathematically equal
ray/box exit. Its geometric certificate rejects every occupied cell, including
shaped cells whose solid happens not to meet one sampled ray.

[DOOM's BSP clipping](https://github.com/id-Software/DOOM/blob/a77dfb96cb91780ca334d0d4cfd86957558007e0/linuxdoom-1.10/r_bsp.c)
and [plane spans](https://github.com/id-Software/DOOM/blob/a77dfb96cb91780ca334d0d4cfd86957558007e0/linuxdoom-1.10/r_plane.c)
offer ordering and coherence ideas. One vertical clip interval cannot represent
two disjoint openings in the same column. A horizon shift also does not supply
general pitched wall projection. A stacked-sector renderer therefore needs
multiple openings, actual perspective clipping and a depth/overlap resolver.
[Teller's conservative visibility](https://people.csail.mit.edu/teller/pubs/siggraph91.pdf)
can reduce submitted surfaces, but cannot replace their final depth resolution.

The mesh experiment follows the incremental edge-function idea described by
[Pineda](https://people.csail.mit.edu/ericchan/bib/pdf/p17-pineda.pdf), with original
clipping and edge-ownership examples. Full-frame 16-bit depth alone would cost
153,600 bytes, before colour or geometry; an eight-row float depth strip costs
10,240 bytes. A strip renderer fits a more useful memory experiment, although
it repeats geometry work. Sparse octrees, multi-run columns and Hi-Z remain
possible, but their worst cases and storage must repay setup on this scene's
roughly tens of crossings per ray. GPU papers are architectural references,
not ESP32 throughput evidence.

## A — exact empty-prefix acceleration

The retained implementation grows an empty integer-cell prism around the
frozen camera origin, checking each newly admitted face against the real
material grid. It certifies a region once per frame. Each ray advances through
only a conservative interior prefix, then resumes the unchanged scalar
tie/range/shape path. Each axis's additions are replayed in its original order;
logical step totals and shape-check totals are preserved.
Atlas resumes its original array-DDA suffix; Crystal and Longwood resume the
scalar specialization. The reference implementation for each scene is retained.

A nine-direction central-view probe estimates crossings and disables cases
below its threshold. It does not prove profitability. It samples
`u=±0.48`, `v=±0.36`, not the outer native corners. This is only a performance
heuristic; it never establishes emptiness. The positive binary32 error bound,
dimension limit and strict comparison are documented in
[EXACTNESS.md](https://github.com/techrote/CYD-WANDERER/blob/db00d4aeb81c4dd968f9c4190cead898efa8349c/experiments/roofed-rendering-lab-001/lane-a/EXACTNESS.md).

Full byte/witness/state/ownership comparisons pass **812 Crystal + 284 Atlas +
260 plain Longwood cases**. Independent adversaries exercise **2,097,152 rays
per scene**, including diagonal near-ties, range boundaries, grid origins,
thin/stacked fixtures and shapes. Negative controls catch an overbroad empty
certificate and a multiplication shortcut that changes accumulated depth.
The compiler-compatibility successor produces byte-identical strict host
executables in all three scenes.

The authoritative Crystal timing retains 19,488 raw measured samples: two
warm-ups, three repetitions per invocation, interleaved ABBA then BAAB for
each of 812 poses. Median per-pose ratio is **0.9751908**, with **300/812 slower
poses**. The p95 pose ratio is 1.08936; the worst original ratio is 1.81868.
Pooled projection p50 is 8.844→8.485 ms, p95 18.551→17.877 ms and p99
30.369→30.391 ms. The worst observed control and candidate samples are
85.405 and 91.966 ms. These pooled statistics do not describe each pose's gain.

The enabled subset has a stronger median ratio of 0.92232, while disabled
poses have ratio 1.01804 and 220/348 regress. A focused repeat keeps the original
bad samples and finds substantial host variability; the worst original pose
repeats at ratio 1.00727. This is evidence against a robust tail-win claim,
not grounds to discard the original measurement.

The same pinned timing contract was then completed independently for the other
two scenes, retaining **32,544 measured samples across all three populations**:

| Native scene | Poses | Median per-pose candidate/reference | Slower poses | Logical events bypassing scalar decisions |
| --- | ---: | ---: | ---: | ---: |
| Crystal Run | 812 | 0.97519 | 300 | 50.48% |
| Roofed Atlas | 284 | 1.01478 | 181 | 4.65% |
| Plain Longwood Nightwood | 260 | 1.03056 | 187 | 17.75% |

Atlas has no useful prefix in 274/284 poses, and Longwood in 206/260. These are
scene-specific negative speed results. Preserve the exact implementations and
failure evidence, but do not recommend the current accelerator as a general
Roofed renderer replacement. The next culling hypothesis would need to avoid
certificate/setup cost in scenes where very little empty prefix is available;
the frozen candidate was not retuned after observing these results.

The target Session grows by 12 bytes and its frozen Projection by 28 bytes.
The measured Crystal certificate reaches 5,005 material queries; construction
cost is separately recorded. Across the 812-case work census, 371,808,530 of
736,505,196 logical events (50.48%) bypass scalar event decisions, while **zero
floating additions are removed**. That is a work count, not a 50.48% reduction
in total CPU work. The target retains five-instruction repeated
floating-add advance work. An earlier 504-byte macroblock cache and 6,720-byte
X-run representation were slower and are retained as failed hypotheses.

## B — independent real-surface rasterization

The implementation extracts actual exposed cube faces and shaped diagonals,
greedily merges compatible planes, clips in camera space, applies 1/16-pixel
integer edge functions, selects inverse depth in an eight-row strip and shades
the chosen surface through the accepted material and lighting equations.
Collision, scene generation, movement and saves remain unchanged. It has no
restricted yaw, reduced scene, fake roof or temporal reuse.

Crystal uses 3,292 cube or 4,644 shaped descriptors; Atlas uses 525. The 6,144
descriptor arena adds 52,224 bytes. Plain Longwood requires 13,114 descriptors;
the separate 16,384-capacity target exceeds the predeclared lab mesh 96 KiB mode-admission
limit. That resource failure must remain a failure, not be hidden by reducing
the world or raising the limit. The ordinary renderer has a smaller admission
budget; this separate experimental mesh budget is not a measured physical heap
ceiling. Its host implementation remains runnable.

Initial fixed-point coverage produced real T-junction holes. Those failures are
retained. Conservative edge coverage plus a continuous world-face check removes
observed holes on the complete native campaigns. Crystal still has eight extra
boundary hits, while plain Longwood has 188, at most 31 in one pose. Atlas has
none in its 284-case campaign. The worst registered Crystal yaw pair differs at
307/76,800 RGB565 pixels (0.400%), with 217 hit-metadata differences. At that
pose the maximum depth difference is 7.20 cells; a different silhouette in the
full campaign reaches 22.44 cells. Small pixel counts do not imply small depth
errors or owner acceptance.

Four registered real-Atlas image pairs cover spawn, upper overlap, steep pitch
and a yaw boundary. The first three have zero RGB differences in those captures;
the last has 58 RGB differences, 175 hit-metadata differences and a 3.77-cell
maximum depth discrepancy. A zero RGB difference can still coexist with a
different hit-cell witness, so the visual viewer keeps both forms of evidence.

The interior-occlusion check is defined, not universal: it flags missing/extra
hits or depth discrepancies over 0.1 cell outside a one-pixel neighborhood of
reference geometric edges. Zero failures under that metric does not prove
exact occlusion at every boundary. Twenty-four Crystal cases deliberately use
whole-frame scalar fallback because the origin voxel has nonzero material;
shaped voxels can still contain traversable air. Fallbacks stay in the results.

A 96-frame original-tick route has zero observed holes, extra hits and interior
errors, 264 changed RGB pixels in total, and at most 12 per frame. There are 56
extra moving colour transitions where the reference stays unchanged; twelve
stationary ending frames are stable. Reversing face submission in 144 stacked
near-tie adversaries changes no RGB or depth, but thirteen one-pixel witnesses
select an adjacent coplanar X cell. The backend is therefore deliberately
classified as different numerical presentation, with measured bounds on the
tested population rather than an asserted global equivalence.

Caching decoded faces, preparing horizontal-plane divisions once per row and
rasterizing once per eight-row strip improve the serial mesh's median by about
19.6% relative to its initial implementation. It still loses to scalar in
32/43 tightly matched poses (median ratio 1.09721). Reusing the existing worker
for disjoint shading rows improves mesh/mesh ratio to 0.8468, yet the fair
two-threaded comparison loses in 42/43 poses (mesh/scalar ratio 1.449).
This is a successful architecture experiment and an unsuccessful Crystal host speed
replacement; neither statement is a device measurement.

Atlas was therefore measured separately rather than assigned Crystal's result.
Its 284-pose serial cohort has median mesh/control ratio **0.91449**, with
189 faster and 95 slower poses. The equally joined cohort has median ratio
**1.04967**, with 103 faster and 181 slower poses. Excluding the eight synthetic
fixture poses gives 0.92120 and 1.05521 respectively for the 276 production
poses. Both cohorts use ABBA/BAAB, two warm-ups and five retained samples per
invocation: **22,720 measurements total**, with zero failed invocations.

In the equally joined Atlas population, pooled projection medians are
5.052 ms control and 5.284 ms mesh. The mesh's separately measured component
medians are 0.065 ms setup/clipping, 1.184 ms raster/depth and 3.895 ms joined
shading; these are medians of different component distributions, not numbers
to force into an exact additive identity. Join intervals inside projection
are 0.951/0.949 ms. Pooled p95/p99 are 7.714/14.454 ms control versus
8.211/16.579 ms mesh. The worst paired ratio, 1.610, is a real Atlas route at
tick 570 with HUD, not a synthetic fixture. Atlas is worth a later physical
comparison, but a serial host win does not establish a default-worker win.

Cold Atlas extraction is separate: ten successful first renders at its actual
maximum range 48 produce 525 faces after 73,728 axis-cell candidates, with a
host median 1.136 ms and range 0.996–1.453 ms. Twenty warm frames rebuild zero
times and remain byte-stable. A preliminary cold probe requested unsupported
range 64 and failed before rendering; its failure log is retained, and it is
not silently counted as a successful timing sample.

Serial/joined parity covers 1,624 frame pairs, 124,723,200 samples and 73,080
actual host worker jobs. Selected-surface witnesses are taken from the mesh's
real winner data on active frames. The 48 fallback pairs use explicitly labelled
reference-ray witnesses; those pairs remain included in the total. Normal-path
retirement, disjoint rows and main-thread-only service callbacks pass. The
existing target join fault remains unresolved.

The mesh also invokes the acquisition hook during bounded face scans, so its
hook count can exceed the scalar's sixty calls per frame. On target the existing
poll routine throttles actual touch acquisition to eight milliseconds. Host
callback count or callback gap is therefore not an input-service or
input-to-photon measurement.

## C — target, transport and ownership

The installed build is classic ESP32 at requested 240 MHz, 40 MHz DIO flash,
4 MiB flash and no PSRAM: PlatformIO 6.1.19, espressif32 7.1.3, Xtensa GCC 8.4.0
esp-2021r2-patch5, Arduino 2.0.17 / IDF 4.4.7, LovyanGFX 1.2.32. The installed SDK emits `v4.4.7-dirty`; the exact installed sources and precompiled archives are hashed rather than presumed to be a pristine upstream SDK. Source and SDK
file hashes, flags, disassembly and resource descriptors accompany packages.
Nine explicit lambda return annotations fix inherited Atlas/Longwood GCC 8
compilation without changing expressions or strict host code/data.

This profile uses LCD SPI2/HSPI and touch SPI3/VSPI, so they do not share one
hardware bus. Lovyan's installed path uses HAL ownership plus direct register
DMA, rather than the IDF queued-transaction API. The version-specific
[IDF 4.4.7 contract](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32/api-reference/peripherals/spi_master.html)
still informs DMA lifetime/alignment requirements, but later SDK features must
not be assumed present.

The pipeline already overlaps next-strip conversion with the previous DMA.
Candidate C instead adds 1,024 bytes of pre-swapped palettes, doing 512 swaps
at construction and removing a dedicated load/shift/store pass over 76,800
pixels in each HUDless native frame. HUD, menu and unsupported presentation
retain ordinary conversion. **105,984,000 compared wire pixels** match,
including all three native workloads and 24 extra presentation guards.
Double-swap and live-buffer-write negative controls are detected; sixty
released I/O failure cases preserve ownership.

Conversion-only host paired medians are 0.85042 Crystal, 0.81850 Longwood and
0.81225 Atlas. Crystal's summed frame-equivalent conversion median is
41.689→35.208 microseconds, excluding projection and SPI; it has noisy tails,
including 17/256 slower HUDless groups. HUD medians are near one and show no
consistent improvement. These host microseconds cannot scale a COM9 stage.

Full RGB565 payload is 153,600 bytes: ideal wire floors are **30.72 ms at
40 MHz** and **15.36 ms at 80 MHz**, excluding setup, gaps and scanout. The
existing 40→80→40 GRAM qualification and 90-second lease remain intact.
No 80 MHz setting was promoted or presumed safe from another board or project.

## Qualification limits and next decision

The complete workload and raw-statistics rules are in the benchmark contract.
Tests distinguish native samples from old half-resolution or interlaced
presentations, and keep bad samples and failed preliminary candidates. Host
thread/driver doubles check ownership behavior, not SPI timing, caches,
FreeRTOS scheduling, optical scanout or input-to-photon. No hardware emulator
result is presented as device evidence.

The mandatory **no-unbounded-waits gate is not satisfied**. The installed
display command/submit/cleanup paths, touch HAL operations and foreground worker joins can block
indefinitely. Returning after a timeout would release stack-borrowed worker
contexts or live DMA buffers. Lane C records the actual call paths and a
runnable retained-storage counterexample. A proper correction needs stable
job/frame storage and driver error propagation; an outer polling deadline is
insufficient. No hidden reset or unsafe timeout-return was introduced.

Runtime internal/DMA minima, largest blocks, stack high-water, actual CPU/display
clock, completion cadence and input gaps still require an authorized physical
run. Static sizes and validated app headers do not prove physical boot or heap
headroom. The declared mode-size gates are retained, including the rejected large
Longwood mesh target.

The linked target descriptors give these concrete storage costs. The last
column sums the allocated game object, two DMA strips and declared loop/worker
stacks; it excludes SDK/driver allocations, task control blocks and allocator
metadata. It is not measured peak heap or the largest available block.

| Target | Linked Session bytes | Static DRAM bytes | Explicit game + DMA + stack payload bytes |
| --- | ---: | ---: | ---: |
| Crystal scalar | 32,520 | 25,520 | 55,048 |
| Crystal empty prefix | 32,532 | 25,520 | 55,060 |
| Crystal mesh, serial or joined | 84,856 | 25,520 | 107,384 |
| Crystal wire palette | 33,544 | 25,544 | 56,072 |
| Atlas scalar | 28,340 | 25,488 | 50,868 |
| Atlas mesh, serial or joined | 80,672 | 25,488 | 103,200 |

Both mesh shader variants retain the same arena. The linked joined callback
has a 320-byte entry frame, mesh shading 64 bytes and the caller's mesh
projection function 800 bytes. These per-function compiler/disassembly sizes
do not establish the runtime call-chain maximum or stack high-water.

For a later controlled evaluation, compare **new Crystal scalar versus exact
empty-prefix first**, then the independent mesh, then the wire-palette target.
Use the same source-matched scene, 40 MHz, fresh native samples, hybrid shapes,
vertex lighting, range 64/128, both HUD states and the predeclared ABBA route in
[OWNER-EVALUATION.md](OWNER-EVALUATION.md). Do not apply desktop percentages to
expected FPS. Reject A for any exactness failure or repeated hard-pose loss;
reject B for objectionable roofs/branch/contour/fog/lighting differences or a
resource failure; reject C if actual removed work does not repay storage and
complexity. A later improvement must earn its place on that Pareto set.
