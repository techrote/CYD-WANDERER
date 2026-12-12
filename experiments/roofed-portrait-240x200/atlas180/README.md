# Atlas 240×180 presentation comparison · COM14 physical comparison

[App-only binary](firmware-app-only.bin) · [Exact build identity](build-summary.json) · [Host witness](../atlas180-host.cpp). Separate build; leave the COM13 240×200 control alone. Native 240×180 viewport + 140-pixel touch panel. Set modes from View tap → Render Mode (bottom of the menu), then Resume. UART A–E select these same five modes:

| Choice | Native samples / present | What happens |
|---|---:|---|
| Native | 43,200 | New complete viewport each frame |
| Adaptive | idle 43,200; active 10,800 | At rest native; motion draws a coherent full picture from 120×90 and doubles both axes. No history retained. |
| Corners | idle 43,200; active 10,800 + up to 1,920 | Same active base, extra native rays prioritize nearby depth/material corners, then adjacent edges. |
| Field 1 | 21,600 | Fresh alternating one-pixel portrait columns; panel retains the other columns. 120 LCD address windows, nominal. |
| Field 4 | 21,600 | Fresh alternating four-column bands; panel retains the others. 30 windows, nominal, coarser temporal mask. |

The two field modes alternate *portrait columns* (native physical LCD row writes). Budget is per field, not full-scene refresh; count a given pixel only every other field. A full render is forced when opening the menu or changing modes. Native is the default. UART `j` 4/8-row jobs, `v` projection peer, `t` conversion peer, `s` scheduling, `f` Atlas SRAM kernel, `4/8` LCD clock, `~` seven-second synthetic activity for timing at an unchanged camera. Keep 80 MHz if testing this candidate normally. Host field complements matched every RGB565 pixel and step count at rest, grouped also under pitch. Still-frame corner witness selectively retraced 1,285 samples and changed 411 base pixels at the tested spawn; it did not change controls. Host menu mode cycling passed. Physical submitted windows, visual artifacts and moving latency need separate confirmation.

## Measured on COM14

Corrected transport application `67f758facd679b466f637063fa5b4c25c7132048` SHA-256 `3e0df6cc204e6650f9ddedf515dc95c6dab1d01960d7194990c94177ba22c93e` installed app-only and verified. The preceding build traced half the rays but sent full strips because the presenter was configured for unconditional strips; its interlace measurements are not valid and the older archive is not selected. Raw [physical timings](COM14-modes.json) and [flash receipt](COM14-flash.json).

| Mode | Measured presents/s | Fresh rays | LCD pixels / windows |
|---|---:|---:|---:|
| Native | 4.88 frames | 43,200 | 76,800 / 30 |
| Adaptive (synthetic activity) | 12.05 frames | 10,800 | 76,800 / 30 |
| Corners (synthetic activity) | 5.56 frames | 12,085 | 76,800 / 30 |
| Field 1 | 7.51 fields | 21,600 | 38,400 / 120 |
| Field 4 | 9.09 fields | 21,600 | 38,400 / 30 |

Same static camera and 80 MHz on one board; medians of three spaced samples per group. Both adaptive modes returned native at idle; the activity branch was activated over UART, not with camera motion. Field-per-pixel rates are half the field rate. Zero input drops and field errors in the recorded windows; no optical comb test or touch-to-visible latency measurement. The expensive corner refinement is an alternative quality setting, not a speed win over adaptive. Native restored at end, COM13 not flashed.
