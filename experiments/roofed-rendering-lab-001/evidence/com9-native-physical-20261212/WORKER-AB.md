# COM9 empty-prefix: worker and job size

Owner-directed follow-up on the retained B build; no rollback and no additional flash. A normal reset recovered serial after probes timed out (normal SPI flash boot). Firmware capability identified by the empty-prefix telemetry and prior verified B app readback. At Crystal Run H, 128 range, 320×240 native, 40 MHz, 3D wedge/triangle geometry, surface 32, vertex lighting and HUDless. Eight usable frames per window after two warmups, 0.67 s status queries. All windows had median 1,275,608 logical ray steps, 916,496 certified-prefix events.

| Case | Median projection ms | Median completed interval ms | Jobs | Median max job ms |
|---|---:|---:|---:|---:|
| dual4-a | 341.83 | 626.00 | 60 | 6.08 |
| dual8 | 339.87 | 624.00 | 30 | 11.90 |
| dual4-b | 342.33 | 626.00 | 60 | 6.08 |
| single4 | 657.42 | 1066.00 | 0 | 0.00 |
| dual4-c | 341.83 | 626.00 | 60 | 6.08 |

Dual-core projection nearly halves projection wall time vs one core at this pose. Eight-row chunks reduce job count by half, but save only about 2 ms out of 342 ms and nearly double the longest job. Keep dual core with four-row chunks until a touch-latency test says otherwise. Completed intervals include the polling regime, not panel refresh; the cumulative input-gap high-water includes startup and cannot attribute a latency increase to any job policy. No moving, visual or optical measurement. A quieter timing check and an exact per-ray hot-path candidate are the useful next steps.

After the test, four-row dual-core mode verified back in place. Board remains on empty-prefix B. See [matched A/B](NATIVE-AB.md) and [raw cases](worker-ab.json).
