# Voxel Aviator — experimental first-person heightfield flight

Status at this recovery checkpoint: IMPLEMENTED, UNCOMPILED, UNQUALIFIED.
The execution environment disconnected during the first test-file write. No
native result, browser playthrough, FPS, firmware build or hardware acceptance
is asserted by this checkpoint. The retained test must run before promotion.

## What is implemented

Three distinct bounded 128 by 128 heightfield worlds share a free-flight model:
Amber Rift Airways, Crystal Tidelands and Foundry Skyline. Each contains five
geometric aerial survey volumes. Flight position, course, altitude, forward and
vertical velocity drive both terrain-relative collision and the camera.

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
owns pause, scene changes, release fences and focus cancellation.

The mode implements tangents::aviator::Aviator against common/contracts.hpp.
Prepare performs projection only; renderRow writes exactly its valid span and
never advances simulation. Invalid spans return without writing. It owns no
threads and borrows no DMA storage. Object members own all world/render storage.

## Rendering alternatives

Reference and Balanced use the same geometry, 320 by 240 indexed source raster,
96-cell far distance and explicit depth schedule: half-cell near samples to
8 cells, one-cell samples to 48, then two-cell samples to 96. Reference uses
signed division; Balanced uses a corrected reciprocal intended to be exactly
pixel-identical. The test checks that claim before it can be reported as passed.

Fast retains the same raster and far distance, but doubles depth steps. That is
an explicit quality tradeoff, never evidence of a like-for-like speed increase.

Pitch is a real bounded perspective rotation, following the inspected 010
principle. An intentionally wider source lens supplies overscan for a per-row
inverse mapping with a displayed 176-pixel focal length and +/-14 degree pitch.
Terrain and survey rings pass through the same transform. Default horizon is
level, with no roll or bob. Nearest-neighbour source sampling is documented.

Terrain ceilings captured at each ring's depth clip its pixels behind foreground
terrain. Rings are survey volumes, not solid structures. Clouds, sun and compass
are explicitly noninteractive scenery/HUD. Heightfields cannot represent caves,
overhangs or bridge undersides. Industrial towers are solid terrain columns.

## Resource contract

World heights occupy 16,384 bytes and packed materials 8,192 bytes. The indexed
source raster occupies 76,800 bytes; no 153,600-byte RGB565 device framebuffer is
allocated. Additional bounded members include palette, pitch row map, projected
rings, ring occlusion ceilings, current/previous/frozen render poses and counters.
A static assertion caps the complete mode object at 110 KiB. Actual sizeof,
ELF/map data, task stacks, two DMA strips and framework headroom require measured
parent build receipts. No steady-state new/malloc call exists in the mode.

## Reproduce the native witness

After parent common/contracts.hpp has been restored:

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
