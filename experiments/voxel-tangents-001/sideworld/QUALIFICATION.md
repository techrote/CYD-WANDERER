# Sideworld qualification — 2026-12-08

**Experimental / Draft / HOLD. Native qualification passes. Physical acceptance
is not performed.** Browser, firmware and package qualification belong to the
parent evaluator and its source-bound integration receipts.

## Exact-source result

The current core passes **83,293 executed assertions**, including repeated checks
over 36,000 long-run ticks. This is not a claim of 83,293 distinct test cases.
The same harness passes AddressSanitizer and UndefinedBehaviorSanitizer.
LeakSanitizer is disabled because its initial attempt failed under the host's
ptrace environment. An independent C++ allocation counter remains active and
records no allocations across reset, tick, prepare and row work.

The tested core SHA-256 values are:

| File | SHA-256 |
| --- | --- |
| sideworld.hpp | 8638e8d75e6902e54d3454395a2c1b840707101e9e4f3e9fb877cb3968152899 |
| sideworld.cpp | a718e3224a70b4406651ba13f570acac5410cca529bbdb28219ea37c73d24eb0 |

[receipt.json](evidence/receipt.json) binds the harness, fixture, script and common
contract hashes, compiler version and compile flags. Its git-head field identifies
the integration repository at execution time; the explicit file hashes identify
the tested working tree even if it was not committed yet.

An additional **16,220-assertion** end-to-end single-contact suite passes natively
and with address, undefined-behavior and float-cast-overflow sanitizers. Its
[separate receipt](evidence/touch-receipt.json) binds the actual parent Engine,
InputRouter, mode and fixture sources used in that test.

## Independent witnesses

- Packed-nibble independence, bounds, negative indexes, overflow-scale coordinates
  and deterministic world regeneration across four seeds.
- Real roof/void/floor topology. A one-height-per-column conversion incorrectly
  fills **530**, **3,921** and **3,520** empty cells in Prism, Vault and Foundry.
  The rejected representation needs only 192 height bytes, or 384 bytes including
  top material, but cannot preserve these routes. The selected dense occupancy
  uses 6,144 bytes with constant-time material queries.
- Grounding, gravity/jump apex, wall and ceiling contact, one-cell stepping,
  blocked two-cell obstacles, late coyote jump, landing jump buffer, and
  non-finite input cancellation.
- Fall-to-checkpoint recovery preserves discoveries and does not mark completion.
- A separate ordinary route deliberately jumps over the third relay, hits the
  actual locked exit gate, returns to restore that relay, observes gate occupancy
  disappear and completes without recovery.
- Full-row/partial-span pixel equality, invalid-span no-write guards,
  reference/balanced pixel parity at opening and moving/jumping viewpoints,
  stationary-frame stability, and four joined render workers matching sequential
  rows without mutating the frame or counters.
- Pause cancellation clears horizontal drive and buffered jump without advancing
  time or erasing meaningful airborne vertical velocity.
- Deterministic simulation with different render cadences, 36,000 tick traversal
  and repeated resets, zero C++ allocation deltas, and bounded mode storage.
- Slow-camera interpolated positions remain between adjacent authority samples.

## Complete ordinary-control routes

| Route | Ticks at 60 Hz | Action ticks, zero based | Relays | Recoveries | Final state hash |
| --- | ---: | --- | ---: | ---: | ---: |
| Prism Cut | 1,335 | 681 | 3/3 | 0 | 2635295010 |
| Mycelial Vault | 1,335 | 523 | 3/3 | 0 | 1520803648 |
| Foundry gantry | 1,343 | 385, 501, 897, 1004 | 3/3 | 0 | 3420971057 |
| Foundry service tunnel | 1,359 | 385, 913, 1020 | 3/3 | 0 | recorded full trace |

