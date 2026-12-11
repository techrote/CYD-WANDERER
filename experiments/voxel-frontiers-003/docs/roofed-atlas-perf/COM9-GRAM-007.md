# COM9: 80 MHz LCD write trial

11 December 2026 UTC. [Source](https://github.com/techrote/CYD-WANDERER/commit/c40ec1b8909b4b11a12bd66db22e107bb2e325e8), app SHA-256 `fb0396b2e0fc5817554a62542ae8309fabf9f0b479a8803082301275ed06fb9f`. App-only write verified byte-for-byte; exact 006 rollback, table, bootloader and selector verified before changing the app.

## Display RAM and write time

Single-row native RGB565 readback at 4 MHz. At each write clock three deterministic full-frame patterns were sent through the normal 8-row streamed DMA sink. The final 40 MHz control repeated one pattern. Times include scratch fill, conversion and sink calls, not just bus payload.

| Write setting | RGB565 mismatches | Complete pattern write times |
|---|---:|---:|
| 40 MHz before | 0 / 230,400 | 36.413 / 36.378 / 36.351 ms |
| 80 MHz trial | 0 / 230,400 | 21.151 / 20.991 / 20.979 ms |
| 40 MHz return | 0 / 76,800 | 36.401 ms |

These are configured write clocks, not oscilloscope readings. This qualifies digital write/readback for these patterns on COM9, not long-run or optical scanout, other panels, cable configurations, or other temperatures.

## Same-pose banded Roofed Atlas

Cached Gouraud, dual CPU, four internal rows per job, banded renderer, 162,519 steps per frame. Six or seven sampled intervals per trial, with serial polling. Median completed intervals **70.020 / 70.025 / 70.017 ms** at 40 / 80 / 40 MHz. Wall throughput including serial probes **11.71 / 11.77 / 11.60 FPS**. Median DMA-wait **1.083 / 0.571 / 1.084 ms**, zero new input drops. The 15.4 ms pattern-write saving did not improve this game workload: existing banded ray projection already overlaps almost all transfer. Do not extrapolate to simpler effects limited by display transfer.

**Disposition:** keep 40 MHz for Roofed Atlas. Left COM9 at 40 MHz with four-row dual-core cached Gouraud and strip overlap enabled. The 80 MHz setting remains a temporary experiment, not a default. Moving-cave seams/touch and an exact 40/80 comparison of a bus-bound VISI0NS effect are separate tests.
