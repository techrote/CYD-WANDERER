# WANDERER 008: native heading-hold trials

Build on the pinned original VISI0NS source `8a5cab55e814993361ba0aa3724746eacaa110a4` using [the complete trial patch](stock-heading-trials.patch) and `pio run -e cyd-wanderer`. Do not apply on top of another Wanderer patch. App is 699,504 bytes, SHA-256 `819a68a756255c1c4ab1a4e156304502e97d2c0d550ceeb5119789c3afa084d6`.

Left/right holds rotate the heading used for actual signed x/y motion. On release the heading is retained; there is no forced tangent or recentring. Centre tap reverses travel without swinging the view. Wall checks prevent translation into blocked terrain without modifying heading. The selected atlas scene uses the original map, seed, renderer and palette. Cheap motion/collision ticks run at 60 Hz, with one stock projection for the final pose per displayed frame; the LCD path is unchanged.

| FX | Same-build live stock on COM13 | Steered samples on COM13 |
|---|---:|---:|
| 55 Amber Rift | 20.00–20.05 FPS | 20.39–22.20 FPS |
| 64 Amberbreak Shallows | 24.07–24.09 FPS | 23.73–24.20 FPS |
| 89 Low Squall Run: Blue Hour | 21.55–21.61 FPS | 21.34–21.74 FPS |

Each steering run checks straight, left hold/release, right hold/release and reverse. The receipt records pose and completed presents in separate steady windows. Releasing a turn leaves the angle unchanged across subsequent position samples. These were real on-device live-render windows with scripted inputs, not optical or physical touch qualification and not a worst-case guarantee over the entire map. None of the three tested implementations dropped below 20 FPS in the sampled steer windows; no original effect was removed.

COM13 received the complete image on the newly attached board; all four flash regions verified. COM14 received the verified app-only write and reproduced the #64 trial at 23.76–24.19 FPS. No firmware backups were made. Currently COM13 is running #55 and COM14 is running #64. COM9 could not automatically enter download mode and remains on the existing firmware; once it is in download mode, flash this exact app and run #89. No merge. `fx 55|64|89` selects a trial in place on the serial monitor; app boot default stays #55. `fx 55 stock` (similarly for the other effects) runs the matching stock demo path with the same projection/presentation cadence. This is a trial build: stock HUD navigation has not been replaced with a final qualified-only menu.

[Raw device receipts](device-course-receipts.json) · [Repeatable serial witness](live-steering-witness.py)
