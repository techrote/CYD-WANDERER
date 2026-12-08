# Voxel Expeditions 002 — CYD Expedition Lab

**Experimental / Draft / HOLD.** A cumulative successor to Voxel Tangents 001.
The principal work is playable terrain-relative flight and a long side-scrolling
exploration adventure, with a smaller terraced-rover expedition. All three use
the actual C++17 cores in the offline browser and in separate classic-ESP32
firmware images.

The experiment is isolated here. The original walker, Wanderer 004, predecessor 001,
PR #1's 005–010 lineage and read-only donor repositories remain protected.
The root repository README intentionally remains the old baseline document.

## Play the expeditions

Use the browser ZIP identified in [DELIVERY.md](DELIVERY.md). Extract it completely;
on Windows run **000PLAY.bat**, otherwise open **index.html**. No server or runtime
network is needed. Choose a game and **Begin/Continue expedition**. The journal
tracks new chapters; all original scenes remain available through stage selection.

| Game | New completed content | Principal interactions |
| --- | --- | --- |
| Voxel Aviator | Basalt Crown, Lantern Archipelago, Aurora Escarpment, Cinder Transit Works, Summit of Quiet | Two real low-clearance contour legs, a high survey, a sustained inspection viewpoint and a settled landing in each course; two optional spires per course |
| Voxel Sideworld | Glass Strata, Fungal Aqueduct, Counterweight Works, Aurora Causeway, Lantern Engine Vault | Long 448–512-cell stages, ladders and vertical decks, passable water, actual gates/levers, 11 relays, five circuits and 16 optional archives; main and exploration routes plus the upper Aurora route |
| Relay Mesa | Copper Delta, Crown Observatory, Signal Foundry | Four relays and return per area, ramps/causeways, gated route choices and two optional archive sites per new area |

The original three Aviator courses, three Sideworld stages and Foundry lower
service route, and original Mesa area are retained. New campaign progression
uses deliberate scene transfers and entrance recovery. It does not claim seamless
streamed terrain.

[Operator guide](OPERATOR-GUIDE.md) gives controls and recovery.
[Authoring guide](AUTHORING.md) describes geometry, objective, input and packaging
contracts. Mode-specific material is in [Aviator](aviator/README.md),
[Sideworld](sideworld/README.md) and [Mesa](isometric/README.md).

## What the evaluator contains

The browser runs the shared compiled cores; JavaScript presents pixels and routes
inputs. It offers mode/stage/seed selection, Reference/Balanced/Fast quality,
calm motion, chapter journal, bounded progress export/import, real keyboard and
one-contact controls, PNG capture, input recording/replay and a matched renderer
laboratory. The packaged gallery contains actual native films, lossless atlases,
slow-motion/stationary probes and 40 loadable route files. The films are renderer
output, not concept art. The accepted package contains 17 movie files, including full
Glass Strata and final-vault journeys; short motion excerpts stay labelled. Sideworld's
11 qualified new route labels represent ten distinct control sequences because Aurora's
exploration label reuses its archive-complete lower route.

A separate [roofed voxel prototype](research/volumetric/README.md) demonstrates
a small true 3D occupancy cave with a turn, occluding surfaces, two beacons and
return. Its scope is native research. It is not a fourth production firmware game.

## Architecture and resource decisions

| Mode | Resident world | Mode storage |
| --- | --- | ---: |
| Aviator | One 128×128 height/material field: 24,576 bytes | 108,624 bytes, including 76,800-byte indexed projection |
| Sideworld | One 512×96 packed four-bit arena: 24,576 bytes; old stages retain 192×64 active bounds | 27,604 bytes |
| Mesa | One 32×32 terraced column world | 10,512 bytes, including 120-byte row cache |
| Cave research | 20×20×8 packed four-bit occupancy: 1,600 bytes; 160×120 indexed image | 21,368 bytes |

Exact target Engine, DMA, stack and linked section values belong to each image's
resources.json and the delivery report. Mode storage alone is not runtime heap
margin. The stock target remains 4 MB flash, no PSRAM, 240 MHz CPU and 40 MHz LCD SPI.
Two 5,120-byte DMA strips are retained; no on-device RGB565 framebuffer is added.

The common Engine has one simulation owner at 60 Hz, interpolated presentation,
release-fenced input and joined projection/row ownership. Saved progress is a
versioned 64-byte payload; persistent resume starts at a chapter entrance.
Firmware uses two verified bounded records per mode.

The retained optimizations have independent exact-pixel comparisons. Sideworld
reuses neighboring bilinear coverage samples without an extra image cache.
Mesa caches bounded row face ranges. Aviator retains the indexed projection
after its smaller compressed-column experiment failed capacity on adverse views.
The direct-ray camera experiment is retained as research rather than substituted
without a cost or quality contract. See [research report](RESEARCH-REPORT.md).

## Build and verify

From this directory, using the pinned tools:

```sh
python tools/build.py host
python tools/build.py host --sanitize
python tests/run_thread_review.py
python tools/run_benchmarks.py --output build/benchmarks
python sideworld/compare_coverage.py --output build/benchmarks/sideworld-coverage
python isometric/run_cache_benchmark.py
python tools/build.py web --emxx /path/to/emscripten-3.1.74/em++
python tools/test_browser_expeditions.py --browser chromium
python tools/test_browser_expeditions.py --browser firefox
pio run
```

PlatformIO 6.1.18, the pinned ESP32 platform/framework/libraries, C++17,
Emscripten 3.1.74 and Playwright 1.62.0 remain the qualification lanes. Media also
uses Pillow 11.3.0 and ffmpeg on the host. See
[the exact-source workflow](../../.github/workflows/voxel-expeditions.yml)
for complete build order, generated-media receipts, package verification,
independent Linux/Windows extraction and browser comparison.

No hardware is needed for these software lanes. The flash helper defaults to
local-file validation and is tested with inert subprocess doubles.
[Physical evaluation](distribution/PHYSICAL-EVALUATION.md) remains **NOT RUN**
for LCD/touch, displayed cadence, runtime heap/stack, DMA/input timing and
owner feel. 60 Hz simulation is not a claim of 60 physical full-screen FPS.

## Source and evidence custody

The predecessor's qualified evidence is
`bbc8293f35d3035cc28ba1631884af53911c07aa`,
tree `68c6e747cd3d9a570f9655adc0526e970a73049c`.
Its actual delivered source remains
`f6bffcf0a5f635e6dd6e3819a9bf587491f6a629`,
tree `eda7ee378e5e1bebbce38fc41a8dac0df15f140d`.
Those existing ZIPs are never relabeled as new builds.

The fresh lineage audit checks all 19 protected files, all 299 predecessor files,
the original 004 witness, exact donor pins, PR #1 custody and independently
downloaded predecessor ZIP bytes. Source notices and donor file identities remain
in vendor/SOURCES.json and vendor/notices; no blanket original-source license
is invented.

[Delivery identity](DELIVERY.md), [research decisions](RESEARCH-REPORT.md),
[adverse findings](evidence/FAILURES.md) and [workspace recovery](RECOVERY.md)
separate what was built, what was executed and what remains unqualified.
