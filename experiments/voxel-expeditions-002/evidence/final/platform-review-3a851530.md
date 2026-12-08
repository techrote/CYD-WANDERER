# Final independent platform review — source 3a851530

**Software, source and package gates: PASS. Physical acceptance: NOT RUN. Disposition: Experimental / Draft / HOLD.**

This is an evidence-only review of delivered source `3a8515308dca8377aa9d3e894c9e65fe1e55ff52`, tree `adc38218988eaed51472ffba251e2d080874919b`. It does not rebuild the candidate or change the identity of its binaries. Specialist C independently read the actual package, thread, firmware, native, sanitizer and extracted-browser job logs, parsed the final verification receipts, and reviewed the committed verification contracts. The named fresh CI jobs performed the downloads, extractions and browser runs. This review does not claim a local binary download or run after the executor became unavailable.

All 14 jobs in [Actions run 48186818200](https://github.com/techrote/CYD-WANDERER/actions/runs/48186818200) completed successfully. The companion [machine-readable review](platform-review-3a851530.json) retains the exact job IDs, runtime identities, resource receipts, partition layout, artifact hashes and qualification limits.

## Delivered packages

The [package artifact 16230625471](https://github.com/techrote/CYD-WANDERER/actions/runs/48186818200/artifacts/16230625471) is the outer Actions container, **46,172,445 bytes**, SHA-256 `1b015a4c3798ddb0bba333bfac741122604c6400a1b1db82b9aef9931f4c3249`. Its two inner deliverables have distinct identities:

| Inner ZIP | Bytes | Files | SHA-256 |
|---|---:|---:|---|
| CYD-VOXEL-EXPEDITIONS-002-BROWSER.zip | 30,515,879 | 548 | `fc07c0c628381939835ef07467c658b44c19a164b1040a90d833fd9b481f8e6d` |
| CYD-VOXEL-EXPEDITIONS-002-FIRMWARE.zip | 16,586,927 | 42 | `0e7d5443a7c95c6e82998b5e32431bb6623ca5252845e35798d910a93b2c372b` |

The independent reader checks ZIP CRCs, exact inventories, extracted hashes, Git source and tree, complete production inputs, package-copy sources, donor notices, embedded WASM, image headers, partition layout, application-to-ELF binding, map identity and compiler-owned resource descriptors. Every fresh runtime job accepted the same inner ZIP digests. [Package verification job](https://github.com/techrote/CYD-WANDERER/actions/runs/48186818200/job/147907300094).

All **63 package adversarial cases** passed, including three removal cases for selected raw benchmark CSV files and a shortened-film relabel that repairs outer hashes before testing rejection. Selected JSON, CSV, Markdown, log and patch measurements must exist and match their producer receipts. Native benchmark executables and reconstructed comparison C++ sources intentionally remain in the native artifact. The separate no-device flashing helper passed **24 cases**; no serial device was accessed.

## Actual extracted browsers and recordings

Linux and Windows Chromium **151.0.7922.34** and Firefox **153.0** each passed **76 assertions** from freshly extracted `file://` packages. These cover ordinary keyboard and single-contact pointer campaigns, all 40 packaged replay files, original routes, save validation, release fences, focus cancellation, scaled picking, scene transitions and bounded replay behavior. No runtime network request or browser error was observed. Both Windows jobs invoked the actual `000PLAY.bat` successfully.

The [cross-runtime job](https://github.com/techrote/CYD-WANDERER/actions/runs/48186818200/job/147910811608) compared **95 actual decoded 320×240 RGB frames and deterministic states** across all four runtimes. It also matched **13 new-scene openings** to the native captures. These comparisons concern decoded pixels, not compressed PNG byte identity.

The browser package contains **87 bound media inputs, 526 outputs and 40 replays**. The two new full Sideworld films are accepted as complete ordinary-input recordings:

| Film | Simulation ticks | Frames at 30 fps | Simulation duration | Movie duration |
|---|---:|---:|---:|---:|
| scene-3-journey.mp4 | 3,768 | 1,885 | 62.800000 s | 62.833333 s |
| scene-7-journey.mp4 | 4,615 | 2,309 | 76.916667 s | 76.966667 s |

The recorder drives `Engine.key → shared InputRouter → Sideworld.tick` and checks every position/progress sample against the qualified trace. It records an initial frame, every second fixed step and the final completion frame. Therefore `frames = 1 + ceil(ticks / 2)`; nominal movie duration is `frames / 30`, while simulation duration is `ticks / 60`. The small difference is explicit initial/final coverage. Accelerated host capture wall time is a separate measurement.

Scene 3 film SHA-256 is `97cc9cc72be9cd911beba31852b3c74ed0990dca13c582b9f5ed7af2cd300e90`; scene 7 is `2017b9326d4c31dc6bc1aa734ca24e299e7cb865f3b7fbcf216194cbe655afcf`. Their raw recorder receipts, compilation and encoder logs, trace hashes and exact 14-input source maps are included and independently bound. Short `scene-N-motion` films remain labelled excerpts.

## Classic ESP32 images and resource facts

Three separate images compile for the stock classic ESP32 configuration: 240 MHz CPU, 40 MHz LCD SPI, 4 MiB flash, no PSRAM, and two 5,120-byte DMA strips. There is no on-device full RGB565 framebuffer. The following values come from actual parsed ELF files and their compiler-emitted resource descriptors, accepted by the independent package reader.

| Mode | App BIN bytes | Free in actual app0 | Mode bytes | Engine bytes | Engine + DMA + declared stacks |
|---|---:|---:|---:|---:|---:|
| Aviator | 438,704 | 872,016 | 108,624 | 108,992 | 131,520 |
| Sideworld | 437,072 | 873,648 | 27,604 | 27,916 | 50,444 |
| Relay Mesa | 422,736 | 887,984 | 10,512 | 10,824 | 33,352 |

Each image has 25,316 bytes of static DRAM sections, 62,803 bytes of IRAM sections and 16 bytes of RTC no-init storage. Declared worker and loop stacks are 4,096 and 8,192 bytes; the bounded touch queue is 384 bytes. These numbers are storage facts, not runtime free/minimum heap or stack high-water measurements. RTOS metadata, peripheral drivers, DMA descriptors, allocator overhead and simultaneous temporary storage remain additional costs.

| Mode | Actual application SHA-256 | Packaged ELF SHA-256 |
|---|---|---|
| Aviator | `d78c56de8d9cb97acb552f81c14818f0ee047a5b708c4381364e8dfb767beeb3` | `5d8e7a8086ce7e39da09e28666aa0c10afba9cf1537ae3f944798af911b4950f` |
| Sideworld | `d348d3f0208505675f58077a6d3b8a8c672b15feff87ff8d2abfa2206ad5d290` | `e815f3e43d43d9687ee12068b4d761d2693e0d598361caa84fbcd50cc6458a65` |
| Relay Mesa | `154980acf4765df5bde2cbdf5c0c005a2b67bae9db4e4ddaffe80d5c012da744` | `91cf53fe4b426ce1d703c379922a5bbcee9495085b09869e2d9f83af5e8bb3aa` |

Each application description embeds the SHA-256 of its packaged ELF. Image headers, segment limits, XOR and appended SHA checksums pass. Maps are required and hash-bound to the build receipts, with linker structure and mode identity checks; memory figures are independently derived from ELF sections and the resource symbol.

The common 17,536-byte bootloader SHA-256 is `3d234a7471f67b013686dabd4dee7c1fa915c9928463616a94bc9297acf1abf8`. The pinned 8,192-byte `boot_app0.bin` SHA-256 is `f94c5d786a7a8fab06ac5d10e33bf37711a6697636dc037559ea19cc410a17f0`. Verified offsets are bootloader `0x1000`, partitions `0x8000`, boot-app/OTA data `0xe000`, application `0x10000`. Actual app0 capacity is 1,310,720 bytes. The package includes maps, ELFs, resource/build receipts, all four flash inputs and explicit-port tooling. [Firmware job](https://github.com/techrote/CYD-WANDERER/actions/runs/48186818200/job/147904367330).

## Native, sanitizer and real-thread scope

The actual common Engine witness passed **25,003 checks with zero observed hot-path allocations**. Mesa expeditions passed **1,975,947 checks**; Sideworld retained **83,294 original checks** and passed **229,222 expedition checks across 11 route variants**. Campaign progress passed 1,811 checks. The bounded Preferences transport and mode-isolation doubles passed 38 and 33 checks; the actual target adapter witness passed 74 checks.

The current Linux sanitizer lane passed with address, undefined-behavior and float-cast-overflow instrumentation. Its command is `tools/build.py host --sanitize`, without `--no-leak-sanitizer`. Historical local LeakSanitizer limitations remain historical and do not reclassify this lane as unrun. [Sanitizer job](https://github.com/techrote/CYD-WANDERER/actions/runs/48186818200/job/147904367468).

GCC 13.3 native and actual ThreadSanitizer runs each passed **5,113 checks over 20 scenes, 180 sequential/parallel frame pairs and 228 joined jobs executed on the second thread**. Both produced pixel hash 810703141. TSan started the witness and exited successfully; an unsupported runtime was not accepted as a pass. This exercises a persistent native `std::thread`, actual Engine projection and disjoint row spans. It does not qualify physical FreeRTOS scheduling, DMA timing or a real display. [Thread job](https://github.com/techrote/CYD-WANDERER/actions/runs/48186818200/job/147904367224).

## Performance evidence and bounded cave

The matched phase comparison covers all **20 scenes**, with 128 frames per quality, eight warmups and 120 retained frames. Quality order rotates every frame; each quality occupies each order position 40 times. Rows timing excludes hashing, while tick and scene-reset timings are separate. Reference/Balanced state and pixels match. Mesa Balanced/Fast is an exact alias; the observed paired median ratio 1.006795767 is timing variation, not an algorithmic gain.

On this run's AMD EPYC 9V74 host, Sideworld's isolated rolling-coverage comparison preserves exact pixels and 27,604-byte mode storage. Across five scenes its median baseline/candidate ratios range from **1.530 to 1.669**, with 256 samples per variant per scene. Mesa's focused cache witness records **3,072 samples across 12 exact poses**, adding 120 bytes to the 10,392-byte retained mode. Median retained/selected ratios range from **1.108 to 1.188**. Preparation medians increase in all 12 cases, while total medians improve. One total p99 regresses: Crown Observatory, scene 2 pose 0, rises from **1.189703 to 1.368246 ms**. The [current Mesa receipt](../mesa-comparison-3a85153.json) was compared directly to the actual native log and agrees exactly. Full distributions and raw samples remain in the artifacts. Earlier adverse values and rejected reciprocal/storage alternatives remain source-specific evidence. [Native/benchmark job](https://github.com/techrote/CYD-WANDERER/actions/runs/48186818200/job/147904367572).

Host timing does not establish device FPS. Target arithmetic disassembly establishes operation and call feasibility, without a cycle claim. The 40 MHz SPI payload limit for a full 320×240 RGB565 frame is approximately 32.55 fps before command, DMA, rendering and input overhead.

The separate cave retains **GO only as a bounded native geometry prototype**: packed 20×20×8 occupancy uses 1,600 bytes, the 160×120 indexed image 19,200 bytes, and the measured native object 21,368 bytes. Native and sanitizer witnesses pass 25,556 checks. Its real ordinary-key journey completes two beacons and return in 2,307 ticks with zero contacts; the recording has 386 frames at 10 Hz. The bounded core compiles for the target, but there is no fourth qualified firmware or physical-display claim.

## Custody, adverse evidence and remaining acceptance

The lineage job passes the 19-file protected baseline audit, all 299 preserved predecessor experiment files, the original 004 witness, donor notices and predecessor archive custody. Original delivered source `f6bffcf0a5f635e6dd6e3819a9bf587491f6a629` remains distinct from evidence head `bbc8293f35d3035cc28ba1631884af53911c07aa` and this successor. [Lineage job](https://github.com/techrote/CYD-WANDERER/actions/runs/48186818200/job/147904366910).

Source `32687be0a1d5bf65973ff418a63abec278990962` had a real media failure before complete Sideworld films: GCC rejected the attributed `fclose` pointer type under `-Werror`. Its native and target passes did not qualify its failed media/packages. Source 3a fixes the host recorder's deleter with a noexcept functor and passes the complete new pipeline. [Preserved failed job](https://github.com/techrote/CYD-WANDERER/actions/runs/48186066849/job/147902443434).

Physical LCD appearance, touch feel, displayed FPS, free/minimum heap, stack high-water, real worker/DMA/input timing, board transitions, NVS power-loss behavior and owner playthrough remain **NOT RUN**. No board was opened, reset or flashed. No merge, promotion or production release is implied.

Aviator retains deliberate authored course transfers rather than seamless streaming. The cave remains a research prototype. Ordinary-input routes prove actual controller traversal and deterministic completion; map-assisted fixtures do not establish unaided discoverability or owner satisfaction. These are explicit limits of the accepted software evidence.
