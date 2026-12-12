# COM9 quiet native column LUT

Exact app-only readback verified and protected pre-app bytes exact. The tested control was the [rolling-mask COM9 run](https://github.com/techrote/CYD-WANDERER/commit/6609911aa924c49935796ea74033e5ded6efef15). Matching stationary Crystal Run H, range 128, native RGB565 320×240, triangle geometry 3, surface 32, vertex lighting, HUDless, 40 MHz LCD and dual core with 4-row jobs. Seven distinct samples per firmware, first omitted, quiet interval 2.8 seconds. No optical, moving, or repeat-board timing. Both measured 1,275,608 logical traversal steps and 916,496 certified prefix events.

| Build | Projection p50 | Last completed interval p50 | Firmware presents/s |
|---|---:|---:|---:|
| Rolling mask | 330.053 ms | 342.008 ms | 2.924 |
| Rolling mask + exact column LUT | 326.660 ms | 340.000 ms | 2.941 |

The extra LUT saves 3.394 ms (~1.03%) of projection and 2.008 ms (~0.59%) of present interval here. More modest than the host gain. Keep this setting as an isolated bench candidate; next test across motion and other poses before making a broader claim. Do not change controls, resolution or default clock. The measured stage remains projection bound. Unrolled empty-prefix batches were not flashed.

COM9 is left on the measured candidate, and the exact prior rolling-mask 479,232-byte app span was preserved and rehashed at `e3b5bce16bb1de4ad0cf89f783536fa5442e03c1d148244163d3cb7c30701c77`. Previous source/build evidence is retained. Other boards and schedules untouched. [Raw measurements](com9.json).
