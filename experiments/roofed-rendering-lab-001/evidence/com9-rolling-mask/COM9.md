# COM9 stationary rolling-mask physical check

Matched native observations: prior two 40 MHz empty-prefix windows (five retained per window) plus six measured rolling-mask observations after one excluded warm sample. All use the same fixed H pose, draw cap 128, triangle mode 3, surface 32, dual core, 4-row jobs, lighting and HUDless mode at 320×240, 2.8 seconds quiet before status. Sixteen total retained observations (10 + 6). One sequential comparison, no optical or moving qualification. Prior [clock/quiet control](https://github.com/techrote/CYD-WANDERER/commit/b75554a0a11b0d45aa09970bfb2fad7ed494d162) is preserved. Both report 1,275,608 logical steps and 916,496 certified prefix events. Host byte parity and negative tests are recorded separately.

| Build | Projection p50 | Prior completed interval p50 | Firmware presents/s (inverse period) |
|---|---:|---:|---:|
| Empty-prefix, 40 MHz control A and B | 341.869 ms | 354.000 ms | 2.825 |
| Rolling occupancy mask, 40 MHz | 330.053 ms | 342.008 ms | 2.924 |

Projection time fell **3.46%**, prior completed interval **3.39%** at this pose. This is a modest hardware improvement, despite the modest negative x86 result; no movement, input latency or device-wide claim. Sustained reporting uses firmware native-frame intervals, not physical scanout. Given the narrow sample, retain as an experiment and verify more views before promotion.

COM9 app-only write and readback verified byte-for-byte. Protected pre-app regions unchanged, other CYD untouched, all CYD schedules paused. Prior empty-prefix complete 479,232-byte app span saved and rehashed as `23f76f79d62025402210afa35da19f93993aa73a38fff0939ff7f533859f0026` (private DevRig backup, not a repo binary); current exact rolling app is `7691f2108efce3718c2da9b38aba9456bcd02eac749dccac90355b8bb7f907a0`. COM9 remains on this faster experimental candidate.
