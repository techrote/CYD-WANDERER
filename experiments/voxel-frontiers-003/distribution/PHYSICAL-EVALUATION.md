# Physical evaluation matrix — all results pending

**Disposition: Experimental / Draft / HOLD. No physical operation was performed
in this campaign.** Native tests, browser execution, host peripheral doubles,
firmware compilation and image parsing are separate software evidence.

## Identity record

Record candidate Git commit/tree, application/ELF SHA256, package SHA256, mode,
scene, seed, quality, calm/guidance settings, row/projection worker selections,
board label/photo, classic ESP32 chip/MAC, current verified port, flash size,
LCD/touch variant, power source and evaluator/date. Historical COM names are not
current device identity. Preserve an approved recovery image before any later
owner-directed write. Record the actual CPU/LCD configuration used.

| Acceptance item | Aviator | Sideworld | Relay Mesa |
| --- | --- | --- | --- |
| Exact board/MAC/port and image identity | NOT RUN | NOT RUN | NOT RUN |
| Boot and repeated restart, no watchdog/reset | NOT RUN | NOT RUN | NOT RUN |
| 320×240 orientation; RGB565 red/green/blue; no tearing/byte swap | NOT RUN | NOT RUN | NOT RUN |
| Raw touch endpoints, center, drag, release and reacquisition | NOT RUN | NOT RUN | NOT RUN |
| Single-contact controls, BOOT menu and held-release fences | NOT RUN | NOT RUN | NOT RUN |
| All stages/objectives completed by physical ordinary controls | NOT RUN | NOT RUN | NOT RUN |
| Stationary and very slow movement stability | NOT RUN | NOT RUN | NOT RUN |
| Full-frame displayed cadence and input latency | NOT RUN | NOT RUN | NOT RUN |
| Prepare/raster/transfer wait p50/p95/p99 with collection scope | NOT RUN | NOT RUN | NOT RUN |
| Minimum/free heap and largest internal allocation block | NOT RUN | NOT RUN | NOT RUN |
| Worker stack high-water; zero unsafe borrowed-buffer reuse | NOT RUN | NOT RUN | NOT RUN |
| Maximum input poll gap, queue drops and fixed-tick catch-up | NOT RUN | NOT RUN | NOT RUN |
| Twenty restarts / repeated scenario transitions without degradation | NOT RUN | NOT RUN | NOT RUN |
| Ten-minute traversal and recovery, stable heap and operation | NOT RUN | NOT RUN | NOT RUN |

## Mode-specific probes

Aviator: test the original three districts and all five new courses at level, maximum pitch, low clearance, high
altitude, slow/fast cruise and hover. Turn toward a visible pass, contact a real
wall, climb while stopped, and resume. Compare row and projection workers
independently at identical quality/scene/seed/input. Check that menu/focus-like
cancellation requires deliberate cruise reacquisition. Verify ring occlusion,
heading/clearance readings, world bounds and horizon stability. Complete contour legs, hold the inspection viewpoint, and confirm a true stable landing. Check altitude changes and slow heading motion. Visit optional spires and continue/replay the campaign.

Sideworld: test the ordinary Prism route, deep Vault descent/ascent, Foundry
upper route and lower service tunnel. Hold a single directional footer contact
while swipe-jumping and rearming. Check coyote/jump buffering, automatic small
steps, wall/ceiling collision, gate blockage before the third relay, checkpoint
recovery and slow parallax. Complete all five new stages, tall ladders/shafts, passable water, switch-controlled gates and optional archives. Test the upper/lower Aurora routes and both final-vault loops. No invisible floor should bridge real negative space.

Relay Mesa: survey all four relays and return to launch. Test camera-relative
steering, visible-top selection, blocked direct targets, foreground occlusion,
ramps, causeways, edge stopping, STOP/camp controls and repeated reacquisition. Complete all three new areas, gates and optional archives, then return to camp.

## Measurement scope

The serial `?` response gives actual last-frame projection/presentation/raster/
DMA-wait values plus cumulative input-gap/drop/tick counters, free/minimum heap,
largest internal block and worker high-water. Record how samples are collected.
Verbose serial traffic can perturb cadence and input gaps; report that overhead.
Do not infer unobserved percentile tails from a small or sparse sample. Capture
LCD output independently when qualifying displayed frames or tearing.

The ideal payload wire time for 153,600 RGB565 bytes at 40 MHz SPI is 30.72 ms,
before command, setup and other overhead. That is arithmetic about the payload,
not a guaranteed achievable frame rate. Fixed 60 Hz simulation is also not 60FPS.
Report quality changes explicitly: Aviator Fast changes sampling, Sideworld
Fast omits detail, and Mesa Fast currently aliases Balanced.

Use the actual linked resource files for static allocation accounting. A
successful compile and a low static-RAM percentage do not establish runtime
heap margin. A software touch-initialization flag does not establish physical
touchscreen acceptance. Only an owner-directed measured run can change a
physical row above from NOT RUN to an evidence-linked result.

## Bounded progress persistence

Complete a chapter, allow the deferred verified write to finish, restart through normal controls and check entrance resume with retained journal. Inspect the expedition-save telemetry (ready/restored/pending/verified_writes/error). A later owner may qualify power interruption and slot fallback separately; the software Preferences doubles are not physical NVS endurance or power-loss evidence.


## Additional 003 owner evaluation

No board access, port identification, reset, flash or touchscreen acceptance was
performed for this candidate. Historical COM13/COM14 labels do not identify a
present device. Keep the known-good 008 comparison board untouched. Use separate
explicit owner authorization before any hardware operation.

| Candidate check | Procedure | Required observation | Status |
| --- | --- | --- | --- |
| Tideworks one contact | Complete both high and lower return routes; operate both valves repeatedly | Responsive walking, jumping and ladder reacquisition; gates match state; no trapping | NOT RUN |
| Tideworks NVS resume | Export first, save at each station, power-cycle only when authorized | Mechanisms, archives, instruments and safe checkpoint retained | NOT RUN |
| Original campaigns | Repeat a representative flight, Sideworld and Mesa journey | Original completion and recovery semantics intact | NOT RUN |
| Same-scene timing | Match pose/quality/object count and capture separate tick, prepare, raster, transfer and join phases | No host-FPS inference; wall grazing logged separately from compute | NOT RUN |
| Runtime resources | Measure free/minimum heap, largest block, task stack high-water marks and DMA ownership | Actual no-PSRAM margin under prolonged travel and transitions | NOT RUN |
| Roofed Atlas ordinary controls | On a separately authorized research-image board, traverse both levels, all three ladders, both objective orders and the camp return | Steering after pitch, deliberate stop/reverse, visible openings, real roofs, no collisions through decks | NOT RUN |
| Roofed Atlas frame service | Collect ray count, projection/service, raster/transfer and completed intervals in nave, tunnel and bridge views | Exactly30 projection services; input gaps/drops and dropped ticks measured independently of travel | NOT RUN |
| Roofed Atlas CAV3 persistence | Save each instrument and both archive states; use separate namespace and explicit owner-directed restart/power tests | Readback, fallback, prior journals and production campaign namespaces preserved | NOT RUN |
| Roofed Atlas recovery | Exercise held contact through pause, overflow recovery and the two-tap menu restart | Actual release required after invalid acquisition; cancelled restart retains journal | NOT RUN |

The owner should assess readability at native 320×240, comfortable touch pressure,
scene transitions, release/focus semantics and long traversal before any promotion.
Keep known-good images and exported progress for rollback; new browser journals
have an explicit 002 compatibility export for old campaign progress.
