# CYD-WANDERER — selective mergedown and hardware efficiency 001

**Prepared 12 December 2026 UTC. Draft / HOLD throughout. Every newly compiled firmware image is PHYSICAL NOT RUN.**

The selective integration is ready for source review. Review **PR #12 first**, then the exact-output performance changes in **PR #13 on the frozen #6 stack**. Independent qualification is in #14. Full Roofed008 and opt-in warm/cool009 remain a separate visual/control lineage; #15 preserves that comparison without pretending its dependencies are part of #13. Two projection experiments remain isolated in #16. Native012 retains an unresolved linked-renderer isolation failure.

Exactly three specialists performed lineage/compatibility work, Roofed extraction/package work, and independent qualification/performance work. The parent reviewed the scope, contradictions, published identities and downloaded artifacts. No physical device or DevRig was accessed. Main and all seven donor heads remain unchanged. No donor was closed, no release was promoted, and no sibling repository was checked out or modified.

## Contents

1. **Review order and decisions** — The narrow landing order and why each item is reused, isolated, deferred or rejected.
2. **Exact source and evidence ledger** — Frozen commits, trees, stack relationships and CI provenance corrections.
3. **Download and rollback inventory** — Four new independent images, an actual offline evaluator, and preserved historical packages.
4. **Software qualification** — What executed, what matched, and what the evaluator does not emulate.
5. **Target resources** — App partition, RAM, DMA, stack and duplication accounting with measurement limits.
6. **Projection experiments** — Two separate changes, paired host results, exact pixels and memory tradeoffs.
7. **Historical physical evidence** — Matched identities, statistic distinctions and adverse results that remain relevant.
8. **Reproduction** — Pinned toolchains and commands for the actual source consumers.
9. **Future physical checklist** — Candidate-specific tests, acceptance measures and rollback conditions for issues #9/#10.
10. **Holds and preserved failures** — Remaining blockers and the exact evidence that would change each disposition.

## 1. Review order and decisions