All use seed `0x12345678` and held horizontal input +1. Actions pass through the
same ordinary input contract as the evaluator. The test never assigns position,
relay bits, completion or gate state. The compact [fixture](fixtures.hpp) replays
these exact tick events and verifies completion again. CSVs preserve every input
and observed position. These are automated control-path executions, not claims of
manual physical touchscreen playtesting.

The separate single-contact suite repeats every route through `Engine::pointer`
and `Engine::advance(16667)`, with exactly one footer RIGHT contact held until
completion. It uses upward swipes at the recorded jump ticks and returns near
the original contact to rearm. It never calls `Engine::step` or edits state for
the controlled game. Every integrated position/progress sample matches a separate
ordinary-input reference. Left-footer steering, held-high no-repeat edges,
hysteresis, captured direction, invalid acquisition, bounded catch-up and
menu/focus/scene release fences also pass. These are software coordinate-path
tests; physical calibration, pressure and polling remain unmeasured.

Vault's completed route descends from y=30 to y=48 and returns to y=31. Foundry's
main route climbs from y=49 to y=35, descends to the workshop and climbs to y=34.
Its alternative route reaches a real y=56 service floor and climbs back out.
Neither route uses a decorative floor or a recovery teleport to finish.

## Resource and timing scope

Measured native `sizeof(Sideworld)` is 9,120 bytes, including world 6,144,
background edge arrays 1,280, prepared sky rows 480 and bounded overlay interval
arrays 960. The remaining 256 bytes contain player/camera/relay state, palettes
and counters. Parent framework/DMA/worker stack and linked ESP32 totals are
separate and must not be inferred from this native size.

Each timing row has 121 samples at 320 × 240, seed `0x12345678`, 390 ordinary
right-input ticks and interpolation alpha 0.5. Scope is preparation plus RGB565
raster, excluding LCD transport. Reference and Balanced use equal scene, quality
and output. Fast deliberately omits decoration.

| Scene | Reference p50 | Balanced p50 | Balanced p95 | Balanced p99 |
| --- | ---: | ---: | ---: | ---: |
| Prism Cut | 2.776 ms | 0.909 ms | 6.078 ms | 65.377 ms |
| Mycelial Vault | 5.529 ms | 1.583 ms | 11.604 ms | 21.103 ms |
| Relay Foundry | 4.361 ms | 2.127 ms | 21.330 ms | 91.837 ms |

The shared host showed heavy scheduling outliers; the full distributions and
maxima are retained in [benchmark.csv](evidence/benchmark.csv). Median renderer
cost fell in this run, but tail latency did not improve consistently. These are
wall-clock host timings, not a physical ESP32 FPS prediction or an isolated CPU
microbenchmark. Firmware and owner-board LCD/input timing remain separate gates.

## Retained negative evidence and corrections

The execution workspace briefly went offline with an exec-server HTTP 502 while
the first harness was being written. Source survived, execution resumed, and all
reported passes occurred afterward. No unexecuted output is counted.

The first vertical Foundry design trapped the robot at x≈155.44 beneath a hanging
machine housing while stepping upward. Housing clearance had been calculated
from its center column; the full six-column footprint crossed a rising floor.
The corrected authoring uses the minimum floor height across that complete
footprint. The failed ordinary-playthrough log is retained, and both upper and
lower Foundry routes now complete.

The evidence script originally reused its output directory. Static review found
that a shorter new motion clip could retain older trailing PPM files. It now
archives previous output and creates fresh directories before every execution.
The delivered clips and hashes were regenerated through that corrected path.

The scalar reference is retained. A sparse run representation remains a possible
future memory experiment; it was not needed to meet the current small world
budget and no performance claim is made for it.

## Physical evaluation still required

Verify exact classic board identity and source hashes; ILI9341 landscape and
RGB565 colors; stock 240 MHz CPU/40 MHz SPI; touch calibration and upward gestures;
held contact/release after pause; real display cadence and input poll gaps;
free/minimum heap and both DMA buffers; repeated reset/scene switches; comfortable
slow movement and the complete Vault and Foundry routes. No serial port or board
has been accessed by this specialist.
