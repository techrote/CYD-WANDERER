# Wanderer 006: live frame timing and measured defaults

WANDERER 006 builds on the same course projection as 005. It uses the original
VISI0NS renderers and scene loader without replacing either scene.

## Install and identify

Apply the [full patch](stock-course-steering.patch) to a clean checkout of
VISI0NS `8a5cab55e814993361ba0aa3724746eacaa110a4`, not over the 004 or 005
patch. Use `git apply --ignore-space-change` if Windows normalized checkout
line endings. Build with `pio run -e cyd-wanderer`. App image: 694,928 bytes,
SHA-256 `3aedb693472223fcd8ca671a6b9537a873ea5b39a4dcd1489b6f3f32360adf0a`.
Boot emits `CYD-WANDERER stock-port-006`; serial `status` additionally emits
a `wander_perf` record with revision 6.

Only COM9 is the WANDERER test board. Normal validation does not touch COM13
or COM14. On COM9 use the existing matching partition table and app-only flash
at 0x10000; do not erase the whole flash. Rollback is the exact 005 image
whose SHA-256 and source patch are in [005](../wanderer-005/README.md).

## COM9 measurements from the installed 005 image

Two stock render profiles were measured twice with 30 warmup frames and 48
recorded frames per run. The dual-core profile was measured once per scene.
These are physical device timings, but the benchmark uses stock autopilot
and one simulation step per presented frame, not interactive travel.

| Stock scene | Window, serial, 8 rows | Stream, parallel rows, 16 rows | Stream, parallel rows + compute, 16 rows |
|---|---:|---:|---:|
| Crystal Floodlands | 13.51 FPS | 14.29 FPS | 18.52 FPS |
| Basalt Cathedral | 16.95 FPS | 16.95 FPS | 20.84 FPS |

Telemetry drops and external command counts were zero in the recorded
benchmark windows. [Raw per-frame counters](com9-stock-render-timing.json)
omit the board MAC. The accelerated profile was also applied over serial on
the already-flashed 005 and touch reported ready. This does not establish
interactive FPS, headroom at every location, or user acceptance.

## Acceptance

1. Start in Crystal. Hold each outer third separately and check translation
   relative to a landmark; release should straighten without stopping.
2. Tap centre once and confirm one reversal; holding centre must not retrigger.
3. Press BOOT to enter the stock menu and again to leave; held touch must not
   carry into the other mode. Confirm both in-scene transfers without reboot.
4. For live pacing, collect successive `status` requests with no changes in
   between. Report `1e6*interval_count/interval_sum_us` and max interval from
   `wander_perf`. Keep a fixed generation per reported window, note touch
   and HUD state, and do not run `bench` to measure interactive FPS.

006 defaults to stream, 16-row strips, parallel rows and scene compute if the
stock worker allocates, with the prior window/serial default as fallback.
The once-per-status counter samples completed normal presents, not LCD
optical measurement, and resets after each report. Ending a benchmark
restarts the selected scene as travel with the settings and pause restored;
it does not claim to restore the old route position. ESP32 build passed;
006 itself has not yet been flashed or hands-on qualified.

## Live transfer witness on 005

With the accelerated settings enabled at runtime, a 42-second COM9 capture
recorded five consecutive in-scene transfers (two complete round trips).
Scene generation advanced once per transfer; Crystal to Basalt took
103.24–103.25 ms, and Basalt to Crystal took 123.94 ms. Ready remained true
and input/telemetry drops stayed at zero. The capture did not witness
deliberate left/right or BOOT actions, and does not certify touchscreen
feel or LCD frame pacing.
