# Voxel Surveyor / Relay Mesa

Experimental / Draft / HOLD. The shared C++17 prototype has passed the native
qualification described below. Actual classic-CYD performance, physical touch
and panel presentation remain unqualified. The initial source was preserved on
an isolated branch during a brief execution-environment outage on 8 December
2026; recovery did not replace implementation or testing.

## The game

Drive a small survey rover over a solid terraced mesa, restore four relay towers, return to the launch pad, and survey there to complete. The western ochre cliffs, middle basalt terrace and high crystalline mesa have different real elevations. Two solid causeways cross an impassable tidal cut. Broad ramps permit climbing while cliffs and the quarry prevent direct shortcuts.

Keyboard/pad axes are camera-relative. Action surveys a nearby relay or the return pad; Alternate returns to the most recently restored relay; Brake cancels a target and stops; Recenter centers only the camera. A short world tap selects the visible terrain top and drives directly to that tile. A blocked direct route stops safely and requests a ramp. There is no invisible pathfinder. Tap a nearby relay or use the survey control. Multi-touch is unnecessary. Invalid targets stop previous destination travel. Pause/focus cancellation calls cancelInput(), which clears destination and velocity without advancing simulation. Seeds vary stable material shading; they do not change authored route topology.

## Geometry choice

A 32x32 column heightfield uses 1,024 height bytes and 1,024 material bytes. Each column is solid from sea level to its top. Water/zero height is impassable. The rover has a real 0.42-cell footprint, bounded acceleration, two collision substeps per fixed tick, at most one unit of climbing, and no jumping. Footprint corners cannot straddle a two-height cliff or void.

A dense 32x32x12 occupancy field was considered: 12,288 bytes at one byte per cell, or 1,536 bit-packed occupancy bytes before materials. It would support caves but complicate picking, hidden-surface extraction and rover support. Relay Mesa does not need caves, so the column representation has the stronger initial implementation/resource tradeoff. This is an explicit restricted geometry choice, not a volumetric-voxel claim.

## Projection and rendering

A fixed axonometric projection uses 10-pixel half-width, 5-pixel half-depth and 7 pixels per height. Terrain tops and two visible solid sides are drawn in world-diagonal order. Relays and rover participate in that order, so foreground columns can occlude them. The camera and player interpolate between fixed ticks. Calm mode has no look-ahead or roll; ordinary mode adds only a small velocity look-ahead.

There is no device RGB565 framebuffer. The fixed projected-column cache holds at most 1,024 eight-byte entries. Reference mode recalculates projected columns per row; Balanced and Fast reuse exactly those projections, with identical resolution, geometry, palette and view distance. Fast currently aliases Balanced honestly. All per-mode storage is bounded members and no mode code allocates.

Picking tests top diamonds in reverse paint order; a nearer visible side rejects a top hidden behind it. Small rover/relay marker pixels are not independent pick surfaces. Relay poles are non-solid survey markers, not terrain obstacles. Work counters describe one complete 320x240 frame: terrain column projections (including reference recomputation), projected visible faces, candidate face scanlines and final output pixels. Pixels do not count overdraw. All modes retain a level horizon; no parallax layers move independently.

## Reproducible qualification entry points

From the repository root after the shared contract is present:

    g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror experiments/voxel-tangents-001/isometric/isometric.cpp experiments/voxel-tangents-001/isometric/test_isometric.cpp -o isometric-test
    ./isometric-test

An optional existing output-directory argument writes actual RGB565-derived PPM frames along the ordinary-control route. The fixture uses only public position telemetry and ordinary input axes/actions; it never teleports or mutates completion flags.

The tests cover an independent terrain reachability graph, explicit ramps/causeways/cliffs, full-row/reference/partial-span parity, guard words and invalid bounds, picking and release-tap movement, deterministic replay, a full four-relay and return-pad route, 36,000 long-run ticks, 100 restarts, allocation interception, stationary stability, hostile floating input, world bounds, recovery, and matched host timing distributions. An independently implemented convex-polygon painter verifies all 64,000 interactive picking pixels, including foreground-side occlusion. The two test-only full images are host witnesses, not firmware members.

## Actual native checkpoint

The retained logs in evidence/ record 715 reachable terrain cells, 10,392 bytes
of mode storage, exact 76,800-pixel scalar/cache parity, exact partial-row
parity, 273 visible and 94 occluded top-center picking samples, and the
independent 64,000-pixel picking witness. Ordinary controls restore all four
relays and return to the launch pad in 2,027 simulation ticks with zero
collisions. Ten simulated minutes of traversal and 100 restarts perform zero
intercepted allocations. Idle rendering is stable and pause-like cancellation
cannot resume a retained target.

AddressSanitizer and UndefinedBehaviorSanitizer pass with leak detection off.
LeakSanitizer could not operate under this environment's ptrace boundary; the
actual failure is retained separately and is not a passing leak test.

For the matched opening view, seed103, 320x240, calm, 80 host frames, Reference
and Cached both emit 1,577 projected visible faces and 23,023 candidate face
scanlines. Column projection work is 246,784 versus 1,024. The retained native
log reports total, preparation and row-raster timing separately; these hosted
CPU distributions exclude LCD transfer and do not predict board FPS. Host
contention changes the tails substantially, so there is no board-speed claim.

## Genuine motion and replay

capture_sequence.cpp drives the actual mode through ordinary Input values and
streams RGB565-derived RGB24 rows directly to ffmpeg. No prerecorded camera
path or JavaScript renderer is involved. The route movie contains 340 frames
at 10Hz sampling, 2,037 simulation ticks, four restored relays and the return
completion. It has ten additional neutral transition ticks relative to the
test fixture. Slow and idle movies contain 80 and 20 frames respectively.

Each JSONL trace records float-roundtrip input values, post-tick state, capture
index and actual RGB565 frame hash. replay_trace.cpp replays the recorded values
without consulting route waypoints and checks exact state and every captured
frame hash. The MP4 is a viewing artifact; pixel witnesses use the core hashes
and lossless PNG captures, not the lossy video codec. Media/trace/source hashes
are in the source-bound receipt generated alongside the movies.

## Retained negative findings

The first compile rejected three enum/byte conditional warnings under -Werror;
explicit byte casts corrected them. Static review then found possible speed
overshoot during diagonal steering changes, which is now capped at 3 cells/s.
Out-of-range support-height queries now reject before integer subtraction.
Persistent tap destinations now cancel on invalid target/focus/pause paths.
Independent common-input review identified coalesced release displacement,
invalid-acquisition fence loss, changed modal-row activation and stale queued
commands; those are covered by tests/input_review_test.cpp in the integrated
evaluator. No failed physical run was replaced by a host claim.

No board was accessed or flashed. Actual ESP32 compile/map/flash/runtime heap, LCD colour/orientation, physical touch, input poll gaps, DMA lifetime and board FPS are independent qualification obligations owned by the integrated evaluator.

