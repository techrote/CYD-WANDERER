# Roofed Atlas · fullscreen portrait / three-tier adaptive

[Exact source](https://github.com/techrote/CYD-WANDERER/commit/5ff821232d3c126322b72dbc7bc87658e8b3ff93) · [Compiled ESP32 app](firmware.bin) · [Build identity](build.json) · [Verified COM14 readback](COM14-flash.json) · [Hardware sample trace](COM14-modes.json) · [Bench](bench.py).

Portrait scene fills all 240×320 pixels. No labels, panels, handles, HUD or boundary line are painted during play. The **240×160 layout's touch coordinates** are unchanged: the top 160 pixels tap to open the menu; below, the left strip handles pitch and latch/free and the right strip swipes to steer/drive. BOOT also toggles the menu. At pause the menu paints the old lower region; tap the render-mode footer to cycle Native, Auto 3 Tier, Fixed Half, Fixed Third and Fixed Quarter. Auto is default. COM13 was not written.

Auto picks native 240×320 at rest, 120×160 while translating or climbing, and 80×107 internally whenever heading/pitch changes or yaw is commanded. Turn takes precedence over translation. No reconstruction from old pixels: whole current frames, nearest-neighbour blocks on reduced modes. At rest the transfer can end cleanly after the next DMA strip on a fresh touch; no guarantees about touch-to-photon. No world, camera control direction, collision or movement parameters changed.

## COM14 verification

Classic ESP32, 80 MHz LCD SPI, no PSRAM. Exact clean image installed only to 0x10000 at 115200 baud; the independent app checksum and pre-app protected regions passed. Session 79,224 bytes, minimum observed free heap 237,224 bytes. All eighteen completed samples transmitted 76,800 LCD pixels in 30 strips, with zero observed input drops/field failures.

| Selection at matched spawn | Render samples | Median presents/s |
|---|---:|---:|
| Auto at rest | 76,800 | 3.58 |
| Auto straight-demand witness | 19,200 | 9.90 |
| Auto turn-demand witness | 8,560 | 17.54 |
| Fixed Half | 19,200 | 9.90 |

Straight and turn were synthetic *classification* witnesses on an unmoved camera (three sampled intervals per arm). Actual play began during the later fixed modes; fixed quarter showed about 24 FPS on that different pose, not a matched comparison. The repeat-idle/menu part was stopped by a changed camera pose during hands-on testing. The new touch did trigger native-frame abort telemetry. Do not claim a verified menu toggle or controlled moving throughput from this trace; the actual touch feel and tier-transition visuals are left for play. Auto restored after the bench.
