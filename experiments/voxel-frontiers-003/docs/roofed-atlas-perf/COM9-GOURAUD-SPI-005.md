# COM9 physical audit: Gouraud 005

11 December 2026 UTC. App confirmed byte-for-byte at `0x10000`: `c3fb8155244542151b3f39bbf951a208c388089c1e8c4a93c9b142b9becd581a`. Bootloader/table/selector and exact 004 image checked before the app-only write; rollback retained. No writes to partition table, selector or NVS by the flasher.

Matched camp pose (4.5, 1, 4.5, heading 1.5708, pitch 0), 162,519 ray steps per frame, dual-core projection, vertex light and HUD shown, 40 MHz. Each window contains 6 sparse status probes. Cave clocks below are sampled completed-frame medians, not optical FPS. Serial sampling makes the corresponding host wall/frame rate lower (roughly 8.4–9.2 FPS); compare pipeline numbers separately.

| Mode | Sampled completed interval | Projection minus service | Maximum sampled job wall time |
|---|---:|---:|---:|
| Original formula, four adjacent rows | 96.96–97.02 ms | 54.04 ms | 2.06 ms |
| Cached corners, four adjacent rows | 94.94–95.05 ms | 52.01–52.03 ms | 2.01 ms |
| Cached corners, eight interleaved rows | 92.93 ms | 51.43–51.45 ms | 3.93 ms |

The cache saves about 2 ms within this instrumented image. Eight-row work saves another ~2 ms of median frame time but doubles the longest measured span between possible acquisition opportunities; leave four rows as default until moving touch qualification. No newly dropped input samples during these windows, but acquisition-gap counters are cumulative and include earlier serial activity. The workload still reports dropped simulation ticks. Do not infer touch-to-photon latency or smoothness.

## SPI gate (005)

The experimental command gated 80 MHz on an exact 40 MHz GRAM control. It rejected the control: 76,505 mismatches out of 76,800, suspiciously close to the byte-swapped expectation (76,502 mismatches). This is a failure of the witness/control, not evidence 80 MHz fails. The clock never left 40 MHz during this probe. Compare canonical RGB after explicit read conversion, and count native-vs-byte-swapped mismatches separately. Then check 40/80/40 with multiple seeds before any visible moving trial. No failsafe/default change.
