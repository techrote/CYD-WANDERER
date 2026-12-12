# COM9 native row dispatch sensitivity · 03:15 UTC slot

This is one software-only workload study, **not a timing or hardware pass**. Exact installed scalar DDA anchor `1e579c617395fd44cb869ee819696d10527cc40b` and [02:57 physical witness](../2026-12-12T0245Z/COM9.md). Flash, USB, scene, camera, panel clocks, touch settings and firmware were unchanged.

Replayed 336 strict 320×240 frames over all seven standard views, four geometry modes, and ranges 12/32/64/128, including moving turns. The host functions produce the same RGB565 and unshaded-ray digests as the earlier witness. An independent scalar ray pass recorded 80,640 rows of `steps` and shaped-cell tests. Simulated two-core split cost = the heavier lane in each contiguous row job, summed over the frame. Work units per row = 640 (approximately a fixed sample term) + real DDA steps + shape weight × shape tests, with sensitivity at weights 0, 8 and 24. It ignores CPU instruction differences, caches, memory contention, task dispatch, DMA and touch scheduling. No assertion that the cost formula is cycle-accurate. Preserves real ordered output and guard calls in shipped code; this is a scoring replay, not a new renderer. The synthetic ordered-gradient control detects parity/contiguous differences.

| Shape weight 8 | Median work vs 4 contiguous | Jobs / service opportunities per frame | p95 longest job vs 4 contiguous |
|---|---:|---:|---:|
| 2 contiguous | 99.72% | 120 | 0.507× |
| 4 contiguous, installed setting | 100% | 60 | 1.000× |
| 4 parity | 99.69% | 60 | 1.003× |
| 8 contiguous | 100.62% | 30 | 2.000× |
| 8 parity, existing opt-in path | 99.66% | 30 | 1.997× |

**Takeaway:** modeled row balancing alone moves less than one percent at the median. The existing 8-parity mode is interesting only if halving dispatcher overhead produces a meaningful gain without delaying touch; its modeled longest job nearly doubles. The apparent benefit for 2-row batches is shorter waits between input-service opportunities, not more throughput. Prefer a paired, same-UART-cadence physical check of existing 4 vs 8 after the owner is done playing, and separate budgeted-service traces before changing behavior. No new firmware candidate from this proxy.

**Reproduce:** copy [capture.cpp](capture.cpp) into a scratch directory; build against the exact anchor's `cavern/cavern.cpp` inside the voxel-frontiers project with GCC 14.2, `-O2 -std=c++17 -fno-fast-math -ffp-contract=off -fno-access-control -DCAVERN_NIGHT_FOREST -DCAVERN_NIGHTWOOD_LONG -DCAVERN_SHAPE_LAB -DCAVERN_CRYSTAL_RUN -DCAVERN_SCALAR_DDA -Icavern -Ivendor/visions/include`. Run `./capture rows.csv > witness.json` and `python score.py rows.csv > results.json`. Raw rows SHA-256 `b0e034931cd26944ba6bbcfd603073cae2c11c6b6b08058fe81233dddd2aece1`. [Results](results.json) · [original matching frame/ray witnesses](witness.json).
