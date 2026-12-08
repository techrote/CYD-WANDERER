# Sideworld rolling coverage — measured selection

**Experimental / Draft / HOLD.** Retain the rolling coverage implementation as the ordinary Balanced renderer for the five successor stages. It reproduces the retained previous Balanced path and Reference pixels, uses the same 27,604-byte mode object, and reduces measured host preparation plus raster time in every tested scene and process group. Physical ESP32 timing remains NOT RUN.

## Exact source and evidence

This result belongs to source commit `cdc8403a8d6ea447ba04b97158aef240cfff8c2f`, not to a later documentation commit or the predecessor's archived binaries.

- [Exact-source Actions run 48173646975](https://github.com/techrote/CYD-WANDERER/actions/runs/48173646975).
- [Native job 147857815918](https://github.com/techrote/CYD-WANDERER/actions/runs/48173646975/job/147857815918), successful on 2026-12-08.
- [Native evidence artifact 16223153272](https://github.com/techrote/CYD-WANDERER/actions/runs/48173646975/artifacts/16223153272), named `expeditions-native-cdc8403a8d6ea447ba04b97158aef240cfff8c2f`.
- The native job generates `build/benchmarks/sideworld-coverage/comparison.json`, `all-raw-samples.csv`, per-process raw CSVs and logs, both executable hashes, compiler flags and source hashes. The workflow uploads the native, benchmark and visual-review directories; extraction must verify the resulting inventory.

The Actions artifact listing reported 6,356,443 bytes and SHA-256 `9ab5686658e5cf546e1197e3516c29658e87fb501e60bad2c867ce4f3e7d38a1`. That listing is metadata; it is not a substitute for the parent delivery's independent download, extraction and inventory verification.

## What changed

The previous new-stage Balanced path sampled neighboring geometry independently for each output pixel. The rolling path carries the overlapping left/right source samples forward across the row. Each source sample packs RGB565 colour and an explicit coverage value from zero to 256. Coverage is necessary because the same ladder hole or translucent water sample can lie over different decorative backgrounds at adjacent output pixels.

Four small integer sample values replace repeated source work. There is no image, row cache, second world, heap allocation or additional mode field. Frozen prepared state remains read-only while joined workers render separate rows. Arbitrary valid spans have their own initial samples and reproduce the full-row output.

Reference remains the independent unoptimized path. `SIDEWORLD_ROLLING_COVERAGE=0` selects the retained previous Balanced path solely for the engineering comparison; ordinary builds use one. Fast remains a distinct nearest-sampled quality and is not used to establish a matched-quality speedup.

Conservative full-frame occupancy-query budgets are 1,536,000 for the retained Balanced path, 616,320 for rolling Balanced, and 1,228,800 for Reference. These are source-owned bounds, not instrumented counts or measured CPU cycles.

## Matched measurement

Both binaries were compiled from identical source with C++17, O2, pthreads, no fast-math and disabled floating-point contraction; only the comparison macro differed. Each scene pose came from 1,550 ordinary fixed-step route inputs at seed `0x12345678`. Output was 320 by 240, alpha 0.37, optional parallax enabled, and identical guidance. Neither variant edits game state to choose a view.

The host was an Intel Xeon 6975P-C; the process was pinned to available CPU 0. Four process groups used retained/rolling/rolling/retained order. Each process warmed eight frames, then used 64 internal Reference/Balanced/Balanced/Reference samples per scene. This produced 256 Balanced observations for each variant and scene, with 5,120 complete raw quality samples overall. Hashing happened outside the measured prepare/raster interval. All frame hashes, including Reference, had to agree before a timing result could be admitted.

The table reports milliseconds. Percentiles use nearest rank. Every observation, including long tails, remains in the raw data. These are warm host measurements on a shared runner; cold startup, LCD transport, touch servicing, physical concurrency and sustained displayed FPS are outside this interval.

| Stage | Previous Balanced median | Rolling median | Median time reduction | Rolling p95 | Rolling p99 | Previous / rolling |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Glass Strata | 2.13997 | 1.19875 | 43.98% | 1.22139 | 1.23308 | 1.785 |
| Fungal Aqueduct | 2.79155 | 1.76972 | 36.60% | 1.78983 | 1.83244 | 1.577 |
| Counterweight Works | 2.70633 | 1.77233 | 34.51% | 1.79956 | 1.84168 | 1.527 |
| Aurora Causeway | 2.22432 | 1.34375 | 39.59% | 1.37609 | 1.40913 | 1.655 |
| Lantern Engine Vault | 2.75995 | 1.81369 | 34.29% | 1.84250 | 1.95996 | 1.522 |

All four paired process groups favored rolling in every stage. This does not erase variation: Fungal Aqueduct's longest rolling sample was 2.24095 ms and the final vault's was 2.17030 ms. The JSON retains both variants' minima, maxima and paired group ratios.

## Correctness independent of timing

The same exact-source native lane passed 83,294 preserved Sideworld checks and 227,838 successor checks. The successor witness completed eleven routes through direct binary Input, actual InputRouter keyboard events and one-contact footer/swipe events with identical authority on every tick. New focused snapshots exercise a physically closed gate, real passable shallow water, a ladder interior and a missed causeway jump into the lower void. Reference and Balanced pixels match at those views and at ordinary route transitions; arbitrary split spans and guard words are also checked.

The source includes actual joined native-thread row comparison and zero hot-path allocation checks. These do not qualify physical FreeRTOS, DMA or touchscreen timing. The earlier 227,678-check run belongs to the source before the four additional coverage snapshots; the later count is not a replacement label for that earlier source.

## Reproduce and limits

From the successor experiment directory:

```sh
python3 sideworld/compare_coverage.py --output build/benchmarks/sideworld-coverage
```

The runner requires exact output equality and unchanged mode size, retains unfavorable ratios, and records the source, binaries, host and flags. No general Xtensa speedup is claimed from x86 measurements. The classic ESP32 target must still be evaluated at its stock CPU and SPI clocks using the published physical-evaluation procedure; no board access was authorized or performed here.

## Framing follow-up on a second host

Source `8aa1e16ad5b86ed4f3f6ab8eedfe1a8a188a7eb2` deliberately changes only the new scenes' vertical camera framing, with new landmark captures and a shared contextual HUD. Its image hashes therefore differ from the earlier framing. Within this new source, retained Balanced, rolling Balanced and Reference still agree exactly. The unchanged 27,604-byte mode and both 83,294 legacy / 227,838 successor native checks passed again.

[Native job 147865586253 in run 48175865742](https://github.com/techrote/CYD-WANDERER/actions/runs/48175865742/job/147865586253) repeated the same 256-sample-per-variant ABBA design on an AMD EPYC 9V45 host, pinned to available CPU 0. Absolute times must not be compared with the preceding Xeon run to infer an effect of the camera change; CPU and visible work changed. The comparisons below remain paired within this one source and host.

| Stage | Previous Balanced median ms | Rolling median ms | Rolling p95 ms | Rolling p99 ms | Previous / rolling |
| --- | ---: | ---: | ---: | ---: | ---: |
| Glass Strata | 1.72775 | 1.00349 | 1.04191 | 1.07368 | 1.722 |
| Fungal Aqueduct | 2.29965 | 1.51754 | 1.56370 | 1.62868 | 1.515 |
| Counterweight Works | 2.22847 | 1.43026 | 1.47421 | 1.52461 | 1.558 |
| Aurora Causeway | 1.78577 | 1.07690 | 1.10850 | 1.12542 | 1.658 |
| Lantern Engine Vault | 2.29954 | 1.49513 | 1.54457 | 1.59690 | 1.538 |

All twenty paired process-group ratios favored rolling. Raw adverse tails remain visible: the rolling Fungal Aqueduct maximum was 2.49429 ms, and Glass Strata's maximum was 1.74123 ms despite a 1.00349 ms median. The result supports retaining the reuse optimization under the new framing; it remains host evidence, with no Xtensa cycle or physical displayed-FPS conclusion.

## Composed-world qualification at 114f3f

Source `114f3f39f93d109f872b8f114f9944398e1503ed` adds actual foreground occupancy, including canopies, shaft walls, arches and vault structures. The [native job 147879735178](https://github.com/techrote/CYD-WANDERER/actions/runs/48179900408/job/147879735178) passes 229,222 successor checks, including exact pixels at every ordinary route landmark, alongside 83,294 preserved checks. The mode remains 27,604 bytes. This source also includes the independent comparison-runner provenance hardening: initially empty output, before/after source and Git identity checks, complete output hashes and retained failed-process logs.

The matched comparison again used 256 Balanced samples per variant and stage, with four process ABBA groups on an Intel Xeon 6975P-C pinned to available CPU 0. Every Reference/retained/rolling frame hash agreed. Visible work changed with the composition, so these rows are a within-source comparison and do not establish a timing effect of the artwork relative to the earlier sources.

| Stage | Previous Balanced median ms | Rolling median ms | Rolling p95 ms | Rolling p99 ms | Previous / rolling |
| --- | ---: | ---: | ---: | ---: | ---: |
| Glass Strata | 2.16643 | 1.24125 | 1.26829 | 1.28745 | 1.745 |
| Fungal Aqueduct | 2.76446 | 1.74613 | 1.77351 | 1.83576 | 1.583 |
| Counterweight Works | 2.68206 | 1.70330 | 1.72786 | 1.75759 | 1.575 |
| Aurora Causeway | 2.21358 | 1.31288 | 1.34793 | 1.36033 | 1.686 |
| Lantern Engine Vault | 2.72700 | 1.74239 | 1.77011 | 1.80249 | 1.565 |

All paired groups again favor rolling. Counterweight's retained maximum of 3.20190 ms and rolling maximum of 2.02410 ms remain in the raw samples. The renderer is retained for exact pixels and repeatable host work reduction; its physical ESP32 timing remains NOT RUN.

## Complete-journey source requalification on EPYC

The repaired full-journey source `3a8515308dca8377aa9d3e894c9e65fe1e55ff52`
leaves the composed game geometry and rendering unchanged. Its
[native job 147904367572](https://github.com/techrote/CYD-WANDERER/actions/runs/48186818200/job/147904367572)
again passes 83,294 preserved and 229,222 successor Sideworld checks, with the
same 27,604-byte mode. It repeats the complete matched coverage comparison on
an AMD EPYC 9V74 80-Core Processor, pinned to available CPU 0. Four process
ABBA groups provide 256 Balanced samples per variant and stage.

| Stage | Previous Balanced median ms | Rolling median ms | Rolling p95 ms | Rolling p99 ms | Previous / rolling |
| --- | ---: | ---: | ---: | ---: | ---: |
| Glass Strata | 3.01254 | 1.80522 | 1.82680 | 1.89572 | 1.669 |
| Fungal Aqueduct | 3.97443 | 2.59827 | 2.63692 | 2.68216 | 1.530 |
| Counterweight Works | 3.81686 | 2.45543 | 2.49914 | 2.57322 | 1.554 |
| Aurora Causeway | 3.06098 | 1.86976 | 1.91640 | 1.95283 | 1.637 |
| Lantern Engine Vault | 3.86072 | 2.48380 | 2.54349 | 2.59205 | 1.554 |

Every Reference/retained/rolling frame hash agrees, including the same five
composed-world frame identities. All twenty paired process-group ratios favor
rolling. Long tails remain: Fungal Aqueduct's retained maximum is 5.42682 ms
and rolling maximum is 3.84704 ms; Counterweight's rolling maximum is
3.56476 ms against its 2.45543 ms median. No observation was removed for being
unfavorable.

These are within-source, within-host comparisons. Their absolute timings
cannot be compared with the earlier Xeon or EPYC 9V45 runs to infer a change
in the renderer; the machines differ. The separate full-film lane verifies
the ordinary Engine-key journey and decoded movie cadence. Neither benchmark
nor recording cadence establishes physical CYD display performance.
