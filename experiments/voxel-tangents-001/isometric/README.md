# Voxel Surveyor / Relay Mesa

Experimental / Draft / HOLD. Source recovery checkpoint, initially preserved during an execution-environment outage on 8 December 2026. This checkpoint is not a passing build or a physical qualification claim. The first local compile of the initial source found three enum/byte conditional warnings under -Werror; the corrected source and tests must be executed after recovery.

## The game

Drive a small survey rover over a solid terraced mesa, restore four relay towers, return to the launch pad, and survey there to complete. The western ochre cliffs, middle basalt terrace and high crystalline mesa have different real elevations. Two solid causeways cross an impassable tidal cut. Broad ramps permit climbing while cliffs and the quarry prevent direct shortcuts.

Keyboard/pad axes are camera-relative. Action surveys a nearby relay or the return pad; Alternate returns to the most recently restored relay; Brake cancels a target and stops; Recenter centers only the camera. A short world tap selects the visible terrain top and drives directly to that tile. A blocked direct route stops safely and requests a ramp. There is no invisible pathfinder. Tap a nearby relay or use the survey control. Multi-touch is unnecessary.

## Geometry choice

A 32x32 column heightfield uses 1,024 height bytes and 1,024 material bytes. Each column is solid from sea level to its top. Water/zero height is impassable. The rover has a real 0.42-cell footprint, bounded acceleration, two collision substeps per fixed tick, at most one unit of climbing, and no jumping. Footprint corners cannot straddle a two-height cliff or void.

A dense 32x32x12 occupancy field was considered: 12,288 bytes at one byte per cell, or 1,536 bit-packed occupancy bytes before materials. It would support caves but complicate picking, hidden-surface extraction and rover support. Relay Mesa does not need caves, so the column representation has the stronger initial implementation/resource tradeoff. This is an explicit restricted geometry choice, not a volumetric-voxel claim.

## Projection and rendering

A fixed axonometric projection uses 10-pixel half-width, 5-pixel half-depth and 7 pixels per height. Terrain tops and two visible solid sides are drawn in world-diagonal order. Relays and rover participate in that order, so foreground columns can occlude them. The camera and player interpolate between fixed ticks. Calm mode has no look-ahead or roll; ordinary mode adds only a small velocity look-ahead.

There is no device RGB565 framebuffer. The fixed projected-column cache holds at most 1,024 eight-byte entries. Reference mode recalculates projected columns per row; Balanced and Fast reuse exactly those projections, with identical resolution, geometry, palette and view distance. Fast currently aliases Balanced honestly. All per-mode storage is bounded members and no mode code allocates.

Picking tests top diamonds in reverse paint order; a nearer visible side rejects a top hidden behind it. Small rover/relay marker pixels are not independent pick surfaces. Relay poles are non-solid survey markers, not terrain obstacles. Work counters report terrain projection samples, projected faces, candidate face scanlines and final output pixels; pixels do not count overdraw.

## Reproducible qualification entry points

From the repository root after the shared contract is present:

    g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror experiments/voxel-tangents-001/isometric/isometric.cpp experiments/voxel-tangents-001/isometric/test_isometric.cpp -o isometric-test
    ./isometric-test

An optional existing output-directory argument writes actual RGB565-derived PPM frames along the ordinary-control route. The fixture uses only public position telemetry and ordinary input axes/actions; it never teleports or mutates completion flags.

The tests cover an independent terrain reachability graph, explicit ramps/causeways/cliffs, full-row/reference/partial-span parity, guard words and invalid bounds, picking and release-tap movement, deterministic replay, a full four-relay and return-pad route, 36,000 long-run ticks, 100 restarts, allocation interception, stationary stability, hostile floating input, world bounds, recovery, and matched host timing distributions. The two test-only full images are host witnesses, not firmware members.

No board was accessed or flashed. Actual ESP32 compile/map/flash/runtime heap, LCD colour/orientation, physical touch, input poll gaps, DMA lifetime and board FPS are independent qualification obligations owned by the integrated evaluator.
