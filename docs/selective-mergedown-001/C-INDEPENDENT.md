# Independent selective-mergedown qualification

**Draft/HOLD. PHYSICAL NOT RUN.** This topic contains independent evidence and tests only. It changes no firmware, assets, scenes, source snapshots, historical packages, or physical records.

## Frozen review subjects

| Subject | Exact source | Tree |
|---|---|---|
| Roofed base #6 | d830740d24ecd5405d8491469dba0b25e634b03a | 53878ffbd48dfea922ca06c543ccde8edd56f0fb |
| Performance extraction under independent qualification | bf9dc27dabb87164baa7c28006404723b76c4449 | 8f29920fbc9df726d10d6794a6a316bd57060fbb |
| First common-infrastructure readback | 4cd29fb1ec76f0123f9c57d5adc8fc561aa0417a | c65934630ef4c868b2e2fba3773f1f3d401eecfd |
| Native012 historical source | 38d90e7ac1bfb149c77f94e0fc65c147fb64da58 | 324b217bfb0af8ada7effcba2d9a454e6ddd99a0 |

A reviewed source patch is not a passed run. The workflow artifacts record actual run/event/commit, commands, compiler, source trees and output identities. Candidate advancement requires a new pinned qualification or an explicit source-dependency equality join.

## Independent findings

- The initial performance extraction cdec75b2a8b97931fee68c14b635390558913498 broke two existing consumers: the retained-source prepared-ray comparison and Crown journal importer. Both failed because their isolated build lacked the newly required visions/compute.h. The Xtensa object inspector also lacked the dependency. The corrected source above supplies the complete consumer dependencies; fresh qualification is required.
- Common infrastructure 4cd29fb was independently source-reviewed and exact push run 48899071418 was read back: 13 sources, 24 preservation boundaries and nine separately compiled VEX2/CAV3 compatibility combinations passed. Review requested a current-HEAD protection check in addition to historical-source checks; A supplied that in ec3fa3e015383766ed8feafe8468458d896953d6.
- Native012 ELF 4117e4ec0cc7e9df8203d369d94331d14ee8dd9d3b71d114ebdcfedb3c938781 contains actual linked Plasma, Spectral and Warp constructors, renderers and vtables. This is a strict unrelated-renderer-exclusion HOLD, not a mere debug-name match. Ordinary travel UI is limited to four routes; broader-console reachability has not been established. Preserve those original effect sources and historical images.
- Initial local #6 native campaigns, 252 adapter checks and 5,359 checks under ThreadSanitizer completed. Their /dev/shm receipts were lost when the execution environment disconnected. Those prior observations are not substituted for durable CI evidence. Initial ENOSPC and LeakSanitizer-under-ptrace failures remain adverse observations; no leak pass was claimed. Fresh cloud jobs retain their own evidence.

## Reproduction and scope

Run tools/selective_independent/core.py with the exact candidate and tree above. It compiles the same independent witness against separate unmodified #6 and candidate sources. It compares every final RGB565 byte (both Session overlays and raw core rows), ray counts and journal bytes through three complete routes, ladder/restoration poses, moving interpolation, stationary yaw/pitch sweeps and paused menus. Candidate serial, concurrent, banded serial and banded concurrent paths must agree. The acquisition callback verifies caller-thread ownership, 30 callback points, and rejection of input/simulation mutations while a frame is owned. These are native witnesses, not physical touch timing.

The full job also runs both snapshots' original host campaigns, actual adapter mocks, historical Crown journal import and prepared-ray comparison; candidate adapter ASan/UBSan/LeakSanitizer, original thread witnesses and independent concurrent-frame ThreadSanitizer are required. A separate job builds the candidate's actual C++ WASM modules using pinned Emscripten 3.1.74 and runs original routes and Roofed controls in Firefox and Chromium.

The custody job downloads four frozen historical archives by artifact ID and outer SHA256, verifies nested package hashes, and independently parses the historical native Xtensa ELF and its application binding. It launches the authentic offline native012 WASM evaluator. WASM executes compiled scene/input code with browser DOM; it does not model Xtensa instruction timing, SPI DMA, flash cache, resistive-panel acquisition, RTOS contention or real CYD FPS.

## Physical and performance limits

The classic CYD reference is 240 MHz per core, no PSRAM, 4 MB flash, 320×240 RGB565 and 40 MHz LCD SPI. The raw full-frame SPI payload alone is 30.72 ms before commands. An exposed DMA wait near 1.2 ms does not mean the transfer took only 1.2 ms; most wire time can overlap projection. Twelve FPS allows 83.333 ms and 20 million cycles per core; ten FPS allows 100 ms and 24 million cycles per core. The two-core totals are only theoretical aggregate budgets.

Historical 008's sparse wall throughput near 12.47 FPS corresponds to approximately 80.19 ms per counted frame, while its dense displayed-interval medians were approximately 77.10 ms. They are different measurements. Fixed-pose projection near 64 ms is not a route-wide p95/p99, input-age, or owner-acceptance result. Continuous status logging caused adverse hitches in the historical record. Every new image remains PHYSICAL NOT RUN; do not promote 80 MHz or convert host timing into CYD FPS.

## Follow-up after broad consumer qualification

Initial independent run48900245729 at95aeb036a526aa5e6e1da8149ed8b43429f385e1 passed allfour historical custody archives and14offline native012 cases in each browser. The original fullhost campaign exposed a stale Session-size assertion: the new projection pointer and64-bit alignment make the host Session26032bytes versus the historical26016. Candidate corrections retain an explicit architecture-aware guard; target Session is26020bytes and Cavern remains25932bytes. This was a test-contract update reflecting declared pointer cost, not removal of a resource gate.

The finalcore/WASM jobs are now pinned tobf9dc27dabb87164baa7c28006404723b76c4449. The custody source is unchanged from95aeb036; its separate job re-downloads artifact16584500067, verifies SHA2566d44561c952cefb7dabcf6f8e8c008236e045029d43531876f8be2bd34581808, verifies the actualfour artifact results and both14-case browser results, and preserves the strictnative renderer HOLD. It does not silently describe the earlier browser execution as a new run.
