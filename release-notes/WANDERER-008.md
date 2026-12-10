# WANDERER 008 — Free-steering native landscape explorer

**Hardware-tested experimental release.** The exact preserved COM13 build of 6 December 2026, not a rebuild or the later forest-camera variant. Revision 008 is the preferred baseline for confirmed physical turning and forward/reverse control.

## Overview

WANDERER converts selected original CYD-VISI0NS atlas flythroughs into steerable exploration while retaining the native terrain, seed, palettes, projection and display architecture. Real camera coordinates and heading drive both rendering and motion; release of a turn retains the heading. Collision checks try the full motion step then the separate X and Y components, allowing wall sliding without changing heading. Fixed 60 Hz motion ticks are decoupled from completed display frames.

| Environment | Same-build stock FPS | Steered FPS |
|---|---:|---:|
| #55 The Amber Rift | 20.00–20.05 | 20.39–22.20 |
| #64 Amberbreak Shallows | 24.07–24.09 | 23.73–24.20 |
| #89 Low Squall Run: Blue Hour | 21.55–21.61 | 21.34–21.74 |

These are actual device completed-display measurements with scripted inputs in the same build, not a comparison against separately flashed original VISI0NS or a guaranteed minimum. COM13's physical owner playtest independently confirmed believable 180°/360° turning, heading control, grazing-wall crawl and head-on wall stopping. COM14 also ran the 008 app-only #64 trial before revision 010. The later stationary 21.25 FPS sample is not moving performance.

## Hardware and controls

Classic ESP32-2432S028R / ILI9341 CYD, 320×240, 4 MB flash, no PSRAM, dual-core 240 MHz CPU, 40 MHz LCD SPI. Other variants are not qualified. Default scene is #55.

| Input (HUD closed) | Action |
|---|---|
| Hold left or right third of touch display | Turn continuously |
| Release | Keep heading and continue travel |
| Tap centre third | Toggle forward/reverse without rotating camera |
| BOOT while running | Toggle stock HUD |

The left/right turn rate is about 64.6 degrees per second at the fixed tick rate. Movement stride is 24/256 world cells per tick, not a user-adjustable speed setting. Grazing or head-on collision may slow or stop translation without stopping rendering. Close the HUD before testing travel; the stock menu remains experimental, not a curated WANDERER-only selector.

Serial monitor: 115200 baud. Send one command per line:

- `fx 55`, `fx 64`, `fx 89`: enter the chosen steering trial.
- `fx 55 stock` (or 64/89): compare the stock flythrough within this same firmware.
- `status`: obtain pose, completed-display counters and runtime diagnostics. Each status query resets interval counters; compute FPS separately per window.

## Download and install

Use the exact [preserved ZIP](https://github.com/techrote/CYD-WANDERER/blob/32f692c7a0603531149393045bf985794d2f3ec7/wanderer-008/com13-preserved/COM13-WANDERER-008-preservation.zip), available via the file page's download control. It contains firmware.bin, bootloader.bin, partitions.bin, boot_app0.bin, the complete patch, historical documentation, telemetry and its internal checksum manifest. The archive is 460,399 bytes, SHA-256:

`b629cf1c8f1f2222620e5530a6df611613edb46cf5d447087085e835c5e25800`

Application: 699,504 bytes, SHA-256:

`819a68a756255c1c4ab1a4e156304502e97d2c0d550ceeb5119789c3afa084d6`

Extract first and verify the archive's internal SHA256SUMS.txt against the extracted files (Linux: `sha256sum -c SHA256SUMS.txt`; Windows: `Get-FileHash -Algorithm SHA256 firmware.bin`, and repeat for each file). The archive's historical documentation and receipts are intentionally retained; the later linked playtest document contains additional evidence.

Install Python/esptool if needed: `python -m pip install esptool==4.8.1`. Identify the actual target with your operating system and esptool; historical COM names are not authorization or reliable device identities. Back up existing flash/settings if needed. Close serial monitors. Use a spare matching board rather than overwriting the known-good COM13 reference. If automatic download mode fails, use the board's documented BOOT/RESET procedure.

For a matching classic CYD needing the complete image, from the extracted directory, replace VERIFIED_PORT with the actual confirmed serial port:

```sh
python -m esptool --chip esp32 --port VERIFIED_PORT write_flash 0x1000 bootloader.bin 0x8000 partitions.bin 0xe000 boot_app0.bin 0x10000 firmware.bin
```

These are the original verified installation offsets. The command overwrites the boot/application components and OTA selection data; do not erase the entire flash indiscriminately. For an already verified compatible 008 layout, an app-only write is possible at 0x10000, but verify the partition and boot selection first. After normal reset, confirm `CYD-WANDERER stock-port-008` / revision 8 in telemetry and test with HUD closed. Never execute a flash command against an unverified port. No hardware is operated by this release.

## Source and documentation

- [Original 008 engineering README](https://github.com/techrote/CYD-WANDERER/blob/32f692c7a0603531149393045bf985794d2f3ec7/wanderer-008/README.md)
- [Latest COM13 physical playtest and preservation record](https://github.com/techrote/CYD-WANDERER/blob/32f692c7a0603531149393045bf985794d2f3ec7/wanderer-008/com13-preserved/COM13-STEERING-008.md)
- [Archived component checksums](https://github.com/techrote/CYD-WANDERER/blob/32f692c7a0603531149393045bf985794d2f3ec7/wanderer-008/com13-preserved/SHA256SUMS.txt)
- [Complete 008 patch](https://github.com/techrote/CYD-WANDERER/blob/32f692c7a0603531149393045bf985794d2f3ec7/wanderer-008/stock-heading-trials.patch)
- [Live A/B device receipts](https://github.com/techrote/CYD-WANDERER/blob/32f692c7a0603531149393045bf985794d2f3ec7/wanderer-008/device-course-receipts.json)
- [Repeatable serial witness](https://github.com/techrote/CYD-WANDERER/blob/32f692c7a0603531149393045bf985794d2f3ec7/wanderer-008/live-steering-witness.py) — changes scene and injects steering inputs; use only with deliberate permission on a test board.
- [Pinned VISI0NS donor](https://github.com/techrote/CYD-VISI0NS/commit/8a5cab55e814993361ba0aa3724746eacaa110a4)
- [PR #1 historical custody](https://github.com/techrote/CYD-WANDERER/pull/1)

To rebuild: check out the exact VISI0NS donor in a clean separate worktree, download the complete 008 patch, run `git apply --check stock-heading-trials.patch`, then `git apply stock-heading-trials.patch` and `pio run -e cyd-wanderer`. Do not stack this patch on earlier Wanderer patches. Rebuilds are distinct from the preserved flashed bytes. Original notices and attribution remain applicable.

## Limitations

Not a production admission, full scene catalogue qualification, measured physical touch-latency result, or proof of identical performance at every pose. Revision 010 is a separate experimental variant; it does not supersede this known-good steering baseline. No merge, device reset, or flash performed in preparing this release.
