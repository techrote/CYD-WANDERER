# Delivery — Voxel Expeditions 002

**Experimental / Draft / HOLD. Software qualification PASS; physical acceptance NOT RUN.**

The preferred delivered source is **`3a8515308dca8377aa9d3e894c9e65fe1e55ff52`**,
tree **`adc38218988eaed51472ffba251e2d080874919b`**.
[Draft successor PR #3](https://github.com/techrote/CYD-WANDERER/pull/3) remains open
and unmerged. This delivery report and its companion evidence are a later documentation
follow-up. They do not relabel the preferred ZIPs as builds of that later evidence head.

[Exact-source successor CI](https://github.com/techrote/CYD-WANDERER/actions/runs/48186818200)
completed all **14 jobs successfully**.
[Preserved 001 regression CI](https://github.com/techrote/CYD-WANDERER/actions/runs/48186825909)
also completed successfully on the delivered source. The final documentation head has
its own live workflow results linked by PR #3; those are separate from the preferred
archive identity below.

## Download and start

Download the [qualified packages artifact](https://github.com/techrote/CYD-WANDERER/actions/runs/48186818200/artifacts/16230625471).
Extract the outer Actions archive, then extract the complete browser ZIP.
On Windows run **000PLAY.bat**; on other systems open **index.html**.
Choose a game and **Continue expedition**. All original and new scenes are also
available through **Explore any stage**. The evaluator runs from `file://` with
actual embedded C++ WebAssembly and no runtime network, server or extra asset download.

| Inner ZIP | Bytes | Files | SHA-256 |
| --- | ---: | ---: | --- |
| CYD-VOXEL-EXPEDITIONS-002-BROWSER.zip | 30,515,879 | 548 | `fc07c0c628381939835ef07467c658b44c19a164b1040a90d833fd9b481f8e6d` |
| CYD-VOXEL-EXPEDITIONS-002-FIRMWARE.zip | 16,586,927 | 42 | `0e7d5443a7c95c6e82998b5e32431bb6623ca5252845e35798d910a93b2c372b` |

Outer artifact **16230625471**, named
`expeditions-packages-3a8515308dca8377aa9d3e894c9e65fe1e55ff52`,
is **46,172,445 bytes**, SHA-256
`1b015a4c3798ddb0bba333bfac741122604c6400a1b1db82b9aef9931f4c3249`.
GitHub reported an expiry of **2027-03-08 23:27:13 UTC**; retain a downloaded copy.
Git commits and these reports remain distinct from Actions artifact retention.

The parent separately downloaded that actual artifact through the GitHub connector.
Four fresh CI jobs independently downloaded both inner packages, extracted and rehashed
their inventories, checked source/build/ELF/application/media bindings, then executed the
extracted browser. The unavailable local executor was not represented as a local
extraction or interactive play session.

[Operator guide](OPERATOR-GUIDE.md) gives controls, recovery, progress and replay.
[Authoring guide](AUTHORING.md) gives the implementation contracts.
The browser gallery contains **17 actual native movie files**, lossless atlases,
motion probes and **40 ready-to-load controller replay files**. Forty is a file
count, not a claim of forty distinct authored routes.

## Retained games

| Game | Completed successor content | Gameplay and spatial contract |
| --- | --- | --- |
| Voxel Aviator | Five new courses: Basalt Crown, Lantern Archipelago, Aurora Escarpment, Cinder Transit Works, Summit of Quiet; original three retained | Real position, heading, altitude and velocities; two contour legs, a high survey, a held inspection and a settled landing per new course; two optional spires per course |
| Voxel Sideworld | Five new 448–512-cell stages: Glass Strata, Fungal Aqueduct, Counterweight Works, Aurora Causeway, Lantern Engine Vault; original three and Foundry lower service route retained | Actual roofs/voids, ladders, vertical decks, passable water, gates/levers, 11 required relays, five circuits and 16 optional archives |
| Relay Mesa | Copper Delta, Crown Observatory and Signal Foundry plus original area | Height-aware rover, ramps, causeways, real gates, visible-top picking, four relays and return per area; two optional archive sites per new area |
| Roofed voxel research | One native 20×20×8 packed-occupancy cave, valid turn, occlusion, two beacons and return | Bounded native research GO; not a fourth browser or firmware game |

Aviator uses deliberate sector loads with a new entrance and one resident 128×128
height/material field. It does not claim seamless streaming, caves or a glide/lift
model. Pitch changes the real view within approximately ±14 degrees; there is no
forced banking or bob. Nine clearance samples span a one-third-cell radius;
this is not a craft three terrain cells wide.

Contour admission checks an actual segment corridor, projected extent and clearance,
with a bounded speed-integrated travel budget. Inspection requires the actual 3D
viewpoint, heading and 90 ticks. Landing requires the real pad footprint, clearance
at most 3.25, horizontal speed below 0.5, absolute vertical speed at most 0.5,
hover and a 45-tick stable hold plus the landing action. Proximity alone does not finish it.

Sideworld's 11 labelled new route variants represent **10 distinct control sequences**:
Aurora's exploration label intentionally reuses its lower route, which already collects
all three archives; its high-road route is distinct. Four other exploration variants add
actual backtracking. No moving-platform or fluid-simulation claim is made.

The bounded 64-byte versioned/CRC chapter journal retains completion and settings.
Persistent resume starts at an entrance; within-stage checkpoint recovery is separate.
Firmware has two verified bounded records per mode. Actual NVS endurance and power-loss
behavior remain unqualified.

## Exact-source execution and input evidence

| Gate | Observed result |
| --- | --- |
| Native core and integrated witnesses | PASS; Engine 25,003 checks and zero hot-path allocation calls; Aviator core 352,341 checks; Sideworld 83,294 legacy and 229,222 new checks; Mesa 1,975,947 checks |
| Additional game/controller witnesses | PASS; five flight key routes, five pointer routes, optional spires and 70,000-tick contour hold; Sideworld touch 16,220 checks; progress 1,811; actual target adapter 74 with peripheral doubles |
| Sanitizers | PASS with AddressSanitizer, UndefinedBehaviorSanitizer and float-cast-overflow; current CI does not disable leak detection |
| Actual native concurrency | PASS under native and GCC ThreadSanitizer: 5,113 checks, 20 scenes, 180 frame pairs, 228 joined jobs on a second thread; no unsupported-runtime waiver used |
| Direct offline Chromium and Firefox | PASS through the compiled shared game cores |
| Fresh extracted Linux/Windows × Chromium/Firefox | All four PASS, 76 assertions per runtime, all 40 packaged replay files, no runtime network or browser errors |
| Windows launchers | Actual `cmd /c call 000PLAY.bat` smoke passed in both Windows jobs |
| Cross-runtime comparison | 95 captured decoded frames and corresponding states agree exactly across all four runtimes |
| Native/browser comparison | 13 new opening captures agree exactly; this is not an all-trajectory native/browser pixel claim |
| Distribution adversarial checks | 63 package-verifier cases, 24 no-device flash-helper cases, 12 measurement-provenance cases and two source-finalization cases pass |
| Target builds | Three separate classic ESP32 images compile; ELF, image headers/checksums, partition limits and resource descriptors pass independent verification |
| Physical device acceptance | **NOT RUN** |

New keyboard route playback uses actual registered DOM keyboard listeners.
Full pointer-route playback enters the compiled C++ pointer/InputRouter boundary;
separate real scaled mouse/footer/swipe/rearm/menu tests qualify browser mapping.
Scaled DOM LAND taps are checked after a complete approach. Legacy eight-route replay
retains the predecessor's post-routing C++ Input boundary. The ready-made browser
flight files cover mandatory missions; optional flight spires have native Engine-key
witnesses and raw traces, not an additional browser replay set.

The test pilots supply ordinary controls and read public status plus authored route cards
or cues; they do not teleport or mutate objective progress. Their accelerated fixed-step
execution times and guided route durations do not establish human first-play duration,
discoverability or physical feel.

## Actual films and visual review

All films originate in the implementation. Native capture files retain frame hashes;
complete films retain source/input and encoded-file receipts. The full Sideworld films
bind their exact input rows, recorder binary and streamed byte count; Aviator additionally
retains native frame-sequence hashes.

Five complete new flight keyboard journeys and one complete single-contact Basalt
journey include real turns, altitude changes, inspection, landing and a two-second finish
hold. The five keyboard movies last about 45–67 seconds at 30 fps. Separate slow-yaw,
pitch-extreme and stationary probes run at 60 encoded fps. These rates describe the
recordings, not a physical LCD.

The [Basalt approach sheet](aviator/evidence/3a85153-basalt-landing-motion.png) selects
eight decoded frames from the actual recorded turn, traverse and stationary descent.
The [flight review](aviator/evidence/3a85153-media-review.md) records exact timing and
limits. The corrected host recorder preserves every earlier native frame-sequence hash;
different H.264 byte hashes are recorded independently, without deterministic-encoder claims.

| Complete Sideworld film | Actual simulation ticks | Frames at 30 fps | Simulation / encoded seconds | Bytes | SHA-256 |
| --- | ---: | ---: | --- | ---: | --- |
| scene-3-journey.mp4 | 3,768 | 1,885 | 62.8 / 62.833333 | 1,452,570 | `97cc9cc72be9cd911beba31852b3c74ed0990dca13c582b9f5ed7af2cd300e90` |
| scene-7-journey.mp4 | 4,615 | 2,309 | 76.916667 / 76.966667 | 1,652,215 | `2017b9326d4c31dc6bc1aa734ca24e299e7cb865f3b7fbcf216194cbe655afcf` |

Each complete Sideworld movie includes the initial state, every second tick and the final
completion frame. Every recorded trace row agrees with the qualified ordinary Engine-key
journey, and actual decoded frame counts/dimensions/rates pass. Earlier 7.53/9.53-second
motion clips remain labelled excerpts. [Sideworld review](sideworld/VISUAL-REVIEW.md)
separates geometry, motion evidence and untested human pacing.

The roofed-cave recording completes 2,307 ordinary-key ticks, 16 waypoints, two beacons
and return with no contact; it is native research evidence.

## Measured performance and resource envelope

The selected Sideworld reuse optimization reproduces Reference/retained Balanced pixels
with the same 27,604-byte mode. On the delivered source's **AMD EPYC 9V74** host,
CPU affinity 0, four ABBA process groups supplied 256 samples per variant and stage:

| Sideworld stage | Retained Balanced median ms | Selected median ms | Selected p95 ms | Selected p99 ms |
| --- | ---: | ---: | ---: | ---: |
| Glass Strata | 3.01254 | 1.80522 | 1.82680 | 1.89572 |
| Fungal Aqueduct | 3.97443 | 2.59827 | 2.63692 | 2.68216 |
| Counterweight Works | 3.81686 | 2.45543 | 2.49914 | 2.57322 |
| Aurora Causeway | 3.06098 | 1.86976 | 1.91640 | 1.95283 |
| Lantern Engine Vault | 3.86072 | 2.48380 | 2.54349 | 2.59205 |

This is approximately 35–40% less host preparation+raster time in the matched new-stage
comparison. All twenty process-group ratios favor reuse. Raw adverse tails remain:
Fungal selected maximum 3.84704 ms and Counterweight selected maximum 3.56476 ms.
See [the comparison report](sideworld/RENDERING-COMPARISON.md).

Mesa's 120-byte row cache preserves pixels at all 12 tested poses. On that source/EPYC
host, retained/selected median ratios range 1.108–1.188. One p99 gets worse:
Crown Observatory pose 0, 1.189703 to 1.368246 ms. The other source/host measurements
and their negative results remain separately labelled; no host-to-host speedup is inferred.

Aviator's separate **AMD EPYC 7763** phase run retains 3,456 timed records.
Reference/Balanced match in 1,216 compared frames including warmups. The five new-course
Balanced medians are 0.399155, 0.429962, 0.387823, 0.390239 and 0.354701 ms.
Aurora and Summit are slightly slower than Reference; no general reciprocal speedup
or Xtensa cycle saving is established. Fast changes quality explicitly.

The compressed flight image experiment is **NO-GO**: a 49,296-byte candidate accepts
462/480 views and refuses 235 columns; compact row reads take 0.442125 ms median versus
0.094727 ms indexed on this host. The 157,920-byte simultaneous comparison witness is
host-only, not device storage. Dense direct-ray work also remains research: 29 terrain
and 273 sky classifications disagree under the documented margins, and its work is
unequal. Neither experiment replaces the proven production projection.

| Target fact | Aviator | Sideworld | Mesa |
| --- | ---: | ---: | ---: |
| Mode object | 108,624 B | 27,604 B | 10,512 B |
| Actual target Engine | 108,992 B | 27,916 B | 10,824 B |
| Engine plus two DMA strips | 119,232 B | 38,156 B | 21,064 B |
| Plus declared worker/loop stack payload | 131,520 B | 50,444 B | 33,352 B |
| Actual application BIN | 438,704 B | 437,072 B | 422,736 B |
| Space remaining in 1,310,720-byte app slot | 872,016 B | 873,648 B | 887,984 B |

All three link 25,316 bytes of static DRAM and 62,803 bytes of IRAM sections.
The static 384-byte touch queue is already in that static accounting.
Worker and loop stack payloads are 4,096 and 8,192 bytes. Framework/driver/allocator
overheads, actual free/minimum heap, largest block and stack high-water are separate
unmeasured costs. These tables are not runtime heap-margin claims.

The target remains stock classic ESP32, 4 MB flash, no PSRAM, 240 MHz CPU and
40 MHz LCD SPI, with two 5,120-byte DMA strips and no full device RGB565 framebuffer.
Bootloader, partition, OTA boot data, application, ELF, map, resources and verified-port
flash helper are included separately for each mode. Verified write offsets are
**0x1000 / 0x8000 / 0xe000 / 0x10000**. No port was opened and no board was written.

The 153,600-byte full-frame payload alone requires 30.72 ms at 40 MHz, about 32.55
payload-only frames/s before overhead. Fixed 60 Hz simulation and host benchmark
throughput do not establish physical displayed FPS.

## Provenance, adverse evidence and remaining gate

The fresh audit preserves all **19** protected baseline files and all **299**
predecessor files (9,465,023 bytes), passes the original 004 donor witness,
and retains PR #1's 005/006/007/008/010 custody without rewriting those branches.
The original 001 evidence head remains
`bbc8293f35d3035cc28ba1631884af53911c07aa`;
its actual delivered binaries remain bound to
`f6bffcf0a5f635e6dd6e3819a9bf587491f6a629`.
The independently downloaded original archive retains its 21,984,892-byte size and
SHA-256 `36a4d19c2451d43b0931d10d0e0d094b647137adb38e5d10c5e6b5e93dc2f3d9`.

The failed `32687be0` strict recorder compile, older Windows inventory/recording
corrections, rejected research and unfavorable timings remain in
[FAILURES.md](evidence/FAILURES.md) and source-bound reviews.
That failed run is not advertised as a complete movie/package delivery.

Execution used exactly the three requested specialists, with parent integration and
independent review. The unavailable local environment was replaced by real CI execution,
not invented local build, browser or hardware claims. Donors remained read-only; no
merge, baseline promotion, production release, scheduling or physical operation occurred.

For later owner-directed hardware acceptance use
[PHYSICAL-EVALUATION.md](distribution/PHYSICAL-EVALUATION.md):
verify current board/port/image identity, touch/rearm/menu behavior, slow-motion feel,
LCD contrast/tearing, sustained displayed cadence, free/minimum heap, stack high-water,
DMA/input gaps, transitions, recovery and NVS behavior. Every physical result remains
**NOT RUN**. The software delivery is ready for review and offline play under **HOLD**.

Machine-readable identities are in [DELIVERY.json](DELIVERY.json);
the full [package verification](evidence/package-verification-3a85153.json),
[lineage audit](evidence/lineage-3a85153.json),
[thread review](evidence/threading-3a85153.json) and
[cross-runtime receipt](evidence/browser-cross-3a85153.json) preserve their exact scopes.
