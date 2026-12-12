# Roofed Atlas 008 · COM9 surface / HUD comparison

Exact app-only source [738985df](https://github.com/techrote/CYD-WANDERER/commit/738985df0dd2dbcb73e22ba2d0d1985ff9c7f600), tree `29cac65e708a6e7ce023f02482317ab1066135f0`, firmware SHA-256 `16f2a36939fa7c669ee458fac7d0dc81d86fd1a6ac458079d279bb425ec3cd3f` (474,480 bytes). COM9 ran the exact 007 image before write. Backed up the overwritten span and retained exact 007 rollback; 008 read back byte-for-byte and all bytes below 0x10000 (including bootloader, table, selector and NVS) were unchanged before reboot. No writes to COM13/COM14. No promotion.

## Matched test

Loaded pose (21.5, 1.0, 11.5), heading 1.5708, pitch zero, velocity zero. Banded, cached Gouraud, dual-core four-row projection, 40 MHz, 132,606 ray steps per frame in every window. No extra rays added by either effect. The exact 007 camp timings at another pose are not a direct control.

| Mode | Completed frame interval median(s) | Sparse serial wall FPS |
|---|---:|---:|
| Original Gouraud / HUD visible | 77.105 / 77.101 ms | 12.470 |
| First-hit masks | 77.100 / 77.097 ms | 12.470 |
| Baked pools + corner AO | 77.921 / 77.928 ms | 12.337 |
| Both | 77.950 / 77.950 ms | 12.308 |
| Original Gouraud / HUD hidden | 76.093 ms | 12.637 |
| Restored HUD, original Gouraud | 77.097 ms | 12.469 |

Dense timing: 8 samples per window, sequence reversed after both-on, 80 samples including HUD and return. One both-on interval reached 224.979 ms under repeated serial telemetry; it is retained, not attributed to the shader. Parsing status every ~0.3 s also lowered observed wall throughput to ~9.3–9.5 FPS. Sparse pass used one 3.65–3.73 s frame-count span per mode, with two serial endpoints, not optical measurement. All sparse windows met the 12 FPS target and had **zero input queue drops**, but had 5–6 simulation ticks dropped per window and no active touch. Both-on cost ~0.85 ms in the matched median. The HUD change bought ~1.00 ms despite returning scene pixels to view; counts don't measure individual HUD/background draw cost. DMA waiting remained ~1.16–1.18 ms; projection still dominates. No need to raise the LCD clock here.

Native 636 reference plus 318 surface strip witnesses cover moving routes, state, RGB565, overlap/fences, and save bytes. The physical timing above is a fixed pose only. The serial `u` exercised the same handler as GPIO0, not an electrical switch test. Moving optical seams, shimmer and gesture feel still require an on-panel check. First-hit masks and lighting remain optional; the baseline look and 40 MHz are retained.

## Retest

Serial: `l` Gouraud, `v` dual-core, `b` banded, `x` first-hit masks, `o` lamps/AO, `u` same logic as BOOT hide/reveal. Request `?` sparsely. Jog the view and travel controls slowly with the lamps enabled and observe strip alignment, touch continuity and stable shadows. Do not conflate software frame equality with physical scanout.

## Live control audition

70 snapshots over approximately 70 seconds with both effects on at 40 MHz. Captured 20 distinct positions, headings −0.1531 to 2.9647 rad, forward and reverse speed (−0.6958 to 2.1), and both HUD states following the owner's physical interaction. Pitch stayed unchanged in this sample. No new touch-queue drops or saved-progress writes. Under the monitor, sampled p95 completion interval was 84.021 ms and worst 224.959 ms; arithmetic throughput of 775 frame increments over 69.638 s was 11.13 FPS and includes UART instrumentation. The owner reported a hitch about once per second, consistent in cadence with the full-status monitor, but this trace alone cannot isolate the cause. The serial port was closed after the sample; repeat the optical check with it closed before attributing hitches to render, touch, or the panel. Do not run continuous full-status queries during subjective motion acceptance.

**Owner retest, 22:35 UTC:** the once-per-second hitch was gone with COM9's serial monitor closed. Both optional effects remained enabled for the audition at 40 MHz; no firmware or display setting changed between the logged and unlogged observation. Keep the interactive acceptance setup free of continuous full-status polling. This closes the reported recurring hitch for this board and configuration; it does not certify all routes or panel conditions.
