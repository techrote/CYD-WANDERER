# Report tables from independently checked retained samples

All timing triplets are **p50 / p95 / p99** using nearest rank. These shared-host compute samples have no LCD/DMA transfer or physical input scope. All three qualities use the same ordinary input, seed, simulation ticks and interpolation.

## Preparation plus row rendering, milliseconds

| Scene | Reference | Balanced | Fast |
| --- | ---: | ---: | ---: |
| AMBER RIFT AIRWAYS | 0.587 / 1.025 / 1.437 | 0.642 / 1.074 / 1.710 | 0.475 / 0.943 / 1.751 |
| CRYSTAL TIDELANDS | 0.395 / 0.805 / 1.200 | 0.452 / 0.937 / 4.327 | 0.356 / 0.735 / 1.742 |
| FOUNDRY SKYLINE | 0.472 / 0.777 / 1.342 | 0.508 / 0.792 / 1.010 | 0.400 / 0.718 / 0.914 |
| PRISM CUT | 2.465 / 3.891 / 5.108 | 0.817 / 1.433 / 2.063 | 0.787 / 1.379 / 1.648 |
| MYCELIAL VAULT | 3.216 / 4.192 / 6.940 | 1.260 / 1.740 / 4.599 | 0.732 / 1.081 / 1.699 |
| RELAY FOUNDRY | 3.065 / 4.133 / 4.909 | 0.982 / 1.351 / 2.454 | 0.922 / 1.573 / 2.622 |
| Relay Mesa | 5.431 / 7.666 / 10.621 | 0.949 / 1.812 / 2.759 | 0.926 / 1.657 / 3.522 |

## Preparation and rows separately, milliseconds

Preparation includes Engine beginFrame, mode preparation and shared HUD text formatting. Rows include 240 actual Engine renderRow calls and the shared overlay. Hashing, parity checks and file output occur outside these timers.

| Scene | Quality | Preparation | Rows |
| --- | --- | ---: | ---: |
| AMBER RIFT AIRWAYS | Reference | 0.384 / 0.691 / 0.845 | 0.180 / 0.375 / 0.652 |
| AMBER RIFT AIRWAYS | Balanced | 0.444 / 0.889 / 1.406 | 0.172 / 0.302 / 0.396 |
| AMBER RIFT AIRWAYS | Fast | 0.295 / 0.618 / 1.295 | 0.177 / 0.327 / 0.513 |
| CRYSTAL TIDELANDS | Reference | 0.200 / 0.433 / 0.651 | 0.177 / 0.486 / 0.866 |
| CRYSTAL TIDELANDS | Balanced | 0.239 / 0.574 / 0.781 | 0.183 / 0.486 / 3.045 |
| CRYSTAL TIDELANDS | Fast | 0.161 / 0.340 / 0.605 | 0.186 / 0.530 / 0.744 |
| FOUNDRY SKYLINE | Reference | 0.290 / 0.576 / 0.875 | 0.178 / 0.393 / 1.005 |
| FOUNDRY SKYLINE | Balanced | 0.303 / 0.491 / 0.696 | 0.177 / 0.385 / 0.655 |
| FOUNDRY SKYLINE | Fast | 0.218 / 0.527 / 0.660 | 0.176 / 0.292 / 0.480 |
| PRISM CUT | Reference | 0.016 / 0.052 / 0.088 | 2.444 / 3.875 / 5.091 |
| PRISM CUT | Balanced | 0.016 / 0.049 / 0.098 | 0.798 / 1.384 / 2.046 |
| PRISM CUT | Fast | 0.016 / 0.067 / 0.180 | 0.759 / 1.341 / 1.629 |
| MYCELIAL VAULT | Reference | 0.016 / 0.018 / 0.099 | 3.200 / 4.176 / 6.923 |
| MYCELIAL VAULT | Balanced | 0.017 / 0.032 / 0.117 | 1.238 / 1.723 / 4.522 |
| MYCELIAL VAULT | Fast | 0.017 / 0.046 / 0.115 | 0.713 / 1.038 / 1.682 |
| RELAY FOUNDRY | Reference | 0.016 / 0.017 / 0.061 | 3.048 / 4.116 / 4.893 |
| RELAY FOUNDRY | Balanced | 0.017 / 0.022 / 0.072 | 0.964 / 1.334 / 2.437 |
| RELAY FOUNDRY | Fast | 0.017 / 0.022 / 0.111 | 0.903 / 1.557 / 2.604 |
| Relay Mesa | Reference | 0.021 / 0.055 / 0.095 | 5.411 / 7.644 / 10.599 |
| Relay Mesa | Balanced | 0.023 / 0.066 / 0.251 | 0.923 / 1.787 / 2.630 |
| Relay Mesa | Fast | 0.022 / 0.044 / 0.103 | 0.893 / 1.596 / 3.491 |

## Scene reset, fixed ticks and native mode storage

Reset rebuilds the current scene through Engine select, including the mode reset function's initial default Balanced preparation. It does not measure allocation or a transition to a different mode. The quality slots therefore measure the same reset operation. Reset p95 pools 360 retained resets per scene; tick p95 pools 720 fixed steps. Native mode sizeof is not total firmware RAM or a target heap measurement.

| Scene | Reset / scene construction p95 (us) | Fixed tick p95 (us) | Native mode bytes |
| --- | ---: | ---: | ---: |
| AMBER RIFT AIRWAYS | 1089.133 | 0.373 | 108,564 |
| CRYSTAL TIDELANDS | 1434.952 | 0.470 | 108,564 |
| FOUNDRY SKYLINE | 944.532 | 0.404 | 108,564 |
| PRISM CUT | 80.027 | 0.791 | 9,120 |
| MYCELIAL VAULT | 98.803 | 0.918 | 9,120 |
| RELAY FOUNDRY | 61.253 | 1.003 | 9,120 |
| Relay Mesa | 42.723 | 0.917 | 10,392 |

Combined native Engine sizeof is 108,872 bytes. The placement-constructor probe always initializes the default Aviator scene: p50/p95/p99 725.882 / 1073.836 / 1694.504 us. Its preallocated host storage excludes allocator latency.

The clock-pair p50/p95/p99 overhead is 0.017 / 0.022 / 0.026 us; this overhead is retained, not subtracted. Very small tick samples need this context.

## Checks and interpretation

The separate audit recomputed all 189 prepare, row and total percentiles from CSV, verified 40/40/40 execution positions for each quality, and matched source/output hashes. Reference/Balanced pixels and authoritative status matched in all 896 frame comparisons. Isometric Fast matched Balanced pixels and work in all 128 frames.

The original sequential-block report remains unchanged. Its row scope included hashing and retained 80 frames; this run excludes hashing and retains 120 frames. Absolute old/new times are not an equal-workload before/after speedup. Isometric Balanced/Fast uses an identical algorithm, so its timing discrepancy cannot substantiate an algorithmic gain. Aviator and Sideworld Fast modes explicitly change image quality.
