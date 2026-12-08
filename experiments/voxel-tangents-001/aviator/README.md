# Voxel Aviator — experimental first-person heightfield flight

Experimental / Draft / HOLD. Three playable courses and the C++17 flight/render
core passed the native witnesses below. Browser, firmware and physical
qualification remain separate parent receipts. No physical FPS or touchscreen
acceptance claim is made by this module.

## What is implemented

Three distinct bounded 128 by 128 heightfield worlds share a free-flight model:
Amber Rift Airways, Crystal Tidelands and Foundry Skyline. Each contains five
geometric aerial survey volumes. Flight position, course, altitude, forward and
vertical velocity drive both terrain-relative collision and the camera. Surveyed
light volumes dissolve; the mint ring indicates the next suggested destination
and amber rings indicate other unfinished destinations. All five may be visited
in any order.

| District | Geometry | Traversal character |
| --- | --- | --- |
| Amber Rift Airways | Winding terraces, an actual side ravine and mineral spires | Low canyon flight and a rise toward the final relays |
| Crystal Tidelands | Separate islands, low sea and crystalline summits | Broad turns, island clearance and larger altitude changes |
| Foundry Skyline | Solid industrial terraces, sheds and chimneys | Passage between columns and height changes above the industrial floor |

The flight model is an arcade survey craft with independent vertical thrust,
not an aerodynamic aircraft simulation. Horizontal motion uses Q16 fixed point,
60 Hz ticks, bounded acceleration and eased yaw. Releasing yaw retains course.
A contact stops cruise and holds before a cliff; the pilot can climb, turn and
resume. No route following, automatic objective teleport or precomputed camera
track participates in gameplay. Completed courses remain available for free
flight and reset.

## Controls and integration

The parent input adapter maps A/D to yaw, W/S to climb/descent, +/- to throttle,
Space to cruise/hover, Shift to held brake, and C to recenter. A single resistive
touch drag provides yaw/climb, with bottom slower/cruise/faster controls. Parent
owns pause, scene changes, release fences and focus cancellation. The mode's
cancelInput() revokes auto-cruise and clears speed/yaw/climb/pitch momentum while
preserving position, heading and tick count. Neutral ticks then remain stationary.

The mode implements tangents::aviator::Aviator against common/contracts.hpp.
Prepare performs projection only; renderRow writes exactly its valid span and
never advances simulation. Invalid spans return without writing. It owns no
threads and borrows no DMA storage. Object members own all world/render storage.

## Rendering alternatives

Reference and Balanced use the same geometry, 320 by 240 indexed source raster,
96-cell far distance and explicit depth schedule: half-cell near samples to
8 cells, one-cell samples to 48, then two-cell samples to 96. Reference uses
signed division; Balanced uses a corrected reciprocal. Native witnesses pass
exact full-frame pixel parity across course and hostile traversal poses.

Fast retains the same raster and far distance, but doubles depth steps. That is
an explicit quality tradeoff, never evidence of a like-for-like speed increase.

Pitch is a real bounded perspective rotation, following the inspected 010
principle. At level, a 176-pixel source focal length preserves native 320-column
sampling. At +/-14 degree pitch, a roughly 140–143-pixel source focal length and
shifted source horizon supply only the necessary overscan. Terrain and rings
share the same inverse mapping. Every row and horizontal endpoint is checked by
a bounds witness. Nearest-source sampling has a small, explicit detail cost at
nonzero pitch; it is not called lossless. The default view has no roll or bob.

Terrain ceilings captured at each ring's depth clip its pixels behind foreground
terrain. Rings are survey volumes, not solid structures. Clouds, sun and compass
are explicitly noninteractive scenery/HUD. Heightfields cannot represent caves,
overhangs or bridge undersides. Industrial towers are solid terrain columns.

## Resource contract

World heights occupy 16,384 bytes and packed materials 8,192 bytes. The indexed
source raster occupies 76,800 bytes; no 153,600-byte RGB565 device framebuffer is
allocated. Additional bounded members include palette, pitch row map, projected
rings, ring occlusion ceilings, column-local work records and poses. Complete
native sizeof(Aviator) is 108,564 bytes, below the 110 KiB static assertion.
This is not total firmware RAM: target ELF/map data, task/worker stacks, two DMA
strips, heap reserves and framework overhead require parent build receipts.
No allocation occurs in reset, tick, prepare or row delivery. A host-only
independent geometry witness uses a full RGB565 capture array; that executable
is excluded from firmware.

## Reproduce the native witness

After parent common/contracts.hpp and the pinned vendor tree are present:

    g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic aviator.cpp test_aviator.cpp -o aviator-test
    mkdir -p captures
    ./aviator-test captures > aviator-results.json