| Item | Decision | Reason and next review |
| --- | --- | --- |
| [#12 common custody/compatibility guard](https://github.com/techrote/CYD-WANDERER/pull/12) | **Reuse; review first** | Main-based tooling and separately compiled compatibility witnesses. No firmware/runtime transplant. Its exact-source checks pass. Merge still requires owner authorization. |
| [#13 selected Roofed performance path](https://github.com/techrote/CYD-WANDERER/pull/13) | **Reuse on #6; physical HOLD** | Extracts joined projection and banded strip overlap, with all affected consumers repaired and tested. Both options boot off; #6's grid, controls, save behavior and 40 MHz default remain. |
| [#14 independent qualification](https://github.com/techrote/CYD-WANDERER/pull/14) | **Isolate as evidence** | Rebuilds the exact #13 candidate, exercises broader consumers and preserves historical custody. It is not another firmware implementation. |
| Full Roofed008 | **Isolate** | Its actual diff also changes Gouraud/surface rendering, BOOT/HUD ownership and experimental controls. Importing the whole diff would exceed an exact-output infrastructure change. |
| [#15 full008 → opt-in009](https://github.com/techrote/CYD-WANDERER/pull/15) | **Isolate; visual/physical HOLD** | The warm/cool feature depends on full008's lighting path. It is based on an immutable full008 reference, not on #13. App, tests and original art remain frozen; a separate test overlay supplies missing hardware mock declarations. |
| [#16 projection experiments](https://github.com/techrote/CYD-WANDERER/pull/16) | **Isolate; investigate u-table next** | Both changes preserve compared pixels. The table avoids the cache variant's large Projection/stack growth. Neither has a linked experimental image or board result. |
| Native #1 → #5 → #7 | **Isolate; defer runtime extraction** | The native patch/donor model and input/save contracts differ from Frontiers. Archived native012 ELF still links unrelated Plasma, Spectral and Warp implementations. No destructive removal of original effects was attempted. |
| Tangents #2 and historical Expeditions evaluator | **Isolate/preserve** | Authenticated original archive bytes are retained separately, with their actual earlier source identities. |
| Shared input/save runtime transplant | **Defer** | Main has no small shared runtime to receive both stacks without changing their contracts. The defensible common change is a compatibility/custody gate. |
| Roofed010 profiler, 011 wall detail, 012 coherent spans | **Isolate/defer** | Optional research only. None is native012. The profiler is excluded from normal firmware; no broad visual import or span speed claim was made. |
| Giant merge, implicit ancestry admission, hardware pass from CI, normal 80 MHz default | **Reject for this mission** | These exceed the selected changes or contradict the evidence. |

The Frontiers lineage remains #3 → #4 → #6, and the native lineage remains #1 → #5 → #7. A later merge plan must reassess the precise desired diff and base at that time; #13's successful tests do not admit all of #6's ancestry into main.

## 2. Exact source and evidence ledger

Pinned main is `c6e517f8e944f3591f6745862ce76149a28e50f5`, tree `cfc56b7b7d3bf795530629806908d99768811f01`. All seven frozen donor heads matched at intake and final readback. Complete merge-base/source preservation data are in `evidence/parent/P-donor-ledger.json`, `P-ci-intake.json`, the original checkout logs and A's source guard.

| Donor | Frozen source | Tree | Qualified evidence / scope |
| --- | --- | --- | --- |
| #1 course steering | `32f692c7a0603531149393045bf985794d2f3ec7` | `f2018302eec4bcdc331430c48b094fc3df78bf0a` | Historical host/flash and limited physical steering witness; no blanket touch acceptance. Native008 turning reference preserved. |
| #2 Tangents | `bbc8293f35d3035cc28ba1631884af53911c07aa` | `68c6e747cd3d9a570f9655adc0526e970a73049c` | [48148789450](https://github.com/techrote/CYD-WANDERER/actions/runs/48148789450), six Tangents jobs; synthetic checkout explicitly joined below. |
| #3 Expeditions | `af09c3a8910d68a6d1b41f305efc4a26929e0617` | `d3ed14ff477f0be286843497f51d7cc2d2c1c797` | [48190026277](https://github.com/techrote/CYD-WANDERER/actions/runs/48190026277), exact push, 14 Expeditions jobs. Supplied 48190032661 was inherited Tangents coverage. |
| #4 Frontiers003 | `e4c1ebc0b7634cd96e2f226e806f2dc767860263` | `c1f546898f2745ec9e615a10b43dba925af2cd94` | [48649995658](https://github.com/techrote/CYD-WANDERER/actions/runs/48649995658), exact push, 15 jobs. |
| #5 native011 | `0ad0603e0c5511a6be1c26ff9bdf12efefd953a0` | `3812af4c2b02fc90ccd16269fd5fe8f43c77534c` | [48637338494](https://github.com/techrote/CYD-WANDERER/actions/runs/48637338494), PR event but explicit source checkout in logs, nine jobs. |
| #6 Frontiers004 | `d830740d24ecd5405d8491469dba0b25e634b03a` | `53878ffbd48dfea922ca06c543ccde8edd56f0fb` | [48692383645](https://github.com/techrote/CYD-WANDERER/actions/runs/48692383645), exact push, 15 jobs. [48694124148](https://github.com/techrote/CYD-WANDERER/actions/runs/48694124148) separately reads back this source/archive; it does not recompile or establish real-time browser/board FPS. |
| #7 native012 | `38d90e7ac1bfb149c77f94e0fc65c147fb64da58` | `324b217bfb0af8ada7effcba2d9a454e6ddd99a0` | [48683779544](https://github.com/techrote/CYD-WANDERER/actions/runs/48683779544), exact push, ten jobs; [48686165156](https://github.com/techrote/CYD-WANDERER/actions/runs/48686165156) uses another workflow commit but explicitly checks out 38d90e7 for its two real-thread witnesses. No general physical acceptance inferred. |

The #2 checkout was synthetic merge `203f116fae33480e9ea0cf71af4c61e6a31e6c35`; its complete tree equals the frozen #2 tree. Supplied #3 run 48190032661 checked out synthetic `6e99c87bc95a9929d8a2f225f2eac9dcc3c26c66`; its tree equals #3, but only the inherited Tangents workflow ran. Both synthetic parents and complete-tree equalities are recorded. The actual exact-source Expeditions workflow above closes that coverage distinction.

| New PR / role | Final source | Tree | Correct base |
| --- | --- | --- | --- |
| #12 common guard | `e29ca0a39ea1d4b3c88426c0cdcdf47e19c23c3b` | `b2da2c2444372bb82ea3fa55884a5b70b0a4a4a5` | Main `c6e517f8…` |
| #13 selective image | `bf9dc27dabb87164baa7c28006404723b76c4449` | `8f29920fbc9df726d10d6794a6a316bd57060fbb` | #6 `d830740d…` |
| #14 independent evidence | `b1ee2a27015961520a1689d27020fd3c1ccd9785` | `a1d36d5370aee2e4d99808f973ca10eafae1fbc4` | #6 `d830740d…` |
| #15 archive wrapper | `c5253c40058f37ebd8f910c9b107180c66716499` | `4cb167532cdaa079d9f787f94b62dfd0fb2a141a` | Frozen full008 `738985df…` |
| #16 research | `d3671e89684f48d87207556880b4f725dd112cca` | `3cc68fd9aaaba0626a1c18f32beaeb9a4167c161` | Frozen full008 `738985df…` |

The full008 app source is `738985df0dd2dbcb73e22ba2d0d1985ff9c7f600`, tree `29cac65e708a6e7ce023f02482317ab1066135f0`. The 009 app source remains `7c60facb13d1e231f5d9c6dae0314ba02574874e`, tree `674923b134238fd92a7559b88b1d6932c645901c`; the wrapper commit is not the application commit. Evaluator packaging source is `c8414d82e31c927c199524ddef1e6f12eb05652b`, tree `308066c10d68f3344ba2505302b969072a71cb6a`, with application source still bf9dc27d.

## 3. Download and rollback inventory

The handoff ZIP contains `firmware/` with four independent, unchanged inner archives; `evaluator/` with the exact offline evaluator archive; `historical/` with the preserved native008 component backup; `evidence/` with source/CI/ELF/readback reports; `research/` with raw experiment archives; and `SHA256SUMS`. `TARGETS.json` maps every new app to source, tree, resource record and package hash. Each firmware archive contains its exact dependency inputs, compiled outputs, ELF, partition and toolchain receipts.

| Independent new image | Source | App bytes | App SHA256 | Physical state |
| --- | --- | ---: | --- | --- |
| PR6 / Frontiers004 baseline rebuild | `d830740d…` | 419,648 | `eb969c34db412f92aa2152214d0adb0ccce24ad6a46506e369379c897e1e2fd2` | **PHYSICAL NOT RUN** |
| Selected performance candidate | `bf9dc27d…` | 422,032 | `23b2076ed3ba966dc211c6e2706ce78e8fc444693eeb6f050d7ad05d864aef81` | **PHYSICAL NOT RUN** |
| Full historical008 source rebuild | `738985df…` | 473,968 | `9a3eae7e062ff09e733201920845c4e385c5850cf830158c61dcd946e94a55c7` | **PHYSICAL NOT RUN** |
| Full009 warm/cool source rebuild | `7c60facb…` | 475,024 | `f5ef490536765e9c03e799937e4a09cd6146ec65c5399678b98b4a5939b866b2` | **PHYSICAL NOT RUN** |

The internal build label `frozen006` means **PR #6 / Frontiers004**, not a Roofed006 revision. No new native image was substituted.

The offline evaluator is [artifact 16585070583](https://github.com/techrote/CYD-WANDERER/actions/runs/48903106645/artifacts/16585070583), 6,299,998 bytes, SHA256 `8f3ec8ac0e5b09b63bdc56ce95e7875571d236517dd497391afa75541798a424`. Extract it and open `web/cavern.html` for Roofed or `web/index.html` for the portfolio. Their independently compiled WASM is embedded in separate JavaScript files; a server is not required. Historical gallery navigation remains in the unchanged HTML, but gallery media are not part of this focused build. The packaged browser tests ran under Linux Firefox/Chromium; this mission did not claim a Windows browser run.

Historical Tangents and Expeditions archives are retained separately without recompression or alteration:

| Historical artifact | Actual source | Original outer bytes / SHA256 |
| --- | --- | --- |
| [Tangents 16209490203](https://github.com/techrote/CYD-WANDERER/actions/runs/48146207444/artifacts/16209490203) | `f6bffcf0a5f635e6dd6e3819a9bf587491f6a629`, tree `eda7ee378e5e1bebbce38fc41a8dac0df15f140d` | 21,984,892 / `36a4d19c2451d43b0931d10d0e0d094b647137adb38e5d10c5e6b5e93dc2f3d9` |
| [Expeditions 16230625471](https://github.com/techrote/CYD-WANDERER/actions/runs/48186818200/artifacts/16230625471) | `3a8515308dca8377aa9d3e894c9e65fe1e55ff52`, tree `adc38218988eaed51472ffba251e2d080874919b` | 46,172,445 / `1b015a4c3798ddb0bba333bfac741122604c6400a1b1db82b9aef9931f4c3249` |

Neither earlier package is relabelled as the later frozen donor tip. Native012 remains [its separate historical evaluator](https://github.com/techrote/CYD-WANDERER/actions/runs/48683779544/artifacts/16471579701): 23,620,973 bytes, outer SHA256 `1b8204c43a453fb1ec0c0c37e8003d93e0dca53e3985550688dd93f80b67257b`, exact source/tree as #7 above. Its inner `WANDERER-012-experimental.zip` is 17,270,251 bytes, SHA256 `4e50652bfadf4036eb39e26f153c907a7f440167dfa8c0368e9a3318bc6badd5`. It includes firmware, ELF, browser evaluator/source, complete source patch and receipts. The authenticated ELF and patch, not a reconstructed sibling checkout, supplied the linked-isolation evidence. The original outer archive is retained separately without alteration.

Native008's untouched component backup is `COM13-WANDERER-008-preservation.zip`, 460,399 bytes, SHA256 `b629cf1c8f1f2222620e5530a6df611613edb46cf5d447087085e835c5e25800`. Its app is 699,504 bytes, SHA256 `819a68a756255c1c4ab1a4e156304502e97d2c0d550ceeb5119789c3afa084d6`. Source patch commit `31980de50060d93cdcdd4fa7c5a8673ddce5e631` applies to historical donor `8a5cab55e814993361ba0aa3724746eacaa110a4`. This archive is a component backup, not NVS or a complete device backup. Archived CRLF JSON and the separately extended Git physical report remain unchanged.

**Physical rollback must use the exact accepted pre-test bytes and matching partition layout for the selected board.** These new baseline rebuilds are software comparison artifacts, not already accepted physical rollback images. Source rollback for #13 is frozen #6; full009/research source rollback is frozen full008. Do not mix bootloader/table/app components merely because filenames share a version. Individual package START-HERE files describe the recorded offsets; nothing here authorizes a flash, erase or reset.

## 4. Software qualification

[#12 run 48900175208](https://github.com/techrote/CYD-WANDERER/actions/runs/48900175208) passes at e29ca0a: 13 source identities, 25 preservation boundaries and 17 protected main files, plus nine independently compiled source/core combinations and 5,714 assertions. Eight current VEX2v2 roundtrips and eight labelled recipe1 migration fixtures pass. Old campaign and Roofed imports, corruption rejection, one-contact ownership, held input, modal fences, target-specific BOOT/HUD and no-reset transfers are covered where those APIs exist. Native012 has no corresponding durable campaign format and is not silently counted as a save-test consumer. Readback joined 594 archived source files to Git.

[#13 run 48901851572](https://github.com/techrote/CYD-WANDERER/actions/runs/48901851572) passes four jobs: exact output and three separately built images. The workflow explicitly checks out the PR source head rather than inferring it from the synthetic event SHA. The candidate-only new-dependency step is intentionally skipped for the two historical images. B's independent serial/concurrent/strip comparison covers 106 frames across three routes, 16,288,914 equal transcript bytes, and 278 adapter checks.

[#14 run 48902117444](https://github.com/techrote/CYD-WANDERER/actions/runs/48902117444) passes all three jobs; its candidate qualification gates use exact bf9dc27d. Broader host campaigns, board adapter, Crown import, prepared-ray consumers, ASan/UBSan/float-cast/LSan and two real-thread TSan witnesses pass. The independent harness compares **299 frames over three complete routes**, with **91,873,431 equal RGB565/ray/journal bytes**, SHA256 `49f2326d6de08570f0f7aa1612999b7667f9296cf61f21cc29510e81a92ae7e3`.

The actual candidate C++ modules compile to WASM. Firefox and Chromium each pass **75 original/Expeditions checks and 28 Frontiers checks**, with 39 new route records plus five Frontiers routes per browser. The historical native evaluator's 14 cases per browser were executed in prior custody run 48900245729; the final job authenticates that artifact and its unchanged custody script instead of claiming a fresh rerun. C's report gives the explicit source/artifact join.

The later [evaluator packaging run 48903106645](https://github.com/techrote/CYD-WANDERER/actions/runs/48903106645) rebuilds all ten outputs to the same hashes as the browser-tested receipt. Parent readback verifies all 487 package hashes, ZIP CRC and 45 source dependencies against bf9dc27d. The portfolio WASM is 184,815 bytes; Roofed's separate WASM is 51,490 bytes. This executes C++ algorithms and browser UI. It does not emulate ESP32 instructions, SPI DMA, physical touch, flash-cache behavior or RTOS contention.

[#15 run 48902677596](https://github.com/techrote/CYD-WANDERER/actions/runs/48902677596) passes its two jobs against the separately identified wrapper/app sources: 127 moving accent A/B poses, off-state restoration, ray/save parity, 21,308 unchanged glyph samples, 636 strip/reference frames and 318 surface/banded frames across three routes, plus 262 adapter/service/save checks. Missing hardware-mock API declarations live in a separate overlay that aborts if an unmodelled physical operation is called.

Parent readback independently checks all four firmware packages: outer and inner archive identities, member hashes, actual app partition, embedded source fingerprint and **119 Git/source joins**. C independently inspects the three main Roofed ELFs; 009's separate package gate checks its linked exclusions. Expected Cavern symbols remain; the checked unrelated game/render/DebugConsole namespaces are absent. Framework `console_*` symbols are not falsely described as a game debug console.

## 5. Target resources

All four Roofed images use the classic dual-240 MHz ESP32, no PSRAM, 4 MB device flash, 160×120 internal indexed rendering and a 320×240 RGB565 panel. Their actual app0 partition is **1,310,720 bytes at 0x10000**. Forty MHz is the normal reference. Full historical008/009 retain their own historical experimental options; those options were not imported into the selective normal path.

| Resource (bytes) | PR6 baseline | Selected candidate | Full008 rebuild | Full009 rebuild |
| --- | ---: | ---: | ---: | ---: |
| Linked app | 419,648 | 422,032 | 473,968 | 475,024 |
| Static DRAM | 25,368 | 25,376 | 25,408 | 25,408 |
| IRAM sections | 62,803 | 62,803 | 62,803 | 62,803 |
| Cavern | 25,932 | 25,932 | 27,704 | 28,220 |
| Target Session | 26,016 | 26,020 | 27,796 | 28,312 |
| Session + DMA payload | 36,256 | 36,260 | 38,036 | 38,552 |
| Above + allocated task stacks | 48,544 | 48,548 | 50,324 | 50,840 |

The selected change adds **2,384 app bytes, eight static-DRAM bytes and four Session bytes**, with no extra DMA buffer or task allocation. Each image has two 5,120-byte DMA strips, a 4,096-byte worker stack and an 8,192-byte loop stack. The 384-byte touch queue is already included in static storage. The indexed frame is 19,200 bytes and the packed volume 6,144 bytes; neither is duplicated by the selected change.

The candidate's compiler reports per-function frames of loop 496, prepare 144, startProjection 144, projectThrough 176 and projection callback 112 bytes. Its Projection is 92 bytes with at most two declared copies. Those object costs are already represented in the relevant compiler frames; adding 184 again would double count. These frames are **not a transitive stack peak**. The allocated stack payload is an explicit reservation, not measured consumption. Driver/RTOS metadata, semaphore, allocator overhead and maximum simultaneous temporaries are additional. No runtime minimum heap, largest free block or physical stack high-water is available; the table is an accounted lower bound, not a fabricated peak estimate.

There are at most 96 traversal steps per ray and 1,843,200 per frame. Input acquisition callbacks occur every four internal rows, 30 per frame; simulation/input dispatch remains outside the joined frame. The elapsed-work yield budget of 8 ms plus a chunk is **not an 8 ms input-to-motion guarantee**.

Analytically, 12 FPS permits 83.333 ms or 20 million elapsed cycles per 240 MHz core; the 10 FPS floor permits 100 ms or 24 million. Forty/48 million combined cycles assume full dual-core utilization and do not predict speedup. A complete RGB565 panel frame requires an ideal 30.72 ms of 40 MHz wire time before commands; an exposed DMA wait near 1.2 ms is the non-overlapped remainder, not the whole transfer.

## 6. Projection experiments

[#16's final run 48903436658](https://github.com/techrote/CYD-WANDERER/actions/runs/48903436658) compares two one-change variants against the **actual full008 prepared-ray baseline**. Columns caches horizontal camera products. U-table replaces repeated screen-X expressions with identical precomputed values and does not contain columns. Fixed compiler flags, route/camera snapshots, quantization, ABBA/BAAB pairing and changed link order keep the comparisons attributable.

Each replica covers 203 correctness poses, 817 full RGB565 comparisons and 62,745,600 pixels with identical ray/save/frame identity. The final timing cohort explicitly covers **58 poses in both HUD states**, including camp, close blue wall, grazing angle, long view, connector, restored room, import and moving turn: 2,784 paired groups per variant. All raw CSV, generated patches, target objects and per-pose p50/p95/p99 are preserved. Earlier 34-pose timing cohorts omitted named cases and remain labelled preliminary; their negative groups were not discarded.

| Corrected cohort | Columns median candidate/baseline | Slower groups | U-table median candidate/baseline | Slower groups |
| --- | ---: | ---: | ---: | ---: |
| Hosted GCC13.3 | 0.944075 | 17 / 2,784 | 0.945491 | 47 / 2,784 |
| Local GCC14.2 | 0.973955 | 655 / 2,784 | 0.955245 | 333 / 2,784 |

Hosted medians are about **5.6% and 5.5% lower projection time**; local results are about 2.6% and 4.5%. They are host observations, not CYD FPS or a guarantee for every pose. The two variants ran in separate jobs, so their absolute times are not a direct ranking.

| Hosted projection distribution, microseconds | Prepared p50 / p95 / p99 | Variant p50 / p95 / p99 |
| --- | ---: | ---: |
| Columns | 1,396.925 / 1,836.396 / 1,974.999 | 1,319.870 / 1,743.169 / 1,877.665 |
| U-table | 1,354.156 / 1,822.466 / 1,943.985 | 1,280.305 / 1,728.868 / 1,837.735 |

Target object evidence makes the memory tradeoff clear. Columns grows Projection **100 → 1,380 bytes** and prepare's compiler frame **192 → 1,456 bytes**; two live Projection declarations can duplicate the extra storage. U-table adds a **640-byte read-only symbol**, leaving Projection, Session, Cavern and those stack frames unchanged. Prefer u-table for the next opt-in investigation on memory cost, without claiming superior speed. No newly linked experimental firmware was produced; linked app growth and flash-cache effects remain unknown.

The 010 profiler design was inspected, but no profiler was inserted into normal firmware. Phase-level native projection and RGB565 conversion distributions are available; physical traversal versus shading cycles, both cores' active/idle fractions, dispatch/join tails, strip/DMA overlap and input-age distributions are not. The detailed report retains RGB565-row tail regressions as well as projection improvements. No host duration was converted to a board FPS estimate.

## 7. Historical physical evidence

The [COM9 full008 report](https://github.com/techrote/CYD-WANDERER/blob/dc71bc0a3dc4fbe94d600492d7f5dcf3bd7bfc8a/experiments/voxel-frontiers-003/docs/roofed-atlas-perf/COM9-SURFACE-008.md) records one fixed Gouraud pose near 12.47 completed FPS at 40 MHz, projection near 64 ms and exposed DMA wait near 1.2 ms. Dense interval medians 77.105/77.101 ms and sparse wall-count throughput 12.47 FPS are different statistics. Sparse windows were only around 3.7 seconds, without active touch, and included discarded simulation ticks. They are not route-wide acceptance.

That physically flashed app was **474,480 bytes**, SHA256 `16f2a36939fa7c669ee458fac7d0dc81d86fd1a6ac458079d279bb425ec3cd3f`; the new source rebuild is different. Frequent status polling reduced throughput to roughly 9.3–9.5 FPS and caused a 224.979 ms worst interval in the reported comparison. The owner's hitch-gone observation followed closing the serial monitor. Do not reproduce constant logging in normal play or use it to claim unperturbed performance.

The [COM9 009 report](https://github.com/techrote/CYD-WANDERER/blob/8e860525651792c26ad19507954519c7d17e31ed/experiments/voxel-frontiers-003/docs/roofed-atlas-perf/COM9-ACCENT-009.md) authenticates flash readback and a limited lamp sighting. Its physically flashed app was **475,536 bytes**, SHA256 `3377f7d67a330c42de64e291b9d3a80671c8cbba617ada875052847ba0261928`. The camera moved between observations; this does not establish matched-pose accent FPS or complete visual acceptance. The owner still reported weak wall/navigation cues.

[Issue #10's earlier physical records](https://github.com/techrote/CYD-WANDERER/issues/10#issuecomment-7629600853) also retain 5.76 presented FPS on one moving #6-era window, discarded simulation time, and later stationary grid/flat/parallel comparisons. A sampled inverse interval, simulation ticks/s and completed frames over wall time must remain separate. This mission performed no new physical test and does not erase these adverse results with a green software run.

## 8. Reproduction

Pin full source commits rather than moving branch tips. Exact workflow YAML and package receipts are part of the source/evidence, and the independent qualification runner materializes its consumers from the recorded Git objects. Use new output directories because custody tools refuse to overwrite evidence.

At #12's exact source:

```sh
python3 tools/selective_mergedown/audit.py --output /tmp/cyd-audit-new/source.json
python3 tools/selective_mergedown/compatibility.py --cxx g++-13 --output /tmp/cyd-compatibility-new
```

At #14's exact source, with frozen objects available:

```sh
CXX=g++-13 python tools/selective_independent/core.py --candidate bf9dc27dabb87164baa7c28006404723b76c4449 --candidate-tree 8f29920fbc9df726d10d6794a6a316bd57060fbb --output qualification-new/core
```

At the exact candidate, from `experiments/voxel-frontiers-003`:

```sh
python tools/build.py host
python tools/test_cavern_adapter.py
python tools/test_cavern_adapter.py --sanitize
python tools/test_crown_compatibility.py
python cavern/inspect_target.py
python cavern/run_ray_setup_comparison.py
python tools/build.py web --emxx /path/to/pinned/emsdk/upstream/emscripten/em++
python tools/test_browser_expeditions.py --browser firefox
python tools/test_browser_frontiers.py --browser firefox
python tools/test_browser_expeditions.py --browser chromium
python tools/test_browser_frontiers.py --browser chromium
pio run -e cyd-cavern-research
```

Use the workflow for full target-object, TSan, packaging and final source-hash gates; the above is a readable subset. A compilation database must be generated **before** the final normal image build when reproducing stack inspection. Stack-only objects must not replace or relink the authenticated image.

Pinned firmware chain: PlatformIO **6.1.18**, espressif32 **7.1.3**, Arduino framework **4.20017.260907+sha.dcc1105b**, Xtensa GCC **8.4.0+2021r2-patch5**, esptool **2.41100.260830**, SCons **4.40801.0**, LovyanGFX **1.2.32**, and XPT2046 source `d57f64c8b5f2bc5b8d10d121550806eeff7b06d9`. Package receipts retain installed manifests and hashes. Fixed C++ flags are `-O2 -fno-fast-math -ffp-contract=off`. WASM uses Emscripten **3.1.74** from emsdk `3d6d8ee910466516a53e665b86458faa81dae9ba`; browser automation uses Playwright **1.62.0**. Hosted native compiler is GCC13.3; local observations use GCC14.2 and remain separate.

The native full source is not reconstructed here because it requires a historical sibling donor. The original complete patch and compiled archive are preserved. That limits new native build/isolation qualification; it is not permission to fabricate replacement firmware or alter original effect sources.

## 9. Future physical checklist

Use the existing [standing register #9](https://github.com/techrote/CYD-WANDERER/issues/9) and [Roofed research/control issue #10](https://github.com/techrote/CYD-WANDERER/issues/10). These are future tests; **every new image above is PHYSICAL NOT RUN**. Current board identity, available slot, applicable operation authorization and exact pre-test rollback must be established locally. Historical COM labels do not identify today's device.

For #9, compare the new PR6 baseline and selected candidate at the hashes above, after preserving the actually accepted pre-test bytes and progress. Use identical board/power/panel configuration, 40 MHz, scene/camera/seed and paired order. Confirm both optional paths boot off on the selected candidate; frozen #6 has neither switch. Compare all four candidate states without changing look or controls: `v=0,b=0` serial/full-frame, `v=1,b=0` joined/full-frame, `v=0,b=1` serial/banded overlap, and `v=1,b=1` joined/banded overlap. Include camp, close blue wall, grazing angle, long view, ladder/connector, restoring a room and sustained moving turns. Record completed LCD frames over wall time, frame p50/p95/p99, actual simulation rate and dropped due ticks, touch drops, worst service gap and input-age distribution where instrumentation can measure them. Do not substitute simulation ticks for displayed FPS.

Require **12 FPS target / 10 FPS ambitious-route floor** on the predeclared route windows, unchanged output/orientation cues, no new hitch, no reset or corrupted save, no unintended motion, and no degraded owner steering response. Use sparse endpoint collection or a separately identified diagnostic target; if a quantity cannot be measured without altering the test, mark it unmeasured and retain that hold. A few serial snapshots cannot establish p99. Record idle/moving cases and both existing HUD states only on targets that actually support them. #13 preserves #6's BOOT pause behavior; full008/009 use their distinct BOOT/clean-HUD behavior.

Exercise one-contact ownership, centre drag crossing regions without recapture, release/fresh press, STOP, menu/inspect/ladder interruption, held input, return from every modal state, old-save import, current roundtrip and no-reset scene transfers where applicable. Measure minimum heap/largest block and task high-water with a separately identified diagnostic method, then reconfirm normal-image feel. Any corruption, unintended motion, reset, new hitch, source/hash mismatch or below-floor acceptance route keeps HOLD and restores the exact pre-test image/configuration. Below-floor true-3D work remains eligible as labelled research.

For #10, the independently packaged full008 and009 images form the appropriate visual A/B. Test 009 accent off versus on at matched poses, both HUD states, moving turns and wall/glyph/ladder views. Require unchanged controls, restored off-state output, readable orientation cues and owner approval of the warm lamp/cool surroundings. A lamp sighting alone is insufficient. The proposed edge-look control is **not implemented by this mission**; if commissioned separately, test captured edge pitch without heading/throttle changes, centre drag across the edge without handoff, release, immediate fresh steering, STOP, ladder interrupt/resume and menu roundtrip against the praised original controls.

U-table is the first proposed memory-conscious performance follow-up, but it requires its own linked image, partition/resource receipt and exact rollback before any board test. Neither current research artifact is flashable firmware. Native012's renderer exclusion remains a separate source/build task; its ordinary **20 FPS floor** must not be substituted for Roofed's research policy.

## 10. Holds and preserved failures

The independent review found failures that narrower green jobs had missed: missing new compute-header dependencies in prepared-ray/Crown consumers, a stale Session size assertion, and an initially blocked WASM run. Those consumers were repaired and the **final exact candidate** was rerun successfully. An early shallow historical checkout and compilation-database/build-receipt ordering problem were also corrected without weakening the receipt gate. The first 009 test run lacked historical mock declarations; the overlay now aborts on unmodelled operations rather than pretending to simulate them. First research timing omitted named cases; the corrected run explicitly includes them and retains all earlier results.

Local ENOSPC/executor loss erased some temporary observations, and local LeakSanitizer initialization failed under the executor environment. Those attempts are not represented as passes. Fresh hosted source-bound runs, including a real LSan pass, and downloaded readbacks supply the final evidence. Negative row-conversion tails and hundreds of slower local research groups remain in the reports.

Native012's actual archived ELF, SHA256 `4117e4ec0cc7e9df8203d369d94331d14ee8dd9d3b71d114ebdcfedb3c938781`, defines Plasma/Spectral/Warp factories, rendering methods and vtables. These are executable linked symbols, not just debug strings. Family separation from Roofed passes, but strict unrelated-renderer exclusion remains **HOLD**. Whether all those effects are reachable from the normal UI was not proved. A separate target-specific registry/source filter, full authenticated build and preserved original effects would be needed to change that decision.

The source-review hold on #12 changes only after owner review and explicit merge authorization. #13's software qualification is complete; physical acceptance remains pending the checklist. #15 remains held for its full008 dependency and independent visual/control acceptance. #16 remains research until a separately packaged image and matched board result justify promotion. This handoff claims a reviewable selective stack, not production or hardware completion.
