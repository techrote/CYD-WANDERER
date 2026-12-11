# Voxel Frontiers 004 — Frontier Lab

**Experimental / Draft / HOLD pending applicable physical owner acceptance.**

This 004 successor builds on the preserved final 003 source e4c1ebc0. Crown Return
adds a connected high western gallery, a genuine two-level rainwell and a physical
pump-controlled shutter to The Roofed Atlas. The camera DDA advances packed voxel
addresses incrementally, and the optional research adapter compares elapsed-budget
cooperative sleeping with the retained every-callback yield policy. Tideworks
Return, Aviator, Mesa and every Voxel Tangents 001 / Voxel Expeditions 002 campaign
remain available in the same offline C++/WebAssembly evaluator. Three default stock-clock ESP32 game images remain
separate. The Roofed Atlas also has an optional, separately linked research image
with its own resource receipt and physical acceptance boundary. It does not carry
a production performance or physical touchscreen acceptance claim.

## Start here

Extract the complete browser package. Windows users can double-click
**000PLAY.bat**; Linux users can open **index.html** directly in Firefox or Chromium.
The core modules contain embedded WASM and require no server or network.

The front page links directly to **Tideworks Return** and **The Roofed Atlas**.
All original campaigns remain under the game and stage selectors, with their
original completion semantics. The field-recordings page includes actual
renderer films, lossless native images, ordinary-input traces and measurement
receipts.

- [Crown Return, compatibility and the 004 continuation](docs/continuation-004/CROWN-RETURN.md)
- [Warmer lower-floor candidate, comparison and qualified fallback](docs/continuation-004/WARM-LOWER-FLOOR.md)
- [Cooperative service policy and physical comparison](docs/continuation-004/SERVICE-POLICY.md)
- [Complete controls and ordinary routes](OPERATOR-GUIDE.md)
- [Authoring and save contracts](AUTHORING.md)
- [Source and qualification boundaries](docs/FRONTIERS-QUALIFICATION.md)
- [Aviator same-image stripe experiment](docs/AVIATOR-STRIPE-EXPERIMENT.md)
- [Rejected experiments and corrected defects](docs/REJECTED-EXPERIMENTS.md)
- [Physical evaluation matrix](distribution/PHYSICAL-EVALUATION.md)

## Tideworks Return

One 512×96 occupied Sideworld landscape connects a cistern, sluice tower,
counterweight shaft, wheelhouse, lower service route and high return aqueduct.
The west valve reverses two linked sluices, opens the high hydraulic shutter and
redirects shallow water. The east
mechanism restores actual bridge occupancy. The player must inspect three
instruments, restore the original water direction and return to the entrance;
four contextual archives remain optional. Both a high bridge return and a lower
service return are ordinary-control complete routes. The aqueduct bypasses a
real four-cell cistern depression and a raised broken apron below.

The mechanisms are reversible, and closing geometry is rejected if it would
trap the player's body. A version-2 extension inside the same 64-byte journal
retains the mechanism state, instruments, archives and a safe authored checkpoint.
Old version-1 saves are accepted. Earlier 003 recipe checkpoints that would be
stranded behind the added shutter migrate to the reachable west valve without
losing restoration or archive flags. Explicit **002 compatibility** exports preserve
old campaign progress while omitting unsupported 003 in-stage data.

## The Roofed Atlas

A 32×32×12 volume stores real solid/air/solid layers in 6,144 bytes. A roofed high
bridge crosses a vaulted mineral nave; tunnels continue beneath it. Three swept
ladders connect the bridge and a separate loft above the pump chamber. Restoring
the high regulator opens a physical western return shutter. Three instruments,
two optional archives and the camp return support upper-first and lower-first
journeys. Camp, nave and pump chamber have distinct physical and material cues. The lower
floor now uses a warmer earth tone, making it easier to distinguish from the blue
grey walls and from the upper level when looking through the open rainwell edge.
The exact candidate qualification and retained f64 fallback are documented below.

