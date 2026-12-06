# Amber Rift: signed center throttle

Opt-in build on top of the [side-canyon evaluator](../amber-rift-chasms/), which remains available unchanged. Apply the preserved 008 steering and side-canyon patches, then `rift-throttle.patch`. Build `pio run -e cyd-wanderer-rift-throttle`. The firmware is app-only for the existing WANDERER partition layout (0x10000).

## Controls

With HUD closed and #55 in travel mode, start a drag in the center third. The top sets +100%, the middle is neutral, the bottom sets -100%. The ends saturate within ten screen rows, and a small neutral band makes zero easy to select. After crossing the gesture threshold, the center owns the drag until release so a thumb drifting sideways does not accidentally steer. Release keeps the selected speed. A short tap (up to 350 ms) anywhere in the center third eases to a stop, and the next tap resumes the previously selected signed velocity. Left/right retain their previous heading control, including when stationary. The HUD and cancelled gestures do not trigger a tap.

Velocity changes are integrated at 60 Hz with a bounded acceleration. Full speed to zero takes 24 ticks (0.40 s); full forward to full reverse takes 48 ticks (0.80 s). Translation still uses the original wall-stop and slide logic. Terrain generation, camera, draw path, display transport, and other effects are unchanged. Zero travel speed does not pause the world or prevent turning.

## Verification

See `throttle-witness.txt`. The native witness uses the real #55 movement update and tests actual stop, resume, and reverse. It compares 4,096 full-speed displacement steps against 008 and checks both seek directions, neutral, drag capture, cancellation, and resumption at a partial reverse setting. The ESP32 target compiled successfully. Physical touch feel and FPS for this candidate are unverified; neither CYD was flashed for this build.

Run the prior evaluator's `prepare-witness.py` against the newly patched tree. Build `throttle-witness.cpp` as C++17 with `-DVISIONS_RIFT_SIDE_CHASMS=1 -DVISIONS_RIFT_TOUCH_THROTTLE=1`, the engine include directory, and `registry-subset.cpp`, `src/population/sine.cpp`, and `src/kernels/sine_table.cpp`.


## COM14 installation (2026-12-06)

Verified the physical MAC ending 15:b4 before writing the published 704,224-byte application at 0x10000. Esptool verified the written hash. No other board or partition was written. #55 booted with travel active, HUD closed and touch ready. Four fresh straight-travel telemetry windows measured 20.408 to 20.699 completed presents per second, with zero dropped simulation steps. No gesture was injected in this smoke test: physical slider and stop/resume feel still need playtesting.

[Flash log](throttle-com14-flash.txt) | [Post-boot telemetry](throttle-com14-live.jsonl). The previous [side-canyon image](../amber-rift-chasms/) remains available as the rollback.
