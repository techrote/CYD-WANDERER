# COM9: Roofed Atlas strip projection and SPI probe 006

**11 December 2026 UTC.** [Published source](https://github.com/techrote/CYD-WANDERER/commit/9d3902914dfae930180ac91f4fa60a1a15b77e22), exact app SHA-256 `2d2a2f69f04a5fb7a5ab90924f362fbf657d16033e9847a6106205ee49d50927`. Full app readback at `0x10000` verified; exact 005 preserved. Verified matching bootloader, table and selector before the app-only operation. No flasher writes to NVS or any other partition.

Same camp pose, 162,519 ray steps per frame, cached Gouraud, four-row dual-core work, HUD visible, 40 MHz. ABBA windows, six status samples per window:

| Mode | Sampled completed interval, median per window | Wall/frame throughput including serial probes | DMA wait component |
|---|---:|---:|---:|
| Full projection before display | 93.008 / 93.013 ms | 9.29 / 8.94 FPS | 25.84 / 25.84 ms |
| Banded projection overlapping strips | 70.013 / 70.001 ms | 12.30 / 12.27 FPS | 1.14 / 1.14 ms |

Median interval was ~25% shorter, equivalent to 10.75 → 14.29 completed frames/s outside the sparse serial samples. CPU projection less input service stayed ~50.7–51.1 ms, so this is recovered overlap, not fewer rays. Presentation includes projection when banded; do not add those timings. Maximum sampled joined job ~2.03 ms in the banded windows. No additional input samples dropped in these windows, though dropped simulation ticks remain, and cumulative gaps are polluted by serial logging and later by the GRAM diagnostic. No moving-camera seams, optical tearing or touch-to-photon acceptance established.

**80 MHz not attempted by the gate.** In 005 the word order was wrong; 006 requested native RGB565 and cut the 40-MHz-control error count from about 76,505 to 1,079 / 1,123 / 1,083 across three 76,800-pixel seeds. The 8-MHz multirow GRAM reference still failed, so the display never switched to 80 MHz. This isn't evidence 80 MHz itself fails. [VISI0NS's qualified readback precedent](https://github.com/techrote/CYD-VISI0NS/blob/8a5cab55e814993361ba0aa3724746eacaa110a4/experiments/physical-envelope-001/src/retro_showcase_main.cpp#L490-L516) uses 4 MHz, one row at a time; replicate that read path and compare known patterns written at 40/80/40 before qualifying a lease.

COM9 left with four-row cached Gouraud, dual core, banded projection and HUD visible at 40 MHz. These toggles are volatile. For manual evaluation, move and turn slowly, climb a ladder, and watch for horizontal seams or less responsive touch. BOOT still toggles clean view.
