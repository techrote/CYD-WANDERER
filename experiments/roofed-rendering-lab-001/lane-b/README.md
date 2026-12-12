# Independent native surface renderer — final research result

**Draft/HOLD.** This is a working, independently implemented native 320×240 roof
renderer, with isolated ESP 32 build targets and runnable host artifacts. It is
**approximate at some boundaries**. The tests below measure its differences;
they do not establish a universal error bound. No board, DevRig, hardware
emulator, flash, promotion or save migration was used.

The useful result is a real surface/depth alternative that preserves the scene,
360° steering, variable pitch, collision, material/lighting equations, wedges,
triangles, roofs and stacked passages. It removes DDA traversal work, but the
extra geometry/raster work prevents a performance-win claim. The optimized
serial mesh has a median paired host projection ratio of **1.097 versus scalar
DDA**. Sharing its shading rows improves that backend's own median by about
15.3%, yet the fair two-thread comparison is **1.449 versus equally threaded
scalar DDA**. Atlas is a separate result: its full 284-pose serial mesh/scalar ratio is **0.91449**, while equally joined rendering is **1.04967**. Device throughput and consistency remain unmeasured.

Current runtime source is public commit
[`f0a900e203e4637c278364235f9fdef39a9852ea`](https://github.com/techrote/CYD-WANDERER/commit/f0a900e203e4637c278364235f9fdef39a9852ea),
local `0b3b1a9d65dd578a98b84fd925ce6f0a5e2f162c`, exact tree
`1c2f28ce777e59a160a2d5cdf1b0b24b9753673e`. The optimized serial checkpoint is
retained at public
[`c62a30a70f0056e81139533f0137b473a11d7735`](https://github.com/techrote/CYD-WANDERER/commit/c62a30a70f0056e81139533f0137b473a11d7735),
local `3bd25e528e565010560b7dc19990b4251f091e26`, tree
`c0ff779757f185429b3b6c4c3fbdd7869bc210ea`. Later report files do not change those
candidate source identities.

## Implementation and representation decision

`CAVERN_SURFACE_MESH=1` extracts faces from the authoritative material grid,
including actual shaped triangular prisms. Equal-material coplanar cube faces
are greedily merged; shaped faces retain their diagonal plane and triangular
floor/ceiling boundaries. Camera-space near/frustum clipping precedes 4-bit
subpixel integer edge functions. An eight-row stripe stores floating reciprocal
forward depth and a 16-bit winning face id. The selected world surface is
shaded through the original material, fog and corner-light functions. All
76,800 native pixels are fresh; there is no temporal reuse, interlace, half
resolution, substitute geometry or camera restriction.

The quick representation comparison measured these face counts:

| Scene/representation | Naive exposed faces | Greedy face descriptors |
| --- | ---: | ---: |
| Crystal cubes | 10,608 | 3,292 |
| Crystal wedge/triangle/hybrid | 14,581 | 4,644 |
| Roofed Atlas | — | 525 |
| Original short Nightwood | — | 4,053 |
| Mandatory plain Longwood | — | 13,114 |
| Separately labelled Longwood ShapeLab | — | 15,298 |

A single floor/ceiling pair at each horizontal location fails the stacked
fixture mathematically. Stacked sectors/portals remain possible, but were not
implemented or declared viable: they need explicit overlapping openings,
visibility clipping and depth rules. The surface route reused the authoritative
scene topology directly and had a small, measurable memory representation.
This is an engineering choice from the representation bake-off, not a measured
claim that every portal renderer is slower.

[EXAMPLES.md](EXAMPLES.md) contains reproducible projection, near clipping,
edge ownership and floor/ceiling overlap examples. The implementation is
original; no external engine code was copied. The mathematical edge-function
approach is described by [Pineda, 1988](https://people.csail.mit.edu/ericchan/bib/pdf/p17-pineda.pdf).
[Laine and Karras, 2011](https://research.nvidia.com/sites/default/files/pubs/2011-08_High-Performance-Software-Rasterization/laine2011hpg_paper.pdf)
describe related separation of setup, coverage and shading on GPUs; their GPU
throughput results are not applied to ESP 32.

## Matched quality and failure evidence

The frozen shared workloads retain native output, source scene/camera/movement,
interpolation, ranges, HUD states, geometry modes and shading. Actual mesh
winner/material/axis/cell/depth witnesses are compared independently with the
public scalar ray oracle; comparing only shader colors would hide occlusion
errors. The negative control detects both an injected RGB565 bit and an injected
hit material while the reference witness and scene remain unchanged.

| Full campaign | Frames / native samples | Mesh-active / fallback frames | Missing hits | Extra boundary hits | Interior occlusion errors |
| --- | --- | ---: | ---: | ---: | ---: |
| Crystal | 812 / 62,361,600 | 788 / 24 | 0 | 8 | 0 |
| Roofed Atlas | 284 / 21,811,200 | 284 / 0 | 0 | 0 | 0 |
| Plain Longwood, cap 16,384 host build | 260 / 19,968,000 | 260 / 0 | 0 | 188 | 0 |

The interior classifier uses the oracle's 3×3 geometric-edge neighborhood and a
0.1-cell depth threshold. Boundary errors are retained separately, not discarded
as successful samples. The complete campaign has 2,398 / 790 / 1,428 samples
with at least one first-hit metadata difference for Crystal / Atlas / Longwood.
These are finite observations over repeated deterministic poses, not independent
statistical trials or a universal quality guarantee.

Crystal's 24 fallback cases are explicitly listed in
[fallback-cases.csv](evidence/final/fallback-cases.csv): view 3, geometry 1/2/3,
t180, all four ranges and both HUD states. Their origin voxel has nonzero
material; a shaped voxel can still contain traversable air. They are not face
capacity failures and were retained in quality/timing accounting. Other
unsupported rasters, invalid origins or arena overflow also select the original
renderer for the entire frame. A forced cap 16 test falls back in all 16 smoke
frames and reproduces reference RGB565 exactly.

Two registered counterexamples deserve particular attention:

- **Case 734**, exact yaw pi/4: 217 first-hit metadata differences, 307 changed
  RGB565 pixels, 56 depth differences above 0.0005 cell, maximum depth delta
  7.19963026 cells. There are no hit/miss differences.
- **Case 800**, the original high-speed route after 90 simulation ticks: only 7
  RGB/depth pixels differ, but the largest depth delta is **22.4428978 cells**.
  The error lies on a silhouette; sparse RGB differences do not imply a small
  world-depth error. Captures retain the same source state, scene, save, RGB and
  full selected-hit hashes as their authoritative benchmark rows. Engine ticks
  and elapsed capture ticks are separate metadata fields.

Reversing face submission in the near-tie stacked adversaries changes no RGB,
material, axis, depth or diagonal flag, but changes 13 adjacent coplanar hit-cell
X labels, at most 1 per pose. Exactly equal reciprocal depth retains the earlier
face. Fixed-order stationary repeats remain stable. The original top-left
coverage alone had real T-junction holes; those failure results are retained.
The current conservative edge candidate band plus continuous world-face check
removed missing hits in the tested campaigns, while retaining a0.00002-cell
boundary tolerance and the counterexamples above.

The continuous 96-frame walkthrough uses the original 60 Hz tick/collision code,
six ticks per capture, branch crossing, steering, pitch−0.6/+0.6 and two collision
events. Source and candidate movement/scene/save hashes match. It has zero
holes, extra hits or interior occlusion errors;264 changed RGB565 pixels in
total, at most 12 in one frame, and 56 additional moving color transitions where
the reference color stayed constant. The final 12 stationary frames are stable.
The labelled 10 fps video is a host capture presentation, not device frame rate;
lossless PNG/raw RGB565, rather than MP 4 compression, are the image oracle.

## Work removed, costs retained and memory

Selected work counters show a genuine change of algorithm, with additional
raster work stated explicitly:

| Native pose, range 128 | Scalar DDA cell steps | Strip face tests | Triangle submissions | Fragment candidates | Boundary checks |
| --- | ---: | ---: | ---: | ---: | ---: |
| Spawn cubes | 1,285,456 | 98,760 | 8,338 | 154,301 | 20,287 |
| Spawn hybrid | 1,294,615 | 139,320 | 10,262 | 175,051 | 25,902 |
| Hard H hybrid | 1,275,608 | 139,320 | 6,972 | 181,169 | 17,947 |
| Stacked upper hybrid | 818,138 | 1,680 | 274 | 151,560 | 1,244 |

Every mesh-active frame still shades 76,800 native pixels. A face test, fragment,
DDA step and shader evaluation have different costs; these counters are not
interchangeable cycle estimates. The current implementation scans face bounds
for every strip and can shade/rasterize substantial overlap. Worst-case work
remains proportional to face count times strip count plus covered fragments.
No new hierarchy was added after the measured shading experiment.

First-use extraction and geometry-change rebuilds are included separately from
Session/configuration setup. Ten repeated transitions per geometry measured
median host build costs of 4.356 ms initially,4.701 ms for wedges,4.712 ms for
triangles,4.493 ms for hybrid and 4.512 ms returning to cubes. The largest retained
build sample was 16.142 ms. Each extraction scans 290,304 axis-cell candidates;
100 intervening warm frames performed zero rebuilds and preserved RGB bytes.
These are small-sample host costs, not target startup estimates. Atlas first extraction, measured separately over ten valid range-48 runs, has median 1.136 ms and maximum 1.453 ms for 73,728 axis-cell candidates. Twenty warm Atlas frames rebuilt zero times. One initial Atlas cold probe requested unsupported range 64 and failed before a frame; that setup failure is retained and was corrected to 48, independently of the timing campaigns.

Default face capacity is 6,144. Descriptors/bounds use 36,864 bytes; the
320×8 floating-depth/16-bit-winner stripe uses 15,360 bytes, for 52,224 bytes of
additional arena. Extraction reuses the inactive indexed image for its largest
4,032-byte mask. Capacity, packed coordinates and 16-bit identifiers have static
preconditions; there is no dynamic renderer allocation. Final host sizes are
Cavern 84,752 / Session 84,864 bytes for Crystal, and Cavern 80,568 / Session 80,680
for Atlas. Target object sizes differ slightly by ABI; target package receipts
are authoritative for those values, compiler, flash, IRAM, stack frames and
partition assumptions. Runtime free/minimum heap, largest block and stack high
water remain unmeasured until a later board run.

Plain Longwood needs 13,114 faces; cap 16,384 uses 113,664 arena bytes and has a
144,960-byte host Session. The target's98,304-byte **post-link mode-storage
admission** in
[`cavern_resources.py`](../../voxel-frontiers-003/tools/cavern_resources.py)
rejects that large profile. Actual linked target Cavern storage is 144,848 bytes, exceeding the budget by 46,544 bytes; target Session is 144,952 bytes. The linked image is 484,832 bytes, but no owner package is issued. This budget is separate from the ordinary renderer budget and from a measured hardware heap limit. This is not a measured boot or malloc failure; the
limit was not raised. The exact runnable Longwood host binary and rejected
real-target build evidence are retained. A regular-capacity fallback frame must
not be charted as mesh performance.

## Host performance and joined shading

The cached serial implementation removes repeated face decode and ray setup,
reuses horizontal-plane divisions within a row, and transforms/clips faces once
per owned eight-row strip rather than twice for the four-row service quantum.
Old/new RGB and actual-hit witnesses match across all 812 Crystal cases.
The optional `CAVERN_MESH_SHADE_WORKER=1` path reuses the existing joined worker
only after strip depth selection. Geometry/winner/lighting data stay immutable;
shader caches and output rows are task-local. The caller alone reduces counts
and services touch after each four-row batch. No new task or queue is created.

Each tight Crystal campaign uses 43 poses, per-pose ABBA+BAAB ordering, two warm-ups per
invocation and five retained samples. That is 1,720 total retained samples,
860 per backend,20 per pose/backend. Caller CPU 4 and worker CPU 5 are pinned.
All invocations and outliers are retained; none of the four Crystal campaigns failed.

| Matched host comparison, B/A | Median of per-pose projection ratios | B faster / slower poses |
| --- | ---: | ---: |
| Cached serial mesh / initial guarded mesh | 0.80395 | 42 / 1 |
| Cached serial mesh / serial scalar DDA | 1.09721 | 11 / 32 |
| Joined mesh / equally joined scalar DDA | 1.44910 | 1 / 42 |
| Joined mesh / current serial mesh | 0.84680 | 43 / 0 |

The fair two-thread campaign's stage distributions are below, in host wall ms.
They mix 43 poses; use the per-pose table for pose-specific comparisons.

| Stage | Scalar p50 / p95 / p99 | Mesh p50 / p95 / p99 |
| --- | --- | --- |
| Projection total | 5.397 / 7.435 / 12.359 | 8.271 / 11.728 / 21.733 |
| RGB565 conversion | 0.039 / 0.120 / 0.470 | 0.040 / 0.109 / 0.765 |
| Geometry setup/clipping | fused with traversal/shading | 0.630 / 1.004 / 1.425 |
| Raster/depth | fused with traversal/shading | 3.442 / 4.935 / 7.765 |
| Shading, including joined wall interval | fused with traversal/shading | 4.087 / 6.303 / 12.217 |
| Worker join wait, contained in projection | 0.917 / 2.209 / 6.251 | 1.020 / 2.489 / 7.679 |
| Projection + conversion | 5.446 / 7.550 / 12.406 | 8.330 / 11.887 / 22.375 |

Stage percentiles cannot be summed. In the mesh-only worker comparison, the
joined path's p99 projection was 16.221 ms versus 15.159 ms serial, and retained
worst intervals were 142.397 ms versus 48.827 ms. The lower medians therefore do
not establish better tail consistency. Wall times include shared-host scheduling
and cannot assign an outlier's cause. At 20 observations per pose, nearest-rank
p99 is simply that pose's maximum; it is not a reliable population-tail estimate.

[results.json](evidence/final/results.json),
[timing-by-pose.csv](evidence/final/timing-by-pose.csv),
[timing-stages.csv](evidence/final/timing-stages.csv) and
[work-counters.csv](evidence/final/work-counters.csv) retain the complete compact
summary. The raw bundle also retains the earlier full 812-pose ABBA/BAAB timing
campaign before optimization, including all 19,488 samples. Its dirty receipt
flag arose from other worktree files; every recorded compiled source hash
matches committed 50fab81. Final clean-source rebuilds reproduce both timed
threaded binaries byte-for-byte.

## Atlas performance decision, kept separate from Crystal

Atlas has 525 extracted faces, so its performance was measured independently
across all 284 frozen cases. Each serial or equally joined comparison retains
11,360 samples (5,680 per backend), using the same two warm-ups, five samples
per invocation and per-pose ABBA+BAAB. Both campaigns have zero failed
invocations. The 276 real-scene cases and eight synthetic stacked cases are
also separated to avoid treating the smaller fixture as a production shortcut.

| Atlas population | Serial mesh/scalar paired ratio | Equally joined mesh/scalar paired ratio |
| --- | ---: | ---: |
| All 284 cases | 0.91449 | 1.04967 |
| 276 production-scene cases | 0.92120 | 1.05521 |
| Eight synthetic stacked cases | 0.67344 | 0.87831 |

Serial mesh has lower per-pose medians in 189/284 cases; equally joined mesh in
103/284. The worst joined ratio is 1.61032 at production route t570 HUD case 281.
The joined median projection is 5.052 ms for scalar and 5.284 ms for mesh. Mesh
stage medians are 0.065 ms clip/setup, 1.184 ms raster/depth and 3.895 ms joined
shading interval. Worker join, already contained in projection, is 0.951 ms
scalar / 0.949 ms mesh. Joined p95/p99 projection is 7.714/14.454 ms scalar versus
8.211/16.579 ms mesh. Serial p50/p95/p99 is 7.035/10.439/12.322 ms scalar versus
6.351/9.755/11.662 ms mesh. These are host wall measurements, not board estimates.

This profile supports a later matched Atlas board A/B, especially for the
floor/roof-heavy views, while providing no equally threaded host win or better
tail-consistency proof. Shading remains the largest mesh stage; there is no
justification to automatically add a new hierarchy to the frozen candidate.
The source stays f0a900e. No Crystal speed ratio is borrowed for Atlas.

Actual Atlas registered captures include spawn case 18, upper-room overlap
case 66, steep case 138 and worst-metadata yaw case 182. The first three have no
RGB differences in those captures (138 has one hit-cell metadata difference).
Case 182 has 58 RGB differences, 175 hit-metadata differences and a maximum
3.7712369-cell depth delta. Every capture joins the full Atlas benchmark's
state, scene, save, RGB and selected-hit hashes.

## Ownership, delivery and remaining gates

The real-host-thread test covers all 812 cases at both four-row and eight-row
quanta:1,624 paired frames,124,723,200 RGB samples and 73,080 worker jobs.
RGB and actual mesh-hit hashes are equal. The 48 fallback pairs use the labelled
reference-ray witness. There are no scene/save/state mutations, acquisition
callbacks on the worker, or retained jobs on retired strips. Final source
Crystal/Atlas quality runs also preserve all prior serial RGB/selected-hit
hashes; plain Longwood serial does likewise. Six host GCC 14 compatibility
comparisons—three scenes, serial and joined—produce byte-identical whole
objects across the nine explicit-return-type annotations needed by target GCC 8.

Warm Crystal mesh hook counts are 60/835/1176 depending on face count versus 60 for scalar; Atlas mesh uses 60/184.
Actual target touch acquisition still passes through the existing 8 ms throttle;
callbacks are not equivalent to physical samples. Host callback gaps, LCD wire
math, host rendering intervals and the preview video are not device FPS,
measured input gap, optical scanout or input-to-photon. LCD submit/wait and actual
projection/conversion join telemetry are in the target, but board values are
**NOT RUN**. No tile sort is performed.

The inherited target executor and LCD driver contain indefinite waits. A timeout
cannot safely release a still-borrowed stripe. Normal joins and host retirement
are qualified; bounded target recovery remains a mandatory **HOLD** gate.
Reference fallback and save behavior remain intact, including the separately
known CRY1/CAV3 issue. No claim is made that the research resolves that issue.

Independent targets in `experiments/voxel-frontiers-003/platformio.ini`:

- `cyd-cavern-crystal-run-lab-mesh` and `...-lab-mesh-parallel`;
- `cyd-cavern-atlas-lab-mesh` and `...-lab-mesh-parallel`;
- `cyd-cavern-nightwood-lab-mesh-large`, explicitly resource-admission HOLD.

Actual Xtensa compile/link, admission, image and package checks pass for the
four final f0a900e targets below. This does not certify physical boot, runtime
heap/stack high water or display/input behavior.

| Target | App bytes | App SHA-256 |
| --- | ---: | --- |
| Crystal serial | 490,912 | `752fd1d408193d473d559186158e45d9098b8b3e8bcbf928c6544d0c970158a9` |
| Crystal joined | 491,904 | `7d1af0e7dc58f9d300b9f1281d88c6162ca59296064923322bf1d721a5eef728` |
| Atlas serial | 505,680 | `b9b324db4d592ddcde6ef00031009cd887d75a7f7b5d3661b17466ae71d9aabb` |
| Atlas joined | 506,624 | `259aface44fa30f99630ea5cfc8066d363af3448439e2e044d0cfa6b37f151eb` |

Actual target Session/Cavern sizes are 84,856/84,752 bytes for Crystal and
80,672/80,568 for Atlas. Both declare two 5,120-byte DMA strips, a 4,096-byte
worker stack and 8,192-byte loop stack. The Crystal explicit game+DMA+declared
stack payload is 107,384 bytes. The joined Crystal shading callback's linked
entry frame is 320 bytes; meshShade is 64 bytes, shadeSurfaceVertexLit 176 bytes,
and projectMesh 800 bytes. These entry frames are **not** a transitive stack
peak or proof of physical margin. Full compiler/source/partition receipts and
supplementary stack/disassembly audits accompany the target packages.

Use app-only packages and their exact receipts/partition assumptions. Original
Crystal Run 023 rollback is app SHA-256
`a02114f434c0633997f4d128970c7a819d7012ba57fdff1765c734e5fb373e56`.
The physically compared scalar rollback/control is
`81a6155bca928dd27bdad1b6d58dd1efcf69da56780d17e37082d927785e93b0`.
Neither historical binary is claimed to be rebuilt byte-identically here.

For a later owner-approved board test, test the exact accelerator before this
approximate backend if image preservation is the priority. Within this lane,
Atlas mesh is a useful first geometry/roof check because its 525-face scene fits
comfortably within the descriptor cap; then require the full Crystal spawn/H,
shape/range/pitch and movement matrix. Hold 40 MHz,240 MHz CPU, native landscape,
HUDless, vertex lighting/cache on, SurfaceReworked 32 and four-row jobs. Both
supplied Crystal and Atlas lab profiles request projection parallelism at boot;
inspect requested and actual job telemetry before using `v`. Compare joined
mesh with equally joined scalar, and keep the serial comparison separately.
Never qualify 80 MHz by this host result or bypass the existing clock lease.

Abandon or revise this candidate if new legal poses produce interior holes,
cracks or unstable occlusion; if sparse silhouette changes are unacceptable to
the owner; if target memory/stack/queue evidence fails; or if matched board
completion/input-gap distributions do not justify the extra complexity. The
next algorithmic hypothesis, if owner interest remains, is reducing repeated
strip face setup; it is not implemented or counted as a delivered gain.

## Reproduction

From a checkout containing this lane's report tools:

```sh
python3 experiments/roofed-rendering-lab-001/lane-b/run_host.py --out /tmp/rooflab-crystal --full --threaded --scene crystal --cpu 4
python3 experiments/roofed-rendering-lab-001/lane-b/run_host.py --out /tmp/rooflab-atlas --full --threaded --scene atlas --cpu 4
python3 experiments/roofed-rendering-lab-001/lane-b/run_host.py --out /tmp/rooflab-longwood --full --scene nightwood --cpu 4
python3 experiments/roofed-rendering-lab-001/lane-b/paired_pose_bench.py --a /tmp/rooflab-crystal/scalar.bin --b /tmp/rooflab-crystal/mesh.bin --out /tmp/rooflab-paired --threaded
```

Omit `--threaded` for serial comparison. The runner records full flags, compiler,
source hashes, commands and failures. The host thread test requires Linux
CPU 5 for its worker; choose an available caller CPU. No emulator was used or
claimed to model ESP 32 caches, SPI DMA, touch buses, FreeRTOS or the LCD.
[REPRO.md](REPRO.md) lists exact standalone math/thread/shape/rebuild/capture
commands, binary custody, raw-bundle layout and the initial sanitizer limitation.

## Historical checkpoints retained

**Initial source 2bc1cc0:** plain subpixel top-left coverage produced modest-looking
RGB differences but real T-junction holes:5 at spawn,38–41 at H and 3–5 interior
errors at steep pitch. The original 102–120 changed-pixel observation was not a
quality acceptance. `evidence/checkpoint1/initial-edge-failures.csv` preserves
that failure. The preliminary `mesh_compare.cpp` reference timer included mesh
setup before disabling the backend; its timings are inadmissible for A/B claims.

**Guarded source 50fab81:** conservative continuous-face edge validation removed
the measured missing hits; registered images and the first matched timing
campaign were checkpointed before optimization.

**Cached source 3bd25e5/publicc 62a30a:** face/row caches and one setup per owned
stripe preserve all 812 prior RGB and selected-hit outputs. Cached performance
and counterexamples remain recorded independently of the later worker variant.