Run from this directory. Add -fsanitize=address,undefined -fno-omit-frame-pointer
for the sanitizer lane. The witness uses only ordinary tick inputs for all five
gates in every course, checks deterministic replay and collision invariants,
partial-span/guard behavior, reference/Balanced pixels, malformed controls,
60,000 traversal ticks, repeated resets and allocation counters. Its generated
PPM frames are actual renderRow output. Timings cover host prepare plus rows,
excluding LCD transfer and physical input. The source contains assertions rather
than a prewritten PASS receipt; retained results must come from actual execution.


## Optional joined projection

prepare() stays sequential. prepareParallel(alpha, settings, ComputeExecutor*)
optionally shares columns through the existing synchronous joined-work contract.
Workers write disjoint image columns, gate ceilings and column-local counters.
The caller aggregates counters only after the executor returns, then draws
markers and presents rows. No job pointer survives the call. The caller owns
worker lifetime and must not replace scene storage until preparation returns.

A persistent second native thread produced exact pixel/counter/state parity,
including repeated scene resets. ThreadSanitizer passed. Hosted timing varies
with scene and scheduler contention; it does not establish a universal speedup.
Sequential preparation remains the default.

Active gate depths are sorted once per frame, replacing five gate comparisons
per terrain sample with one ordered walk. A stripe shade is cached per span.
These changes preserve the exact 120-frame inspection sequence hash and do not
change sampling density, visibility or gameplay.

## Native evidence

All complete-course witnesses use ordinary inputs and seed 0x12345678. No test
teleports the craft, changes a completion flag or substitutes a renderer.

| Witness | Current result |
| --- | --- |
| Amber / Crystal / Foundry completion | 1,102 / 1,330 / 1,135 ticks; five relays and zero contacts each |
| Native assertions | 259,065 passed, including 60,000 hostile traversal ticks |
| Independent footprint checks | 3,567 clearance/bounds assertions passed |
| Independent pinhole projection | 1,237 visible ring points found within four output pixels |
| Independent terrain line of sight | 38,526 sampled marker pixels; zero leaks with a conservative 1.5-world-unit margin |
| Row/span and guard checks | Exact parity; invalid spans do not write |
| Steady core allocations | Zero observed across tick, prepare and rows |
| ASan + UBSan | Passed, empty stderr; leak discovery disabled under ptrace |
| Joined worker | 1,788 assertions, 1,728 joined jobs, exact parity |
| ThreadSanitizer | Passed with empty stderr |
| Focus cancellation | Stable hover and stationary pixel equality |
| Cliff recovery | Real wall contact, ordinary climb, resume and traversal passed |

The marker tests are bounded witnesses at recorded course poses, not exhaustive
visibility proof over every possible camera. The four-pixel projection tolerance
covers integer source projection and nearest-source sampling. The line-of-sight
margin excludes ambiguous raster silhouettes. Timings in the JSON receipts
measure hosted CPU work, separately from LCD transfer and physical input.

## Retained negative findings

The first rendering continued drawing collected rings as thick gray billboards.
A nearby ring could span the screen and obscure the next objective. An independent
projection witness found 16 misses; actual captures identified the gray band.
Surveyed volumes now dissolve, and the same witness reports zero misses. Before
images and the original report remain in evidence/.

The initial fixed wide source lens sampled only about 175 source columns at a
level 320-pixel output. The adaptive lens now preserves full level detail without
enlarging the arena. Its earlier atlas is retained for inspection.

LeakSanitizer first aborted because it does not work under this host's ptrace
environment. ASan/UBSan were rerun with leak discovery disabled and explicit
allocation counting retained. Two ThreadSanitizer links and a video encode hit
transient shared-disk exhaustion. Only reproducible Aviator PPM intermediates
were removed. Subsequent ThreadSanitizer execution and direct renderer-to-ffmpeg
recording succeeded. These early failures are not represented as passes.

## Comparative and visual replay tools

From this directory:

    g++ -std=c++17 -O2 -pthread aviator.cpp test_parallel.cpp -o aviator-parallel
    ./aviator-parallel > parallel-results.json
    g++ -std=c++17 -O2 aviator.cpp inspect_aviator.cpp -o inspect-aviator
    mkdir -p captures
    ./inspect-aviator captures > inspection.json

The inspection writes Q256 input CSVs and actual rendered PPMs. fixture.hpp
exposes the same ordinary-input pilot for parent native/browser fixtures; the
game never calls it. Firmware filters compile only aviator.cpp, excluding all
test, inspection and recording executables.

For a video without large disk intermediates:

    g++ -std=c++17 -O2 aviator.cpp record_aviator.cpp -o record-aviator
    ./record-aviator - 0 2>video-receipt.json | ffmpeg -f image2pipe -framerate 10 -vcodec ppm -i pipe:0 -vf scale=640:480:flags=neighbor -c:v libx264 -crf 19 -pix_fmt yuv420p amber-rift.mp4

Recorded cadence is ten frames per simulated second from 60 Hz ordinary-input
replay; it is not hardware display timing. Scene arguments 0, 1 and 2 produce
the three courses. Parent packaging includes videos, atlas, exact source
identities and separately qualified browser/firmware artifacts.
