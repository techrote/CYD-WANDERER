# Crystal Run 020/021 — independent evidence

Draft/HOLD, PHYSICAL NOT RUN. This is evidence only, not a firmware modification.

- Active 019 app source: a520dca4b557bf50dd44d850d75056fd7c9d475e. Historical physical evidence-only advance: 15ed6f6461d946ce89214188a33a38ac00fd1865.
- 020 arithmetic/table: 48fdff4c3bc529afeb9d74f1168ceed9289370ca. Run https://github.com/techrote/CYD-WANDERER/actions/runs/48909631887 (3/3 success). Artifacts 16588066982, 16588406642, 16588431776.
- 021 scalar: 1203d486942acb042391a7ff7b08b4cff2f1bb4e. Run https://github.com/techrote/CYD-WANDERER/actions/runs/48910062622 (2/2 success). Artifacts 16588717578, 16587707303.
- All three firmware packages freshly downloaded; outer/inner CRC and 42 inner manifest members each verified. Application hashes, linked resource manifests and receipts checked. 020 arithmetic 466512 bytes, table 467072 bytes, scalar 466672 bytes. Static DRAM 25448; Session 32504 on all. New binaries not flashed.

## Exactness
476 full/banded/paired-field scenarios per variant, 73,140,256 transcript bytes per variant, SHA256 b725e94523f119f26caefc95085bf3560885cdd1f56c85bb4d22b16a50556939.
Independent GCC 14.2.0 source-package witness: 2,406,400 prepared rays (2,150,400 camera; 256,000 adversarial); both 020 arithmetic and 021 scalar matched the conservative public ray oracle bitwise. 2,391,568 hits, 245,347 diagonal hits, 128,088 triangulated hits, 612,951 shape checks, 35,833,609 steps. Independent transcripts 105,881,600 bytes each, SHA256 51070b4e5477e4d0892da989c30411f94ac0178fa06ed79ed825b9c3befece56. Test-only friend declaration in copied header, no production source mutation.

## Timing
Hosted matched 020 U-table/arithmetic median ratio 0.9771 (31 slower of 2856); 021 scalar/arithmetic ratio 0.6966130092717189 (0 slower of 2856), p50 2.595 vs 1.806 ms. Different hosts between campaigns; no direct cross-run absolute comparison.
Independent GCC 14.2.0 replay, 7 views * 4 ranges * 4 geometry modes * 2 job sizes * 4 repeats * 2 paired groups, ABBA + BAAB: 1792 paired groups; median scalar/arithmetic ratio 0.44215353560943316, 0 slower, 0 work-counter differences. P50 group means 4.260 vs 1.916 ms; p95 5.471 vs 2.251 ms; p99 6.358 vs 2.702 ms. Single-thread full projection; fixed camera; no DMA or rendering service. Host timing, not board speedup.
A separate occupancy-mask trial was deferred: 896 groups, median trial/scalar 0.9519838287817706, 179 slower; work counters only, no complete exactness qualification. Not in either candidate.

## Physical gate
021 first, vs exact 020 arithmetic, U-table off both; 40 MHz, matched A/H camera views at 64 range, hybrid, same actual worker/job rows, service policy, shading/surface/HUD. Compare both full and alternate field modes with endpoint status and elapsed wall time; fields are not full frames. 021 retains 020 text banner but emits cavern-scalar-dda enabled:true; use source and app hash. Then all seven views, ranges 48/64/96/128, four geometry modes, HUD on/off, movement at 8 and 12 cruise, STOP and owner control feel. Capture dropped ticks, ray and shape counters, input gap/drops, worker stack/heap, tear/combing and actual presents. Save is session-only; no NVS enablement.
Historical 019 result (different exact image): A/H 7.31/6.89 full FPS, 11.66/11.14 fields/s; ~5.83/5.57 updates per row per second. Current actual approved physical rollback must be identified and preserved. No erase/bootloader/partition change by implication.
