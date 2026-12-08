# Voxel Game Tangents 001 — implementation and qualification report

**8 December 2026 · Experimental / Draft / HOLD**

The experiment produced three playable game architectures: three-course
first-person heightfield flight, three-stage occupancy-based Sideworld traversal,
and a terraced isometric survey expedition. All use actual C++17 simulation and
render cores in native witnesses, embedded WebAssembly and independently built
classic ESP32 firmware. The strongest next full-game direction is Sideworld;
Aviator has the greatest visual impact but a materially larger memory requirement;
Relay Mesa offers a useful compact, calm alternative.

The parent integrated the shared platform and independently reviewed the work
of exactly three actual specialists, one per tangent. The requested five-hour
window was a planning horizon, not an elapsed-time claim. Source checkpoints,
measured experiments, corrections and final package qualification constitute the
delivery; no idle time or physical results are implied.

## Status and evidence boundaries

| Obligation | Result and evidence |
| --- | --- |
| Playable primary games | Aviator has three courses with five objectives each. Sideworld has three stages and a separate complete lower Foundry route. Ordinary inputs complete every retained challenge. |
| Third architecture | Relay Mesa has an authored 32×32 terrain, four relays, return objective, depth-aware picking and restart. |
| Shared implementation | Browser calls the same mode and Engine C++ implementations through a small WASM bridge; JavaScript handles DOM/pointer/Canvas presentation only. |
| Native correctness and sanitizers | Per-mode witnesses, Engine, common input review, single-contact Sideworld routes and actual ESP32 adapter with peripheral doubles pass. Source-bound logs are retained. |
| Real browser execution | Firefox 153 and Chromium 151 passed 28 checks and 8 complete ordinary-input routes, offline with zero HTTP(S) requests or console/page errors. Extracted package execution is separately recorded. |
| Target compilation | Three pinned classic ESP32 builds pass; exact application/bootloader/partition/ELF/map and compiler resource receipts are retained. |
| Original baseline | All 19 original tracked files are byte-identical. The original 004 witness passes on a fresh copy of its exact donor plus its unchanged complete patch. |
| Physical CYD | **NOT RUN**: LCD, touch, real displayed FPS, heap margin, DMA/input timing, stack high-water and on-board transitions remain owner evaluation. |

