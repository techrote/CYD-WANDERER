# Roofed Atlas 010 · separate projection diagnostic

Diagnostic-only target `cyd-cavern-diagnostic` stacked on [009](ACCENT-009.md). The regular cave target does not compile in projection probe commands, state or hot-loop sampling. No new geometry, palette, input, HUD, save, clocks or layout. No hardware write during preparation.

## Capture

Use the app-only board matching method and exact 009 rollback before an explicitly approved diagnostic session. At a stationary pose, use cached Gouraud, 4 rows, banded DMA, 40 MHz, and known HUD/surface settings. Program flash or quit any verbose logger before measurement. `D` arms a 4-frame settle and 32-frame **uninstrumented control**. Wait about 5 seconds, then `e` prints exactly one compact JSON record. `d` arms the same sequence with profiling. Do not send repeated `?` or move during the block. Reject a record with motion/mode change, unexpected samples/total ray steps or input drops; check matching flags and position via sparse status outside the block.

Alternate control and profile order (D/d/d/D), repeat with dual compute vs serial and at least two representative poses. Keep the same output mode. For paired changes, replace only the command for one factor at a time. Timing endpoints must be compared within equivalent instrumentation; don't compare these samples to display-only FPS.

## What is timed

- One sample per 32 pixels per row; row-stratified shift rotates through all columns in 32 frames (600 samples per complete frame). Rollover-safe Xtensa CPU-cycle reads on the executing core surround ray stepping and first-hit shading/write. A pair of adjacent reads measures instrumentation floor; report raw values and an overhead-corrected estimate separately. Cycles are sums across both cores and cannot be added to elapsed wall FPS.
- Per-job caller and worker spans use common microsecond time. `lane_wait_us` is how early each lane finished relative to its peer; `dispatch_us` is job enqueue-to-start, not shader cost. `post_caller_join_us` includes remaining join and fence overhead. In serial projection no dual-core jobs are reported.
- `frame_us`, `project_us` and `dma_us` sum the corresponding measured frame intervals; `wall_us` measures the batch elapsed. The mode bitfield is surface 0–2, Gouraud 3, banded 4, parallel projection 5, corner cache 6, 8 rows 7, HUDless 8, 80 MHz 9, paused 10, flat 11, parallel row conversion 12 and legacy service 13. Reject inconsistent `mode_changed` batches. Movement detection includes position, yaw, pitch and nonzero speed; use quiet no-touch windows.

Host witness: 32 phases, 19,200 samples, wrapped synthetic clock, exact accent RGB565/ray-count/state in serial/full and split/strip, compatible zero-sample mode. Uninstrumented 127-pose accent test also passes. This verifies path integrity and accounting, not actual ESP32 timings. No panel or input performance certified here.
