# Aviator: exact stripe raster arithmetic

The Balanced and Fast renderers now advance a terrain stripe's quotient and
remainder down each projected column. They previously performed an integer
division for every pixel in material 5. The Reference renderer retains the
original division expression as an independently selectable comparison.

The change preserves the 76,800-byte production indexed image, palette,
visibility samples, terrain, camera, simulation and row conversion. The
four-word recurrence is local automatic storage; it adds no persistent arena
allocation. Both hosted Aviator objects measure 108,624 bytes. Firmware receipts
remain authoritative for linked ESP32 resources.

## Exactness

`test_stripe_band.cpp` compares the production helper against the original
closed-form expression for every supported focal length 128–176, all depths
1–24,576 and 240 row offsets: 289,013,760 decisions. The depth is less than the
denominator throughout this domain, so a row crosses at most one quotient
boundary. Unsupported denominators or a larger depth range would require a new
proof before reusing this helper.

The matched-source comparator compiles the retained 002 implementation at
`af09c3a8910d68a6d1b41f305efc4a26929e0617` and the candidate in one process under
separate namespaces. It first verifies the retained files against Git. Across
eight scenes and 1,600 frames, it checks every RGB565 pixel, simulation hash and
work counter. Ordinary inputs advance each scene; the comparator does not set
player poses. Each frame alternates ABBA or BAAB measurement order, with eight
warm-up frames excluded per scene.

Run from this experiment directory:

```sh
python aviator/run_stripe_comparison.py
```

`build/stripe-comparison/report.json` records source hashes, compiler identity,
commands, exactness results, object sizes and per-scene p50/p95/p99 measurements.
`abba.csv` retains every measured preparation and row-conversion interval. A
development run with an uncommitted tree reports a null candidate commit and
identifies its inputs by hashes. Final qualification must use a committed source.

## Interpretation

Preparation, row conversion and their sum are reported separately. Simulation,
hashing, file output, LCD transfer and worker synchronization are outside these
timing intervals. Travel and stationary frames are separate cohorts, so blocked
movement cannot be credited as a rendering improvement. Small stationary cohorts
remain visible and should not be interpreted as stable percentile estimates.

Initial repeated shared-host experiments passed exact comparison and reduced
moving-scene median preparation costs. Some tail measurements worsened; all raw
observations are retained. These results justify retaining the arithmetic
candidate for target evaluation. They do not measure physical ESP32 FPS, LCD
presentation latency or a guaranteed hardware speedup.
