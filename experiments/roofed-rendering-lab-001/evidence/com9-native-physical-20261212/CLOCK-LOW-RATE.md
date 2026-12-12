# COM9 empty-prefix: low-rate telemetry and LCD clock

Retained B app; no new flash. H stationary, draw cap 128, 320×240 native, 4-row dual-core projection. Recorded 6 distinct frames per clock window, with 2.8 s quiet before each request; excluded the first frame of each window from medians. Firmware records its last completed frame before replying. The periods are not optical or moving FPS. Contrast with [the earlier rapid-polling run](WORKER-AB.md), around 626 ms per reported present interval at 40 MHz, vs 352–354 ms with intervening quiet time. Rapid telemetry substantially perturbs the observed interval; do not compare optical FPS or control latency using those rapid samples.

| Clock window | Projection p50 ms | Prior completed interval p50 ms | Firmware presents/s (inverse p50) | DMA wait p50 ms |
|---|---:|---:|---:|---:|
| quiet40-a | 341.87 | 354.00 | 2.82 | 1.33 |
| quiet80 | 341.87 | 354.00 | 2.82 | 0.83 |
| quiet40-b | 341.87 | 354.00 | 2.82 | 1.33 |

80 MHz passed the firmware's exact LCD memory readback: three 76,800-pixel patterns at each clock plus a return-to-40 pattern, zero mismatches. Median direct pattern write 36.355 → 20.967 ms, but no improvement in completed native frames at this pose. The render is compute-bound; 80 MHz helps streaming time but most display latency is hidden in this path. This neither proves display signal margin on other boards nor changes established COM14 policy. Reverted COM9 to 40 MHz and verified, retained four-row dual-core empty-prefix build. [Exact captured samples](clock-low-rate.json).
