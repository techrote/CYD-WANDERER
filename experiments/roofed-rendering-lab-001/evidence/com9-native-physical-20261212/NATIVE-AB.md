# COM9 matched native A/B: scalar vs empty-prefix

12 December 2026, measured on the same ESP32 CYD. Original [A-only record](https://github.com/techrote/CYD-WANDERER/commit/90a915bdbadd27c40704ee1208cbd362d32af272) retained. [Both windows and flash proof](native-scalar-vs-empty-prefix.json).

Strict native 320×240, 40 MHz LCD SPI, stationary A/H camera landmarks, 64 and 128 draw-cell caps, triangle geom mode 3, surface 32, 4-row jobs, Gouraud-like lighting, HUDless. A then B, one flash per build, same 0.67 s query pacing. In each case, ignored three observed warmups and kept twelve unique presents per build; 96 analyzed total. No timeouts. Positions, heading, pitch, and stationary speed matched. Some B frame IDs are skipped by the polling observer. Median ray step count matches in every case; no physical pixel-by-pixel verification claimed (the earlier offline check is separate).

| Pose/cap | Projection median ms A → B | Time saved | Completed interval median ms A → B | Ray steps median (both) |
|---|---:|---:|---:|---:|
| A/64 | 402.13 → 321.63 | 20.0% | 665.97 → 595.04 | 1,276,490 |
| H/64 | 419.83 → 340.12 | 19.0% | 684.00 → 624.00 | 1,267,830 |
| A/128 | 409.06 → 324.12 | 20.8% | 673.00 → 608.00 | 1,294,615 |
| H/128 | 422.66 → 341.26 | 19.3% | 687.00 → 624.00 | 1,275,608 |

Empty-prefix reliably improves median projection time in the four measured stationary windows. Native remains slow and dropping simulation ticks; B cumulative input-gap maxima in the sampled streams were 268–278 ms. Completed interval is under measurement polling (not optical refresh, input-to-photon, or a natural uninstrumented FPS). The study does not establish moving stability, ABBA drift control, repeat-board variance, or promotion readiness. Prioritize empty-prefix for combined experiments; retain strict native as a benchmark or stationary mode, not a default.

A app SHA-256 `917f66a92f8e0d21d1b7b1be27480f109079ed1a01ad13f214e55c89f54d8114`, source `ae5675796c3487be1a1ffaa837423f1087fa46f0`. B app SHA-256 `d63b3fae0c5e54519e59bccba32dff44b2c42508c4d8eb423a6b7547c063c8d8`, source `657a3ad390a6bc6463f3f8cbefd3db369e7b24c4`. B exact byte readback passed, and protected pre-application bytes matched. Original app-span backup SHA-256 `9e5787d706d9222c00b2d55ead67a2ad5f3f0bf1798d02acbb38912d1bae763b`. At report time COM9 runs B; exact pre-test rollback is pending bootloader access. Other CYD untouched; schedules paused.