The real C++ game, collision, DDA visibility and controls run in a separate WASM
module. The same production InputRouter is used for native witnesses and browser
keyboard/pointer input. Yaw, forward/reverse travel and view pitch are independent;
release retains heading, Shift/STOP gives stationary observation, and cruise speed
is configurable. It does not claim gravity-driven jumping, arbitrary vertical
flight, streaming or production target performance.

The optional CYD adapter uses the same Session, a separate CAV3 NVS namespace,
two DMA strips and the existing joined row worker. Projection services touch
acquisition after every four internal rows while mutation remains fenced. Its
acquisition callbacks remain fixed at 30 per frame. The default 8 ms elapsed-work
policy sleeps only when its budget is due; serial `s` selects the every-callback
yield policy. Both use current acquisition checks. Actual yield duration, queue
gaps, heap margin and displayed cadence must be measured on the board.

## Flight and Mesa refinements

Aviator retains its full 76,800-byte indexed image and exact campaign semantics.
The industrial stripe loop replaces repeated division/remainder with a bounded
recurrence only where an exhaustive oracle and exact same-scene pixels permit it.
Reference retains the old path; raw matched ABBA/BAAB timing preserves adverse tails.

Relay Mesa now picks the visible relay/archive glyph that the player actually
taps, mapping it to its support tile while respecting nearer terrain occlusion.
The original terrain-polygon picker remains available for its independent oracle.
There is no persistent-memory increase. All original campaigns retain their
physical waypoints and completion semantics; the pointer witness selects visible
marker pixels instead of clicking through a drawn tower to ground behind it.
See [the marker-picking review](docs/MESA-MARKER-PICKING.md).

## Resource contract

| Architecture | Principal resident representation | Hosted mode bytes |
| --- | --- | ---: |
| Aviator | 128×128 height/material terrain and 320×240 indexed production image | 108,624 |
| Sideworld | Existing 24,576-byte packed occupancy arena | 27,608 |
| Relay Mesa | Existing compact terraced world | 10,512 |
| Roofed Atlas research | 6,144-byte volume + 19,200-byte indexed image | 25,932 |

The three default builds and the optional cave research image retain 240 MHz CPU,
40 MHz LCD SPI, 4 MB flash, no PSRAM
and two 5,120-byte DMA strips. Actual linker/ELF resource descriptors accompany
each firmware image. Hosted sizes and timings do not establish physical free heap,
stack margin, input latency or display FPS. Application partition space is not RAM.

## Reproduce and qualify

```sh
python tools/build.py host
python tools/build.py host --sanitize
python tools/build.py web --emxx /path/to/emsdk/upstream/emscripten/em++
python tools/test_browser_expeditions.py --browser firefox
python tools/test_browser_frontiers.py --browser firefox
python aviator/run_stripe_comparison.py
pio run
pio run -e cyd-cavern-research   # optional separately packaged research image
python tests/inspect_target_arithmetic.py
```

Pinned tools are PlatformIO 6.1.18, Espressif32 7.1.3, the framework/toolchain in
platformio.ini, and Emscripten 3.1.74. The [004 workflow](../../.github/workflows/voxel-frontiers.yml)
performs source-bound native, sanitizer, browser, firmware, lineage, threaded,
media, package and fresh-extraction qualification. Windows Firefox is an explicit
matrix entry. A workflow's presence is not evidence of an executed pass; inspect
the exact candidate run and its receipts.

The package producer rejects changed inputs, stale commit/tree identities and
altered generated evidence. The independent verifier checks archive paths,
inventories, source blobs, both embedded WASM cores, target ELF/application binding,
flash layout, full-route media and SHA-256 manifests. Each archive contains a
complete binary-safe source reconstruction patch against the exact 002 head.

## Preserved source

The parent is `af09c3a8910d68a6d1b41f305efc4a26929e0617`; preferred delivered 002
source is `3a8515308dca8377aa9d3e894c9e65fe1e55ff52`. The original 001 and 002 trees,
VISI0NS-derived native steering lineage, releases 008/010 and their artifacts are
untouched. No device is flashed, reset, erased or otherwise accessed by this work.
