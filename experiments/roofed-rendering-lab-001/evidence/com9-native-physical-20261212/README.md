# Roofed Lab 001 · COM9 native A/B, scalar baseline

**One-off physical test authorized. No schedule resumed. A complete; B not installed at this checkpoint.** Exact new lab Crystal Run scalar, source `ae5675796c3487be1a1ffaa837423f1087fa46f0`, app `917f66a92f8e0d21d1b7b1be27480f109079ed1a01ad13f214e55c89f54d8114`, exact bytes verified on the actual board. The installed pre-test app was the historical scalar `81a6155bca928dd27bdad1b6d58dd1efcf69da56780d17e37082d927785e93b0`; its full affected span was retained. Boot/layout/preserved pre-app data compared exact; app-only write at 0x10000. No other port touched. 

| Pose / range | Native projection median ms | Completed interval median ms |
|---|---:|---:|
| A/64 | 402.134 | 665.966 |
| H/64 | 419.833 | 684.004 |
| A/128 | 409.055 | 673.000 |
| H/128 | 422.663 | 687.000 |

Same 40 MHz, hybrid geometry, HUDless and 76,800 samples; 4 poses/range windows, 3 observed distinct warm-up frames and 12 distinct reported presents each. Read-only status queried with 0.67 s goal period; cadence is collected under serial observation, not optical refresh or input-to-photon latency. Cumulative draw service gap high-water reached 503 ms under this control, and ticks were lost; no safety/pacing promotion. After A the automatic attempt to re-enter the bootloader found normal SPI flash boot (0x13). It did not write B. Pending manual COM9 download-mode entry before B, and exact rollback on completion.

[Sanitized baseline receipts](scalar-a1.json).
