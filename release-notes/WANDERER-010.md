# WANDERER 010 — Riverless forest and elevated camera

**Hardware-tested experimental variant; physical control regression reported.** Exact app image flashed and hash-verified on COM14, retained independently of 008. The owner's 10 December 2026 report is that revision 010 has vertical control but no speed control or turning. This is an unresolved physical usability issue, despite successful prior serial-injected steering tests. Use revision 008 when confirmed physical steering is required.

## Overview

Revision 010 extends the native CYD-VISI0NS steering trial with a revised forest view for #64 Amberbreak Shallows.

| Feature | Revision 008 | Revision 010 forest (#64) |
|---|---|---|
| Eye height | 4 world cells | 7.5 world cells |
| Nominal stride | 24/256 cell per 60 Hz tick | 12/256 cell per 60 Hz tick |
| View | Original camera framing | True 14-degree downward rotation |
| Forest water | Original | 429 water cells become dry ground in travel only |
| Tree positioning | Previous trial | Actual steered camera X/Y |
| Physical turning | Owner confirmed | Owner reports unavailable |
| Speed control | Fixed stride, forward/reverse toggle | Owner reports unavailable; half nominal forest stride is not a speed control |

The forest terrain heights, tree placements and non-water materials are preserved. The dry conversion retains the original terrain depressions and does not change the stock flythrough's water or palette. The intermediate wider lens and shared inverse perspective mapping apply to ground and billboards; explicit horizon overrides retain the manual framing path. Twelve native stock checkpoints matched 008.

[View actual native 008/010 comparison](https://github.com/techrote/CYD-WANDERER/blob/32f692c7a0603531149393045bf985794d2f3ec7/wanderer-010/native-comparison.png) (008 left, 010 right; entry and after turn).

## Hardware qualification and reported limitation

Classic ESP32-2432S028R / ILI9341, 320×240, 4 MB flash, no PSRAM, 240 MHz dual-core CPU, 40 MHz LCD SPI. Revision 010 was flashed app-only and hash-verified on COM14; no bootloader, partition-table or NVS write was made.

Reported prior moving-window completed-display performance: **23.58–24.08 FPS** on #64, with no reported dropped simulation steps or touch inputs in the principal scripted windows. Native and serial-driven witnesses demonstrated retained headings and the slower forest stride. They do not establish functioning physical touch turning or speed control. The latest owner observation takes precedence for usability; do not advertise these controls as physically accepted.

## Usage

Boot defaults to #55 as before. Open a 115200-baud serial monitor on the verified board and send `fx 64` to enter the revised forest in travel mode. Send `fx 64 stock` to compare the original flythrough. Other retained trial selectors are `fx 55` and `fx 89`. Send `status` to inspect the revision, FX, pose and completed-display intervals; status resets interval counters. BOOT while running toggles the stock HUD.

The underlying code intends to use the 008 heading-hold/centre-reverse control path with HUD closed, but the owner currently reports only vertical control, with neither turning nor speed control. No precise vertical gesture or adjustable-speed range has been independently verified for 010. Do not substitute diagnostic input success for touchscreen acceptance. Close the HUD and test the physical device; if you require working steering now, return to 008 on a compatible board. No control fix is included in this historical release.

## Download and installation (app-only)

[Download the exact revision 010 firmware](https://raw.githubusercontent.com/techrote/CYD-WANDERER/32f692c7a0603531149393045bf985794d2f3ec7/wanderer-010/firmware.bin) (702,800 bytes).

SHA-256:

`c242db83c051a0b2ce2019d13eb44781a09481882e667305b0304dbb1c63f`

[Full checksum manifest](https://github.com/techrote/CYD-WANDERER/blob/32f692c7a0603531149393045bf985794d2f3ec7/wanderer-010/SHA256SUMS.txt) covers the original six files. Verify before use: Linux `sha256sum firmware.bin`; Windows PowerShell `Get-FileHash -Algorithm SHA256 firmware.bin`.

**This is not a full fresh-board image.** It is only the exact application that was verified at offset 0x10000. Require a compatible classic CYD bootloader, partition layout and active boot selection matching the original installation. For a new board, establish a verified compatible installation separately using the complete 008 preservation package; no fresh-board full 010 image has been independently qualified. Back up the existing flash/settings if needed. Preserve COM13/008 as the known-good physical control reference. Historic COM names can change; identify the board before writing.

Install the esptool CLI if required (`python -m pip install esptool==4.8.1`), close serial monitors and replace VERIFIED_PORT below with the confirmed target. Use this only if the compatible app partition and boot selection are established:

```sh
python -m esptool --chip esp32 --port VERIFIED_PORT write_flash 0x10000 firmware.bin
```

Do not erase flash, overwrite the bootloader or change partitions merely to install 010. Follow the board's documented BOOT/RESET procedure if needed. After normal reset confirm revision 10 in telemetry and select #64. For rollback, use the separately preserved exact 008 application at the same verified offset on a compatible layout, or the complete 008 package if a full compatible installation is explicitly needed.

## Source, records and further development

- [Original 010 README](https://github.com/techrote/CYD-WANDERER/blob/32f692c7a0603531149393045bf985794d2f3ec7/wanderer-010/README.md)
- [Complete forest-010.patch](https://github.com/techrote/CYD-WANDERER/blob/32f692c7a0603531149393045bf985794d2f3ec7/wanderer-010/forest-010.patch)
- [Native comparison image](https://github.com/techrote/CYD-WANDERER/blob/32f692c7a0603531149393045bf985794d2f3ec7/wanderer-010/native-comparison.png)
- [Native witness](https://github.com/techrote/CYD-WANDERER/blob/32f692c7a0603531149393045bf985794d2f3ec7/wanderer-010/witness.cpp)
- [COM14 raw live-device record](https://github.com/techrote/CYD-WANDERER/blob/32f692c7a0603531149393045bf985794d2f3ec7/wanderer-010/COM14-live.json)
- [Exact original checksums](https://github.com/techrote/CYD-WANDERER/blob/32f692c7a0603531149393045bf985794d2f3ec7/wanderer-010/SHA256SUMS.txt)
- [008 physical control reference](https://github.com/techrote/CYD-WANDERER/blob/32f692c7a0603531149393045bf985794d2f3ec7/wanderer-008/com13-preserved/COM13-STEERING-008.md)
- [008 complete preservation archive](https://github.com/techrote/CYD-WANDERER/blob/32f692c7a0603531149393045bf985794d2f3ec7/wanderer-008/com13-preserved/COM13-WANDERER-008-preservation.zip)
- [Pinned VISI0NS donor](https://github.com/techrote/CYD-VISI0NS/commit/8a5cab55e814993361ba0aa3724746eacaa110a4)
- [PR #1 historical custody](https://github.com/techrote/CYD-WANDERER/pull/1)

Rebuild from a clean checkout of the pinned donor using `git apply --check forest-010.patch`, `git apply forest-010.patch`, then `pio run -e cyd-wanderer`. The patch is complete; do not apply it on top of 008. Retain original notices. A rebuilt binary is not automatically identical to the retained flashed binary.

**Next qualification:** investigate physical input routing, HUD gating, touch zones and actual speed/turning controls on an explicitly authorized spare board, with 008 as the regression reference. Do not disturb COM13. Physical latency, all-pose performance, control usability and production acceptance remain open. No merge or device operations performed in preparing this release.