The original complete software CI run is
[48139159741](https://github.com/techrote/CYD-WANDERER/actions/runs/48139159741).
Its core checkpoint is `ba9fcb8f2466be1a0a30761788c8f627c84e3ec5`, tree
`6c23906ac47ad37df7ea9a7822b9438891e15060`. Delivery packaging and final
qualification may be later commits; each ZIP's `SOURCE.json` supplies its exact
candidate and each compiled target's full input map. Original build contexts and
dirty flags remain honest. The packager verifies those input bytes against the
claimed delivery commit rather than rewriting earlier receipts.

The preferred delivery is the clean f6bffcf0 build from successful
[run48146207444](https://github.com/techrote/CYD-WANDERER/actions/runs/48146207444).
That workflow passed native/sanitizer, Linux Firefox/Chromium, all three firmware,
strict packaging and Windows jobs. The exact delivered browser ZIP passed all
28 checks and 8 routes in Windows Chromium 151 and in Firefox 153 after download
and independent extraction. Its seven raw canvas scenes are pixel-identical
between the two browsers and all eight final route states agree. The batch
launcher success is command-dispatch smoke evidence, distinct from actual
browser gameplay qualification. [DELIVERY.md](DELIVERY.md) binds the selected
ZIP hashes, source tree, readback verification and final evidence.

## Intake, donors and preservation

The protected base is CYD-WANDERER
`c6e517f8e944f3591f6745862ce76149a28e50f5`, tree
`cfc56b7b7d3bf795530629806908d99768811f01`. Root `src/walk.hpp` and
`direct-visions` remain archived experiments. This work lives entirely under
`experiments/voxel-tangents-001/`, plus its isolated GitHub qualification workflow.
It does not alter the finished CYD-WANDER product or the original VISI 0NS checkout.

| Read-only source | Exact identity | Use |
| --- | --- | --- |
| CYD-VISI 0NS | `8a5cab55e814993361ba0aa3724746eacaa110a4`; tree `a 62b742774930d1bab8452b8bf31e7031a1d53cd` | Native voxel-space height/material, horizon occlusion and baseline source reference; original 004 host reproduction |
| CYD-WANDERER PR1 | `32f692c7a0603531149393045bf985794d2f3ec7`; tree `f2018302eec4bcdc331430c48b094fc3df78bf0a` | Live 007/008 heading and 010 true-pitch work inspected; older PR prose was not treated as the newest source |
| Amber Rift branch | `69d3be9dae2cb960f6c99d2cdbf5acb4e69e5f3e`; tree `766e792c667d74358d60673738536315751c19ba` | Earlier side-ravine, signed-throttle and eased-yaw approaches inspected |
| CYD-WANDER | `e376edd06ef5416a61dbdeb195a496d0c8812784`; tree `64c07900c501678b578cdc1d8e7889460d765ac7` | Nine display/compute contract files copied verbatim with per-file SHA256 and Git blob identities |

[Intake identities](evidence/intake/source-identities.json),
[protected-file audit](evidence/intake/protected-baseline-audit.json),
[vendor manifest](vendor/SOURCES.json) and [terrain notice](aviator/NOTICE.md)
retain exact attribution. Original code has no newly asserted blanket public
license. Third-party notices accompany the distributions.

The original 004 patch and host witness are verified by their original hashes
before reproduction. The fresh witness passed both stock-entrance pixel
comparisons, fixed-rate travel, left/right arcs, one-shot reverse, reciprocal
transfers, existing loader generations, stock-menu isolation and the unchanged
101,376-byte arena. This establishes preserved host behavior. It does not
reproduce physical flash/boot or timing on the owner's stock image.
The [baseline receipt](evidence/baseline/reproduced-receipt.json) records every
compiled patched input and confirms the donor remained unchanged.

Historical 005 measurements in PR1 are context for stock streaming and parallel
computation. They are not transferred to these new renderers as a performance
claim. Historical COM9/COM13/COM14 identities were never treated as device access
or authorization. No physical operation occurred.

## Playable architectures and representation decisions

### Voxel Aviator

Aviator is a bounded survey craft with Q16 world position, real altitude,
heading, forward/vertical velocity, acceleration limits, eased yaw and fixed 60 Hz
ticks. Its vertical thrust is intentionally arcade-like; it does not simulate
aerodynamic lift or stalls. The pilot can hover, turn while stopped, climb over
a ridge, choose a pass, descend into a valley and set cruise speed. Ground
clearance is queried against a conservative craft footprint. Terrain contact
stops cruise before penetration and leaves ordinary climb/turn/resume recovery.

Amber Rift Airways has canyon terraces, a side ravine and mineral spires.
Crystal Tidelands has separated islands, broad water and crystalline summits.
Foundry Skyline uses industrial plateaus, sheds and chimneys as solid terrain
columns. Each course has five non-solid aerial survey volumes, discoverable
guidance, untimed completion and continued free flight within world bounds.
There is no scripted route in the game. The test pilot only produces ordinary
control values.

The camera yaw follows the actual flight heading. The HUD reports real heading,
altitude, forward speed and footprint clearance. Climb control also drives a
bounded perspective pitch of ±14 degrees, using the inspected 010 inverse camera
transform. At level, a 176-pixel source focal length preserves native 320-column
sampling. At pitch extremes, a roughly 140–143-pixel source lens provides the
necessary overscan. The nearest-source remap has a small explicit detail cost at
nonzero pitch. The default view has no forced roll or bob; a roll approximation
was not retained because it added an unqualified comfort/rendering tradeoff.

The scalar Reference and corrected-reciprocal Balanced paths use identical
height/material data, 320×240 indexed imagery and a 96-cell far bound. Depth
steps are half a cell near the craft, then one and two cells farther away.
Column horizons occlude farther terrain and survey markers. Fast doubles depth
steps and therefore changes sampling quality. The heightfield cannot represent
caves, arbitrary overhangs or bridge undersides; industrial structures are not
misrepresented as hollow volumetric buildings.

Resources are bounded:16,384 height bytes, 8,192 packed material bytes and a
76,800-byte indexed image, with total mode storage 108,564 bytes. Sequential
preparation remains available. The optional joined projection executor owns no
scene state and writes disjoint columns; all work joins before markers, rows or
scene replacement. Native thread and ThreadSanitizer witnesses retain exact
pixels, counters and authority state.

See [Aviator implementation and evidence](aviator/README.md).

### Voxel Sideworld

Sideworld explicitly compared a one-height-per-column cross-section, packed
solid/empty occupancy and bounded run lists. The selected 192×64 four-bit
occupancy costs 6,144 bytes and permits real caves, ceilings, platforms, bridges
and gates. Each nonzero material cell is solid for both rendering and collision.
A heightfield collapse would incorrectly fill 530, 3,921 and 3,520 intended void
cells across the three stages. Run lists could represent those spaces but add
editing/capacity complexity without a demonstrated need in this small world.

The robot has horizontal acceleration/deceleration, gravity, jump buffering,
coyote time, automatic small steps and substepped AABB collision. Ceiling,
wall, grounded and falling states refer to the actual occupancy. Restoring the
third relay removes actual gate cells during an authoritative tick. Checkpoint
recovery preserves discoveries and is optional on complete ordinary routes.

Prism Cut is a forgiving mineral-cliff introduction with 8 cells of meaningful
vertical travel. Mycelial Vault descends 18 cells, 144 screen pixels, into a real
chamber and climbs out. Relay Foundry has a 15-cell upper traversal and a 22-cell
lower service-tunnel route. The latter is complete traversable negative space
with a ceiling and exit ramp; a missed upper jump does not require teleporting.

Visible front cells and exposed top/side extrusion derive from occupancy.
Decorative distant silhouettes have no collision and are explicitly separate.
All layers share the interpolated camera; calm mode removes independent distant
parallax. The complete mode occupies 9,120 bytes and renders requested row spans
directly without a device framebuffer or per-cell/per-frame allocations.

Single-contact control was exercised through the real Engine router: one held
LEFT/RIGHT footer contact retains direction while an 18-game-pixel upward swipe
requests a jump. Returning within 6 pixels of the initial contact rearms the
next edge. Four complete native touch routes pass against an independently
driven ordinary-input reference. Physical resistive-panel ergonomics remain a
separate acceptance task.

See [representation decision](sideworld/DESIGN.md) and
[Sideworld qualification](sideworld/QUALIFICATION.md).

### Relay Mesa

Relay Mesa uses a 32×32 solid-column heightfield with real ramps, cliffs, quarry
and two causeways. The rover has a 0.42-cell footprint, bounded speed, two
collision substeps per tick and one-height climbing allowance. Four relays and
a return-to-launch survey provide a complete loop. A terrain graph independently
finds 715 reachable cells.

A fixed axonometric projection draws column tops and two visible sides in
diagonal depth order. Rover and markers participate in that order. Picking
tests visible top diamonds in reverse paint order and rejects a top hidden by
a nearer side. A tap requests direct steering; it does not silently pathfind
around cliffs. The player chooses ramps and causeways. STOP, invalid target,
pause and focus cancellation clear retained destinations.

The world stores 1,024 height and 1,024 material bytes. A fixed 1,024-entry,
eight-byte projection cache brings the complete mode to 10,392 bytes. Reference
recomputes projections per row; Balanced reuses them with identical output.
Fast honestly aliases Balanced. The opening-view projection count falls from
246,784 to 1,024 while preserving 1,577 visible faces and 23,023 candidate face
scanlines. General 3D occupancy was considered but brings hidden-surface and
picking complexity that this terraced expedition does not need. No cave or
arbitrary volumetric claim is made.

See [Relay Mesa implementation and evidence](isometric/README.md).

## Shared platform, controls and lifecycle

The common layer is deliberately small: deterministic Input, fixed ticks,
read-only status, frame preparation, row spans, settings and resource counters.
Each mode retains its own geometry, collision and projection strategy. There is
no forced conversion between an occupancy cavern and a flight heightfield.

Engine owns one active mode in a placement-constructed union. Firmware compiles
one selected mode per image; browser/native can switch among all three.
Authority remains singular. `beginFrame` fences mutations before preparation;
projection work joins before row workers run, and row work/DMA release precede
the next authoritative command. Display service hooks only acquire/queue input.
They never advance world state. Failure paths release partially allocated
startup buffers and use sequential fallback if the optional worker is unavailable.

Simulation runs at 60 Hz independently of presentation. Catch-up is capped at 8
steps per call and records dropped ticks; a one-second backlog executes 8 and
records 52 dropped steps. Camera/player interpolation uses the same fixed-step
history. Host refresh rate and more simulation steps are never labeled as
displayed FPS. Input queues and resource storage are fixed-size.

The shared router handles one captured pointer, held/released keys, drag/tap
discrimination, modal row capture, invalid acquisition and release fences.
Scene/mode/reset operations cancel old controls. The actual physical adapter
keeps the last valid release coordinates, bounds raw touch calibration, queues
input while rendering and dispatches only after the frame has joined. BOOT is
debounced after startup and opens the menu. Its reset-time bootloader function
is left untouched. The pinned XPT2046 `begin()` result means software setup,
not an electrical presence test.

The browser uses contained 320×240 coordinate mapping, including letterbox
offsets. Its 16 MiB WASM memory and host-only RGBA image are explicitly not device
memory requirements. All game decisions and RGB565 row output come from C++.

## Correctness, playthrough and motion evidence

| Witness | Actual scope and result |
| --- | --- |
| Aviator core |259,065 assertions;60,000 hostile traversal ticks; zero intercepted core allocations; three complete courses with zero route contacts |
| Independent flight geometry |3,567 footprint assertions;1,237 ring projection points within 4 output pixels;38,526 sampled line-of-sight marker pixels with zero leaks under a 1.5-unit conservative margin |
| Joined flight projection |1,788 assertions and 1,728 joined jobs with exact pixels/counters/state; separate ThreadSanitizer run passes |
| Sideworld core |83,293 assertions;36,000 long-run ticks; geometry/negative-space, ceiling/wall/ground, guard/span and reference/cache witnesses pass |
| Sideworld single contact |16,220 checks through Engine.pointer/advance; three primary routes plus lower Foundry tunnel finish with one held direction and repeated swipe-jumps |
| Relay Mesa |715-cell reachability graph;76,800-pixel reference/cache equality; all 64,000 interactive picking pixels agree with an independent polygon oracle;36,000 ticks and 100 resets with zero intercepted mode allocations |
| Engine integration |25,003 checks including all complete routes, catch-up/drop accounting, scene switches, reentrant preparation fences, borrowed-buffer ownership and allocation failure |
| ESP32 source with peripheral doubles |73 native and 73 sanitizer checks compile actual setup/poll/dispatch/loop and Engine/pipeline with LCD, touch, allocator and worker doubles; this does not qualify real FreeRTOS or DMA |
| Matched renderer comparison |896 exact Reference/Balanced frames and 128 exact Mesa Balanced/Fast alias frames; authority remains identical |

Bounds witnesses include negative/outside indices, malformed floating inputs,
invalid spans, sentinels, clipped rows, world edges and extreme flight poses.
These are bounded independent tests, not an exhaustive proof of every possible
state. Flight marker margins/tolerance deliberately exclude ambiguous silhouettes.

| Ordinary-input completed route | Fixed ticks |
| --- | ---: |
| Amber Rift Airways |1,102 |
| Crystal Tidelands |1,330 |
| Foundry Skyline |1,135 |
| Prism Cut |1,335 |
| Mycelial Vault |1,335 |
| Relay Foundry upper route |1,343 |
| Relay Foundry service tunnel |1,359 |
| Relay Mesa native route |2,027 |
| Relay Mesa recorded/browser route, including 10 neutral transition ticks |2,037 |

The browser suite exercises real DOM keyboard and pointer listeners, release
fences, scaled touch at two viewport widths, letterboxing, hover/cruise/stop,
pause/reset, per-mode settings, 45 replacements and all 7 exact reference/cache
images. Full routes replay ordinary post-routing inputs through the real C++
WASM bridge. They do not set position or completion flags. Most checks use a
deterministic clock; a separate 700 ms check exercises ordinary animation callbacks.
Blur qualification dispatches the actual browser event and does not claim an
operating-system window-focus test or human touchscreen acceptance.

Both browser engines agree on all 8 final statuses and trace digests. The
downloaded Chromium CI artifact's seven web files are byte-identical to the
locally qualified bundle, including embedded WASM. The native/WASM image witness
recovers exactly equal RGB565 values for 64,000 non-HUD game pixels; exported
RGB888 channels differ by at most one from floor/nearest rounding.

The [actual visual atlas](evidence/browser-firefox/comparative-atlas.png) keeps
native pixels. Native movies include all 3 flight courses and Mesa route/slow/idle;
Sideworld supplies gameplay, descent/ascent and slow-camera sequences. Recorded
video is sampled at 10 Hz from 60 Hz simulation, not measured device cadence. Mesa's
idle sequence has one unique frame hash. Trace replay checks exact state and
capture hashes independently of the original waypoint fixture. Lossy movies
are viewing artifacts; lossless images and core hashes carry pixel evidence.

## Matched computation experiment

The retained final benchmark uses Intel Xeon Platinum 8370C, GCC 14.2, C++17,
`-O2`, no fast-math and disabled FP contraction. Seven scenes each own three
identical-authority Engine instances. Seed is `0x12345678`, interpolation 0.5,
two ticks per frame, 8 warmup and 120 retained frames. Quality execution order
rotates every frame, with 40 observations in each position. Preparation and
240 actual RGB565 row calls are timed separately. Hashes, parity checks, file
output, ticks, transfer and pacing are outside the render timers.

The following triplets are **p50 / p95 / p99 milliseconds of host computation**.
They do not include LCD/DMA transfer or establish board FPS.

| Scene | Reference | Balanced | Fast |
| --- | ---: | ---: | ---: |
| Amber Rift Airways |0.587 / 1.025 / 1.437 |0.642 / 1.074 / 1.710 |0.475 / 0.943 / 1.751 |
| Crystal Tidelands |0.395 / 0.805 / 1.200 |0.452 / 0.937 / 4.327 |0.356 / 0.735 / 1.742 |
| Foundry Skyline |0.472 / 0.777 / 1.342 |0.508 / 0.792 / 1.010 |0.400 / 0.718 / 0.914 |
| Prism Cut |2.465 / 3.891 / 5.108 |0.817 / 1.433 / 2.063 |0.787 / 1.379 / 1.648 |
| Mycelial Vault |3.216 / 4.192 / 6.940 |1.260 / 1.740 / 4.599 |0.732 / 1.081 / 1.699 |
| Relay Foundry |3.065 / 4.133 / 4.909 |0.982 / 1.351 / 2.454 |0.922 / 1.573 / 2.622 |
| Relay Mesa |5.431 / 7.666 / 10.621 |0.949 / 1.812 / 2.759 |0.926 / 1.657 / 3.522 |

Median paired Reference/Balanced ratios are 0.943, 0.907 and 0.948 for Aviator:
the corrected reciprocal was slower on this host. Sideworld ratios are 2.958,
2.572 and 3.097; Mesa is 5.828. Those latter variants preserve exact images and
show useful computational savings within this run. Which flight arithmetic is
best on Xtensa still needs same-scene physical comparison. Fast changes pixels
in all 120 retained frames of every Aviator/Sideworld scene, so its timings are
explicit quality tradeoffs. Mesa Fast has the identical algorithm and pixels.

The first sequential-block benchmark misleadingly reported Mesa Balanced at
5.99964 ms and its identical Fast alias at 2.11916 ms. The interleaved result gives
0.948703 ms and 0.925963 ms medians, with paired median ratio 1.03355. The apparent
2.83× algorithmic gain is rejected. Shared-host tails remain noisy: paired
ratio p95/p99 are 1.712 / 2.434 and the run recorded 235 involuntary context switches.
The two benchmark generations also differ in retained sample count and hash
timing scope, so their absolute values are not a before/after speedup.

Scene reset/construction p95 ranges 0.945–1.435 ms for Aviator, 0.061–0.099 ms for
Sideworld and 0.043 ms for Mesa on this host. Those resets include each mode's
initial Balanced preparation; they do not measure allocation or a transition
between different mode types. Tick p95 spans 0.373–1.003 microseconds, while
clock-pair p95 overhead is 0.022 microseconds and is not subtracted. Tiny tick
measurements should be read with that scope and shared-host variability.

[Complete phase tables](evidence/benchmarks/REPORT-TABLES.md),
[raw frame samples](evidence/benchmarks/frame-samples.csv),
[reset samples](evidence/benchmarks/reset-samples.csv) and
[source/command receipt](evidence/benchmarks/receipt.json) are retained. An
independent audit recomputes 189 percentile values and verifies order counts,
20 source hashes, 9 artifact hashes, 2,688 frame records and 2,688 reset records.

## Exact target resources and firmware disposition

All three images use the stock 240 MHz classic ESP32,40 MHz LCD SPI, 4 MiB flash,
ILI9341 and no PSRAM. Two DMA-capable 5,120-byte strips implement bounded stock
streaming. The physical board pin assignment is retained in the explicit adapter.
Row computation can use the joined worker or sequential fallback. Aviator's
projection worker is independently selectable; sequential projection is default
and Reference forces scalar projection.

The following numbers come from the preferred clean-CI delivery's actual linked
Xtensa ELF and binary files. The earlier local build is retained separately:

| Resource, bytes | Aviator | Sideworld | Relay Mesa |
| --- | ---: | ---: | ---: |
| Mode storage |108,564 |9,120 |10,392 |
| Selected-mode Engine allocation |108,856 |9,412 |10,684 |
| Two DMA strips |10,240 |10,240 |10,240 |
| Startup Engine + DMA payload |119,096 |19,652 |20,924 |
| Engine + DMA + explicit 4,096 worker and 8,192 loop stacks |131,384 |31,940 |33,212 |
| Static DRAM sections |25,176 |25,176 |25,180 |
| IRAM sections |62,803 |62,803 |62,803 |
| Delivered application binary |411,216 |407,920 |404,720 |
| Earlier local application binary, retained separately |411,520 |408,224 |405,024 |
| First OTA application slot |1,310,720 |1,310,720 |1,310,720 |

These are categorized values, not a claimed total remaining heap. Static
linker RAM is distinct from dynamic game allocations. Additional RTOS task
control blocks, semaphores, driver DMA descriptors/state, allocator metadata,
alignment and runtime transients need physical measurement. The native
multi-mode Engine size is 108,872 bytes; the WASM build reports 108,856 bytes.
Target single-mode Engine sizes above are decoded from an ELF-embedded compiler descriptor rather than inferred from
the host ABI.

The CI applications are 304 bytes smaller than the local builds despite identical
production input maps. Actual ELF/map comparison identifies eleven changed
framework string pools: the CI build-path prefix is 27 bytes shorter, totaling
297 bytes, plus seven bytes less linker fill. Extracted nonempty string sequences
match after that prefix substitution. All other allocated-section sizes and the
RAM/resource contracts match. These are distinct firmware binaries, with distinct
ELF/application digests and address literals; no machine-code identity is claimed.
The [complete comparison and reproducer](evidence/package-final/ci-packages/firmware-context-comparison.json)
retain both contexts and account for the full delta.

Target stack-usage files bound the game's own row path, with deepest inspected
call payload around 352 bytes excluding RTOS/library spills; this is not a
substitute for physical worker high-water. Input queue 384 bytes is included in
static ownership accounting. There is no per-tick/projection/row allocation.
Startup failure paths and worker fallback are covered with actual source and
peripheral doubles.

At 40 MHz, the ideal wire payload time for 320×240×2 bytes is 30.72 ms before command
and other overhead. That arithmetic is neither an achievable FPS guarantee
nor a measured frame time. Physical evaluation must measure complete displayed
frames, render phases, transfer waits, input gaps and simulation drops together.

The firmware distribution includes per-mode application, bootloader, partition,
matching ELF/map, resources, build receipts and pinned `boot_app0.bin`. Offsets
are explicit: bootloader 0x1000, partitions 0x8000, boot_app0.bin 0xE000 and
application 0x10000. Every application fits the actual first OTA slot. The verified-port helper defaults to local checks only; an
owner-chosen later write requires explicit mode, port, expected MAC, classic-CYD
board label, pinned esptool and typed confirmation. No physical command was run
while creating or testing these packages.

## Independent review and retained negative findings

Review found concrete defects and measurement traps; corrections are retained
with affected regressions rather than erased from the record.

| Finding | Correction / retained consequence |
| --- | --- |
| Collected flight rings could cover the next landmark | Surveyed volumes dissolve. Independent projection misses fell from 16 to 0; before images/report remain. |
| Fixed wide pitch source lens reduced level detail | Adaptive source lens preserves native level sampling and supplies only needed pitch overscan. Earlier atlas is retained. |
| Sideworld relay housing blocked intended stair clearance | Corrected real occupied cells; ordinary upper and lower routes now finish. Rejected geometry log remains. |
| Input release displacement, stale modal commands and invalid acquisition fences | Shared router and physical release handling corrected; independent input review and actual adapter witnesses cover them. |
| Sideworld direction footer could not jump with one contact | Captured footer direction now supports repeated upward swipe-jumps; complete touch routes and browser pointer tests pass. |
| Worker/mode replacement authority could be entered during preparation | Engine activates the frame fence before prepare; reentrant mutation tests reject changes until joined completion. |
| Local LeakSanitizer could not run under ptrace | Actual failure retained; local ASan/UBSan rerun with leak discovery off plus explicit allocation witnesses. CI runs the default sanitizer lane. |
| Local Chromium sandbox/runtime constraints | Retained as an environment limitation; genuine CI Chromium execution and independently downloaded artifact supply its evidence. |
| ELF parser initially rejected flash descriptor with WA section flag | Corrected using actual DROM address/section semantics; initial parser failure retained, final independent ELF parsing passes. |
| Identical Mesa quality aliases appeared 2.83× different | Replaced speedup inference with an interleaved matched experiment; both old and new raw results remain. |
| End-of-browser source drift could leave CI exit 0 | Narrow finalization fix now makes default CI fail; injected drift regression retains failed report/exit 1. Existing browser receipts preserve their original script identity. |
| Package-only hashes could omit or mislabel helper/media inputs | Complete inventory, exact source maps and renamed-copy maps now bind auxiliary files as well as compiled outputs. |
| Shared scratch disk filled during optional copied fixtures | Completed artifacts remained intact; disposable successful fixture copies are cleaned after receipts. Aborted optional attempt is recorded, not counted as a pass. |

A transient Firefox compositor screenshot timeout is also retained. Its unchanged
subsequent suite passed; the failed attempt is not silently relabeled as a game
or browser success. Package tests include malformed paths, duplicate/case-colliding
entries, symlinks, corruption, omitted source/output bindings, firmware image and
partition mismatches. Flash-guard tests inject all serial interactions and prove
that default validation makes zero subprocess/serial calls.

## Owner evaluation and development ranking

**Sideworld is the strongest candidate for a full game.** Its compact occupancy
gives meaningful vertical design and real negative space while leaving much more
explicit RAM headroom than flight. Forgiving movement, checkpoints, the lower
Foundry route and one-contact jumps provide a concrete expansion pattern. Next
work should prioritize actual touch feel, larger readable landmarks, pacing and
authored stage variety after board timing/heap acceptance.

**Aviator is the strongest visual continuation of the native heightfield lineage.**
It creates actual route choice through terrain with continuous altitude and
heading. The remaining risk is its 108,564-byte mode arena, about 106.0 KiB, plus indexed projection work,
not whether it is a real controllable game. Physical equal-scene scalar versus
reciprocal and sequential versus joined computation should determine defaults.
Keep stable horizon, conservative clearance and relaxed objectives; larger worlds
or dramatic banking should wait for measured margin and usability evidence.

**Relay Mesa is a useful compact calm expedition architecture.** Its visible-top
picking, height-aware movement and cache are reusable. The current single world
is a substantive vertical slice, with less content breadth than the primaries.
Terraced surveying, small route puzzles and resource expeditions fit its solid
column restriction. Caves or stacked interiors would require a different world
representation rather than decorative claims.

Reusable mechanisms include single-authority frame fencing, bounded row/DMA
ownership, release-safe single-contact controls, fixed-step interpolation,
exact-source package receipts, independent geometry/pixel witnesses and
interleaved quality comparisons. Rejected heightfield collapse for caves,
unmeasured roll, noisy sequential speedup claims and monolithic on-device
all-mode residency should remain experimental or omitted until evidence changes.

The [physical matrix](distribution/PHYSICAL-EVALUATION.md) is deliberately all
NOT RUN. It asks for board/MAC/image identity, LCD orientation/colour, real touch
calibration/releases, ordinary complete playthroughs, slow/idle comfort, frame
time and input latency, minimum/free heap/largest block, worker high-water,
DMA/input gaps and repeated transitions. The firmware already exposes scoped
telemetry for those tests. Only later owner-directed measurements can fill those
rows. This delivery authorizes no merge, baseline promotion, physical operation
or transfer into CYD-WANDER/CYD-VISI 0NS.
