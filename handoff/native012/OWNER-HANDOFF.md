## Selected evaluation candidate

**Experimental / Draft / HOLD. Physical owner acceptance: NOT RUN.** The corrected source is [`38d90e7ac1bfb149c77f94e0fc65c147fb64da58`](https://github.com/techrote/CYD-WANDERER/commit/38d90e7ac1bfb149c77f94e0fc65c147fb64da58), tree `324b217bfb0af8ada7effcba2d9a454e6ddd99a0`. [Exact-source qualification run 48683779544](https://github.com/techrote/CYD-WANDERER/actions/runs/48683779544) passed **all ten jobs**, including actual Windows native execution, Windows/Linux Firefox and Chromium, native production-path witnesses, ASan/UBSan, forest comparisons and the stock ESP32 build.

A separate [focused ThreadSanitizer run48686165156](https://github.com/techrote/CYD-WANDERER/actions/runs/48686165156) also passed against that exact frozen product source. Both instrumented runtimes started and returned zero without race warnings, suppressions or runtime accommodations. Its scene witness observes actual non-main-thread compute, four joined-worker lifetimes, twenty route/forest-mode cases, 1,920 simulation frames and 480 exact serial/parallel RGB565 frame comparisons; the existing shared display-worker ownership witness also passes. [Concurrency receipts and logs, artifact16473684340](https://github.com/techrote/CYD-WANDERER/actions/runs/48686165156/artifacts/16473684340). Harness source is separately preserved at `9801b75e1e5d53dcfd950e88262f81910718785f`, without changing the qualified product tree.

The parent's [normal-interface review48686082869](https://github.com/techrote/CYD-WANDERER/actions/runs/48686082869) passed on the downloaded products, including actual 011/012 Win32 windows and the ordinary Firefox minimum-rate comparison. See the [consolidated owner evaluation index](https://github.com/techrote/CYD-WANDERER/blob/handoff/exploration-definitive-004/docs/continuation-004/OWNER-EVALUATION-INDEX.md) for the selected native, voxel and Living packages. The qualified 011 remains preserved at `0ad0603e0c5511a6be1c26ff9bdf12efefd953a0`; historical 008/010 branches, releases, source and assets are unchanged.

## Direct owner downloads

GitHub Actions downloads are outer archives. Extract the named inner ZIP, then extract that ZIP and run **000PLAY.bat**. No server or network is needed for playback after extraction.

| Package | Verified download | Inner ZIP bytes | Inner ZIP SHA-256 |
|---|---|---:|---|
| Standalone Windows explorer, matching offline browser, actual gameplay and native route gallery | [Windows artifact 16474080015](https://github.com/techrote/CYD-WANDERER/actions/runs/48683779544/artifacts/16474080015) | 10,375,136 | `324ca74e08e8658f6bab594c7019cd9fe9dec7fd95f21a97756ef89738221a7f` |
| Experimental CYD firmware, actual ELF, browser, source and rollback references | [Evaluation artifact 16471579701](https://github.com/techrote/CYD-WANDERER/actions/runs/48683779544/artifacts/16471579701) | 17,270,251 | `4e50652bfadf4036eb39e26f153c907a7f440167dfa8c0368e9a3318bc6badd5` |
| Small offline browser evaluator with extracted Firefox evidence | [Linux Firefox artifact 16473127205](https://github.com/techrote/CYD-WANDERER/actions/runs/48683779544/artifacts/16473127205) | Use its `evaluator.zip` | Full owner-package browser hashes below |
| Actual ordinary-input gameplay recordings and screenshots | [Media artifact 16473057325](https://github.com/techrote/CYD-WANDERER/actions/runs/48683779544/artifacts/16473057325) | — | Also included in both owner packages |

The Windows outer archive is 11,140,601 bytes, SHA-256 `6b8aabd325d0f9dd26194f80ad43b2e7b7d13b1ad84e0f4c25a3e6c375e42153`. The evaluation outer archive is 23,620,973 bytes, SHA-256 `1b8204c43a453fb1ec0c0c37e8003d93e0dca53e3985550688dd93f80b67257b`.

Both actual downloaded packages passed complete inventory and checksum inspection: 67 evaluation files and 94 Windows files, with every inventory and checksum entry checked and no omitted payload files. Their compiled browser bundle is identical: JavaScript 349,694 bytes / `eb00fb7f96fb20c664502cc2ec843c70161b706ff72d41723f75a9accf360c93`; embedded WASM 254,436 bytes / `e88285d55f6d5fd41ab30236d578ba8e18612ad32413bc941c53cfedfe6c0df3`. Source inputs were independently recomputed from a fresh donor reconstruction.

The native executable is 1,888,768 bytes, SHA-256 `c601942f6d78043b4a158e20fec1ed43acb3b50ddca0d8cd227e168e2aa314de`. The packaged Win32 proof binds seventeen successful keyboard, pointer, capture, focus, HUD, scene-transition and City stages to that executable. F1 now correctly identifies 012 and all four landscapes.

## What improves

**Fine steering.** In 011, a valid low-rate request can remain outside the deliberate dead zone yet never turn: at turn 49/sensitivity 50%, logical contact (169,120) requests steer 10, and each tick truncates `5 × 49 / 256` to zero. 012 carries a bounded fractional remainder through deterministic simulation ticks. At the same stopped pose, 600 ticks give 574 heading units, about 3.15 degrees; an opposite hold returns exactly. Release, cancellation, STOP, zero steering and reversal clear the appropriate residual intent. Signed cruise, independent VIEW ownership, persistent heading and legacy mode remain. The new independent integral witness covers 180 cases and 2,160,000 ticks. [Control refinement and exact reproduction](https://github.com/techrote/CYD-WANDERER/blob/38d90e7ac1bfb149c77f94e0fc65c147fb64da58/wanderer-012/CONTROL-REFINEMENT.md).

**Forest projection.** A bounded immutable 4,224-byte height table replaces repeated exact projection arithmetic. The final hosted matched run compares 384 genuinely moving poses, both REF/FIX modes, 21 adjacent rotating repeats, 216 extra eye/lens/seed/density cases, 575,360 scalar height checks and 117,964,800 pixels. Pixels and sample work match; the independent sprite-column oracle reports no disagreements. [Raw final comparison artifact 16471519609](https://github.com/techrote/CYD-WANDERER/actions/runs/48683779544/artifacts/16471519609).

| Host projection measurement | 011 arithmetic | Selected table |
|---|---:|---:|
| REF p50 / p95 / p99, µs | 77.6265 / 98.147 / 108.093 | 69.0935 / 89.454 / 96.615 |
| REF maximum, µs | 185.509 | 112.689 |
| FIX p50 / p95 / p99, µs | 81.352 / 111.297 / 122.474 | 73.9355 / 102.674 / 110.325 |
| FIX maximum, µs | 138.407 | **150.466** |

Paired median ratios are 0.892925 REF and 0.912201 FIX: approximately 10.7% and 8.8% lower host projection cost. The adverse FIX maximum is retained. Earlier local experiments suggested larger gains; they remain separate evidence and are not substituted for this run. The optional exact ray recurrence did not improve both paths consistently and remains host-only research. The selected FIX path, including empty-column specialization, has a paired-median projection ratio of 1.0318368998 versus REF (about 3.18% overhead) in the separate 512-pose visibility study. The unoptimized correction's ratio is 1.0504854515; it is not the selected FIX path. **REF remains the default**. These are projection timings without display transfer, not ESP32 FPS or physical responsiveness measurements.

**Lumenopolis.** Key 4 / CITY opens genuine free exploration of the original 128×128 city heightfield. It preserves buildings, the original eye height, protected-lane clearance and axis sliding, starts stationary at a civic junction, and holds a calm default horizon while turning. The ordinary-contact route visits five landmarks and returns through 236 planned cells; the final witness records 19,950 simulation ticks, 15,544 moving ticks, 2,113 blocked ticks, 2,810 slides and 300 visited cells. Every applied displacement is checked against an independent map/material/clearance oracle; the test never writes pose, heading, geometry or course configuration. The heightfield is not represented as a volumetric cave. [City guide](https://github.com/techrote/CYD-WANDERER/blob/38d90e7ac1bfb149c77f94e0fc65c147fb64da58/wanderer-012/LUMENOPOLIS.md).

## Controls and first evaluation

The native Windows launcher starts Forest. The firmware and browser start stationary in Amber Rift. Use keys 1/2/3/4, browser landscape buttons, or MENU RIFT/FOREST/SQUALL/CITY.

| Control | Behaviour |
|---|---|
| Landscape left/right of centre | Proportional steering; deliberate release retains heading |
| Bottom strip | Signed reverse/stop/forward throttle; deliberate release retains selected cruise |
| Right VIEW strip | Forest perspective pitch, 8–15° down; other scenes' horizon framing |
| Top-left STOP | Stop and remain stopped |
| Top-right MENU / H | Stop and enter settings |
| Left/Right arrows | Hold to steer |
| Up / Down / Space | Forward / reverse / STOP |
| F1 / F11, native Windows | Full help / fullscreen |

A contact keeps its original owner while crossing zones. Lift before selecting a different owner. Cancellation, focus/capture loss and menu/scene transitions stop movement. MENU retains speed 25–200%, turn rate about 16–194°/s, sensitivity 50–200%, legacy mode, TREES REF/FIX, forest-view reset and overlay visibility. Settings remain session-local.

Start with stationary Forest viewing, then slow cruise, reverse and STOP; explore CITY at reduced nominal speed. The included `evidence/generated/media/index.html` contains actual renderer footage. The Windows package also includes the complete ordinary-control City gallery and traces. [Full controls](https://github.com/techrote/CYD-WANDERER/blob/38d90e7ac1bfb149c77f94e0fc65c147fb64da58/wanderer-012/README.md).

## Resources, reconstruction and acceptance

The actual hosted application is **727,728 bytes**, SHA-256 `229a1de5a70f83d7b12e0f045c1624d7a4af0ae32fd0983a26216543e0a7bec1`, 6,432 bytes above qualified 011. Its ELF is 17,577,316 bytes, SHA-256 `4117e4ec0cc7e9df8203d369d94331d14ee8dd9d3b71d114ebdcfedb3c938781`; that digest is embedded correctly in the application. The actual image checksum, appended image SHA-256, partition MD5 and outer/inner ELF equality were independently checked.

Static DRAM is 40,836 bytes. The 101,376-byte arena, 76,800-byte indexed image within it, two 10,240-byte display strips and existing 4,096-byte worker stack contract remain. Target objects: App 640, CourseControl 48, CanopyVoxel 6,596, Worlds 116 and StormglassV2b 1,300 bytes. The table is confirmed in `.flash.rodata`; it is not additional runtime image/arena storage. Driver, allocator and framework stacks remain additional; physical heap/stack minima are unmeasured.

| Component | Offset |
|---|---|
| Matching bootloader | `0x1000` |
| Matching partition table | `0x8000` |
| Matching boot-selection seed | `0xe000` |
| Application, 3,145,728-byte slot | `0x10000` |

This is the historical native WANDERER layout. Do not interchange it with CYD-WANDER or the voxel portfolio's components. Classic ESP32, 4 MB flash, no PSRAM, 240 MHz CPU and 40 MHz LCD SPI remain.

Complete patch SHA-256: `932ac94d53aaaf6751560b16578cae469ba3e5e4d02adf9ddf893d8bc8531d1a`. Patched firmware source fingerprint: `3e1b432ebd6ec5496e93921274ad0ddf6a3c0b819183326947ccc06a30a5ed62`. Apply directly to donor `8a5cab55e814993361ba0aa3724746eacaa110a4`, never on top of historical patches. [Build, offsets and rollback](https://github.com/techrote/CYD-WANDERER/blob/38d90e7ac1bfb149c77f94e0fc65c147fb64da58/wanderer-012/BUILD-AND-FLASH.md).

Retained adverse evidence includes the initial Windows LF reconstruction failure and e82 Windows witness include failure. The latter original log is preserved losslessly with hashes. Two fresh donor reconstructions compared 327 source files and confirm only the explicit string include and F1 help changed in the final correction. The executor outage required a new reconstruction from authenticated checkpoint 6745ed9 and recorded edits; lost uncommitted local bytes are not claimed recovered. [Recovery record](https://github.com/techrote/CYD-WANDERER/blob/38d90e7ac1bfb149c77f94e0fc65c147fb64da58/wanderer-012/RECOVERY.md).

Physical touchscreen usability, completed display cadence, free heap, stack high-water and hardware performance remain **NOT RUN**. The short owner check first verifies exact identity, turn, signed speed, reverse, STOP and VIEW; telemetry then separates acquisition/mapping/ownership, requested/applied motion and presentation. [Practical physical check](https://github.com/techrote/CYD-WANDERER/blob/38d90e7ac1bfb149c77f94e0fc65c147fb64da58/wanderer-012/PHYSICAL-EVALUATION.md).

Preserve the known-good 008 reference. Historical COM13/COM14 names do not identify a current device or authorize a write. The owner's 010 physical observation remains unresolved; its historical App counterfactual did not reproduce the reported vertical-camera behaviour. No hardware operation, NVS change, merge, Ready promotion or production release occurred.
