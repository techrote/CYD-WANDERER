# Amber Rift: 200% forward throttle and eased steering

A separate #55 travel-only variant. The [previous throttle firmware](../amber-rift-throttle/) remains unchanged and is the rollback image. No terrain, palette, camera, renderer, other effect, or LCD transport changes.

- Middle third: drag to set +200% at the top, zero in the original dead band, or -100% at the bottom. The midpoint of the active forward ramp is +100%. Boot still starts at +100%.
- A center tap coasts to a stop or resumes the selected signed speed. The previous acceleration is unchanged: +200% to zero takes 48 simulation ticks (0.80 s), and +100% to zero still takes 24 ticks (0.40 s).
- Left/right holds ease into and out of turning over ten 60 Hz ticks (~0.17 s). Peak rate remains 196 heading units/tick (~64.6 degrees/s). Side-to-side reversal takes up to 20 ticks. The same heading steers travel and the camera, even when stopped.

## Build and verify

Start at VISI0NS commit 8a5cab55e814993361ba0aa3724746eacaa110a4. Apply the 008, side-canyon, and original signed-throttle patches, then rift-throttle-tuned.patch. Build with: pio run -e cyd-wanderer-rift-throttle-tuned. firmware.bin is app-only for the existing partition layout, offset 0x10000.

The included prepare-witness.py exposes the actual scene update for the witness. Run it with the patched source tree as its only argument, then build throttle-tuned-witness.cpp as C++17 with -DVISIONS_RIFT_SIDE_CHASMS=1 -DVISIONS_RIFT_TOUCH_THROTTLE=1 -DVISIONS_RIFT_TOUCH_TUNED=1, the engine include directory, and registry-subset.cpp, src/population/sine.cpp, and src/kernels/sine_table.cpp. See throttle-tuned-witness.txt for the recorded result. Native checks cover slider mapping, stop/resume, turn acceleration and release, stationary turning, wrapping, and wall stop at 2x speed. Physical gesture feel is a separate test.

## COM14 installation (2026-12-06)

Only the alternate CYD (MAC ending 15:b4) was flashed. Esptool verified the 704,352-byte app at 0x10000, with no other partitions written. Four fresh straight-travel sample windows at the default +100% averaged 20.41 to 20.46 FPS per window, with zero dropped simulation steps. Touch reported ready and FX #55 booted in travel mode. Neither 2x hardware FPS nor physical steering feel was measured in this smoke test. See tuned-com14-flash.txt and tuned-com14-live.jsonl.
