# CYD Expedition Lab — Voxel Game Tangents 001

**Three playable C++17 experiments. Experimental / Draft / HOLD.**

This isolated family explores first-person flight, side-on occupancy traversal
and isometric terrain surveying on the classic ESP32-2432S028R CYD. Every game
has ordinary controls, terrain-dependent movement, objectives, completion and
restart. The offline browser runs the actual C++ cores as embedded WebAssembly.
Three separate firmware candidates keep only the selected architecture resident.

[Draft PR #2](https://github.com/techrote/CYD-WANDERER/pull/2) ·
[Start here / controls](web/START-HERE.md) ·
[Exact delivered artifacts](DELIVERY.md) ·
[Research and qualification report](RESEARCH-REPORT.md) ·
[Physical evaluation matrix](distribution/PHYSICAL-EVALUATION.md)

![Actual shared-core output in Firefox](evidence/browser-firefox/comparative-atlas.png)

## Choose an expedition

| Game | Playable content | Actual spatial model | Core mode storage |
| --- | --- | --- | ---: |
| **Voxel Aviator** | Amber Rift Airways, Crystal Tidelands and Foundry Skyline; five aerial survey volumes per course; continued free flight after completion | 128×128 height/material field; real world altitude, heading, cruise, vertical thrust, pitch and conservative terrain clearance | 108,564 bytes |
| **Voxel Sideworld** | Prism Cut, Mycelial Vault and Relay Foundry, including a playable lower service tunnel; restore three relays and reach the opened exit | 192×64 four-bit solid/empty occupancy; shared render/collision caves, ceilings, platforms and gate cells | 9,120 bytes |
| **Relay Mesa** | One terraced survey expedition; restore four relays and return to launch | 32×32 solid terrain columns; ramps, cliffs, causeways, depth sorting and visible-top picking | 10,392 bytes |

Mode storage is a compiler `sizeof` value, **not total device RAM**. The report
accounts separately for Engine, two 5,120-byte DMA strips, stacks, static linker
sections and unmeasured framework/runtime overhead. No device build allocates
a 153,600-byte RGB565 framebuffer. Aviator uses a 76,800-byte indexed image.

## Play the offline package

Extract `CYD-VOXEL-TANGENTS-001-BROWSER.zip`. On Windows double-click
`000PLAY.bat`; elsewhere open `index.html`. There is no runtime server, CDN or
network dependency. The same folder includes a readable guide, native recordings,
lossless atlases, ordinary-input traces, source identities and hashes.

Use the tabs to select a game, then a scene and seed. The evaluator offers pause,
reset, Reference/Balanced/Fast render choices, calm presentation, guidance, image
capture and scoped timing counters. Keyboard and single-contact pointer paths
are both implemented. Focus loss cancels controls and pauses; reacquisition is
deliberate. Flight resumes in hover after pause.

| Game | Essential keyboard controls | Single-contact path |
| --- | --- | --- |
| Aviator | A/D yaw, W/S climb/descend, +/− throttle, Space cruise, Shift hover | Relative drag for yaw/climb; footer cruise, hover and throttle |
| Sideworld | A/D walk, Space jump, E checkpoint recovery | Hold a direction and swipe up 18 game pixels to jump; return near the initial contact height to rearm |
| Relay Mesa | WASD screen-relative drive, Space survey, Shift stop, E camp | Tap a visible terrain top, then SURVEY near a relay; STOP cancels the target |

Escape opens the menu, R restarts and H shows controls. The complete guide
explains route objectives, genuine geometry, decorative layers and recovery.

## Software qualification

The retained native and sanitizer lanes cover collision, geometry, row guards,
partial-span parity, exact reference/cached images, deterministic input replay,
long traversal, repeated reset, allocation interception and worker/DMA ownership.
The common Engine witness passes 25,003 checks; the actual ESP32 adapter is also
compiled against peripheral doubles for 73 native and 73 sanitizer checks.

Firefox and Chromium passed 28 offline-browser checks and eight complete routes:
three flight courses, three Sideworld stages, the alternate Foundry tunnel and
Relay Mesa. Genuine DOM keyboard/pointer listeners, scaled/letterboxed hit tests,
focus-event cancellation and transactional scene/mode changes are exercised.
Full routes feed ordinary inputs through the actual WASM core; no progress flag,
position teleport or prerecorded animation substitutes for gameplay.

The first complete CI qualification is
[run 48139159741](https://github.com/techrote/CYD-WANDERER/actions/runs/48139159741),
at the frozen core checkpoint `ba9fcb8f2466be1a0a30761788c8f627c84e3ec5`.
Later delivery receipts identify their own exact source tree and package bytes.
The preferred delivery comes from clean commit
`f6bffcf0a5f635e6dd6e3819a9bf587491f6a629` and successful
[run48146207444](https://github.com/techrote/CYD-WANDERER/actions/runs/48146207444).
Its exact browser ZIP passed all 28 checks and 8 routes on Windows Chromium 151
and, after independent download/extraction, Firefox 153. The Windows batch
launcher smoke step also passed. Both selected downloads were retrieved again
and passed the complete independent extraction/source/image audit.
See [the report](RESEARCH-REPORT.md) and [browser evidence](evidence/browser-firefox/README.md)
for test scope, limitations and retained failed attempts.

**Physical board acceptance is pending.** No board or serial port was opened,
reset or flashed. Firmware compilation, hosted CPU time, browser cadence and
peripheral doubles do not establish LCD output, touch calibration, runtime free
heap, DMA/input gaps or displayed FPS on the owner's CYD.

## Rebuild and reproduce

Run from this directory with Python 3.10+ and a C++17 compiler:

```sh
python tools/build.py host
python tools/build.py host --sanitize
python tools/run_benchmarks.py
```

The sanitizer default includes leak detection. Only if LeakSanitizer itself
fails under a ptrace environment, use the documented `--no-leak-sanitizer` flag
and retain that failure separately. CI runs the default sanitizer lane.

With the pinned Emscripten 3.1.74 compiler and Playwright 1.62.0:

```sh
python tools/build.py web --emxx /path/to/emsdk/upstream/emscripten/em++
python tools/test_browser.py --browser chromium
python tools/test_browser.py --browser firefox
```

Install the desired Playwright browser beforehand. `--executable` can name an
existing browser runtime. The suite runs `file://` and rejects runtime HTTP(S)
requests. The interactive evaluator is the browser UI; the native laboratory
is a deterministic witness/capture/benchmark executable rather than a desktop
window implementation.

For firmware, install PlatformIO 6.1.18 and compile only:

```sh
pio run
```

`platformio.ini` pins the classic ESP32 platform, compiler, Arduino framework,
libraries and build tools. CPU is 240 MHz, LCD SPI is 40 MHz, flash is 4 MB and
PSRAM is not used. The post-build hook records ELF/map, exact source/output
hashes and target-compiler resource sizes. It performs no device operation.

With committed source and successful source-matching builds:

```sh
python tools/package.py all
python tools/verify_packages.py build/distributions/CYD-VOXEL-TANGENTS-001-BROWSER.zip build/distributions/CYD-VOXEL-TANGENTS-001-FIRMWARE.zip --report build/distributions/independent-verification.json
```

The packager rejects uncommitted changes in both compiled and auxiliary inputs.
The independent verifier checks fresh extraction, complete inventories, exact
Git source binding, embedded WASM, ESP32 image checksums/digests, ELF identity,
partition fit and offsets. The firmware ZIP contains all three separate mode
directories, matching bootloader/partition/application/ELF/map files and an
explicit verified-port helper. Its default invocation validates files locally
and makes no serial call. Read [FLASH-GUIDE.md](distribution/FLASH-GUIDE.md).

## Protected lineage and evidence map

The archived root walker and `direct-visions` remain archived. Original 004,
005/006 and later PR #1 work are preserved. Intake inspected live 007/008/010
work and the Amber Rift branch before implementation. The exact donor is
VISI0NS `8a5cab55e814993361ba0aa3724746eacaa110a4`; the reusable display files
come verbatim from read-only CYD-WANDER
`e376edd06ef5416a61dbdeb195a496d0c8812784`. Attribution and original licensing
status are retained in [NOTICE](aviator/NOTICE.md) and [SOURCES.json](vendor/SOURCES.json).

All 19 original tracked files remain byte-identical. A fresh disposable copy of
the exact VISI0NS donor plus the original complete 004 patch passes its original
host witness, including both stock entrance pixel comparisons. Reproduce with
`tools/qualify_baseline.py --donor /path/to/read-only/CYD-VISI 0NS`; the donor is
never modified. See [baseline evidence](evidence/baseline/README.md).

| Evidence | Location |
| --- | --- |
| Exact intake, protected-file hashes | `evidence/intake/` |
| Per-game geometry, tests, route CSV/JSONL, captures and negative findings | `aviator/evidence/`, `sideworld/evidence/`, `isometric/evidence/` |
| Common/native/sanitizer and actual-adapter-with-doubles results | `evidence/native/`, `tests/esp 32_review_evidence/` |
| Matched interleaved samples and preserved misleading first benchmark | `evidence/benchmarks/` |
| Genuine browser execution and actual frame atlas | `evidence/browser-firefox/`, `evidence/browser-chromium/` |
| Target ELF-derived resources and image identities | `evidence/firmware/` |
| Native gameplay/slow/idle recordings and trace provenance | `media/` |
| Package, flash-guard and source-drift regressions | `evidence/package-audit/`, `evidence/browser-finalization.json` |

The recommendation is to develop Sideworld first for content and memory headroom,
keep Aviator as the strongest visual flight direction subject to physical timing
and RAM acceptance, and retain Relay Mesa as a compact calm exploration option.
No finding authorizes merging, baseline promotion or transfer into the completed
CYD-WANDER game or original CYD-VISI 0NS.
