# Lane C — classic CYD transport and target audit

Disposition: **Draft/HOLD. No physical board, DevRig, flash, merge, or promotion.**
Base source: `1e579c617395fd44cb869ee819696d10527cc40b`, the optional scalar
traversal on the pinned Crystal Run 023 source. This audit began as the early
target cost-model checkpoint. [RESULTS.md](RESULTS.md) and the immutable
delivery manifest record the completed build and host results.

## What the target actually does

The project selects `espressif32@7.1.3`, `esp32dev`, 240 MHz classic ESP32,
40 MHz DIO flash, 4 MiB flash and `default.csv`, without PSRAM. Its compiler is
pinned to Xtensa GCC 8.4.0 / esp-2021r2-patch5 and Arduino to
`4.20017.260907+sha.dcc1105b`. The linked compiler/package manifests, exact
flags, app/partition image headers and resource descriptor are retained
with each new image; those are build evidence, not proof of a physical board's
actual configuration.

The cloud build resolved PlatformIO 6.1.19, Arduino **2.0.17** inside that
package, ESP-IDF **4.4.7**, Xtensa GCC **8.4.0 / 2021r2-patch5**, esptool
**4.11.0**, LovyanGFX **1.2.32**, and XPT2046 commit
`d57f64c8b5f2bc5b8d10d121550806eeff7b06d9`. The precompiled SDK configuration
contains a 160 MHz default; Arduino `initArduino` instead calls
`setCpuFrequencyMhz(F_CPU / 1000000)`, and these targets define
F_CPU=240000000L. Lab telemetry reports the observed frequency. The SDK default
alone must not be reported as the running CPU clock.

The source uses LCD **SPI2/HSPI** on SCLK14/MOSI13/MISO12/CS15/DC2 and touch
**SPI3/VSPI** on SCLK25/MISO39/MOSI32/CS33. They are independent ESP32
peripherals in this board profile. Touch acquisition during a display
transaction therefore does not imply contention for the same SPI bus. Only
the loop task calls display methods; the persistent core-0 worker handles
joined projection or RGB565 row conversion. Pin mapping and driver ownership
are facts of `platform/esp32/board.hpp` and `vendor/visions/src/esp32.cpp` at
the pinned base, not deductions from a differently wired CYD variant.

[ESP-IDF 4.4.7 SPI master documentation](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32/api-reference/peripherals/spi_master.html)
identifies SPI2 and SPI3 as independent general-purpose controllers and
requires DMA-capable internal storage with word-aligned buffers and lengths.
It also requires serialization when multiple tasks use one device. The
current [stable guide](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/peripherals/spi_master.html)
now resolves to 6.1.1; features from that version must not be assumed present
in this older Arduino package. The installed SDK version and actual LovyanGFX
implementation are checked separately below. No ESP-IDF or
external rendering code is copied into the experiment.

## Native display cost model

Full native 320×240 RGB565 contains 76,800 fresh samples and **153,600 payload
bytes**. Arithmetic only, with one data bit per SPI clock:

| Quantity | 40 MHz control | 80 MHz comparison after existing qualification |
| --- | ---: | ---: |
| Whole-frame pixel payload floor | 30.720 ms | 15.360 ms |
| One 320×8 strip, 5,120 bytes | 1.024 ms | 0.512 ms |
| Number of strips | 30 | 30 |

These floors exclude address commands, setup, gaps, locking, byte-order
conversion, contention and panel scanout. They are not throughput predictions.
The firmware retains the existing 40→80→40 GRAM probe, three changing patterns,
exact readback requirement and 90-second lease; no candidate bypasses it.
Prior 80 MHz success applies to its recorded board/path only.

The current pipeline already renders the next strip into the other RGB565
buffer before draining the previous transfer. Adding another ordinary
ping-pong queue would repeat that mechanism. On the hard-H COM9 capture,
projection is roughly 419 ms; the one-strip wire floor is about 1 ms.
Consequently the main opportunity is removing real CPU work, not assuming
that an apparent 417 ms ownership lifetime is 417 ms of wire use.

`transfer_ownership_us` spans **submit entry to observed drain return**. It
includes time in which the CPU computes the next strip and the transfer may
already have finished. `wait_us` measures explicit blocking time at drain;
neither counter is optical scanout or input-to-photon latency. Completion
intervals include the application schedule, input, serial and persistence
between presents. Stage sums that overlap must not be added as if disjoint.

## Physical baseline limits carried forward

The retained [COM9 report](https://github.com/techrote/CYD-WANDERER/blob/c7af9f5b601f19f51c353febbefbe0ec21aebfb6/experiments/voxel-frontiers-003/evidence/com9-native-dda-023/2026-12-12T0245Z/COM9.md)
records original 023 app SHA-256
`a02114f434c0633997f4d128970c7a819d7012ba57fdff1765c734e5fb373e56`
and scalar app SHA-256
`81a6155bca928dd27bdad1b6d58dd1efcf69da56780d17e37082d927785e93b0`.
At range64, projection medians were 435.140 and 418.676 ms, respectively,
with equal 1,267,830 ray steps. That is a **3.7836%** reduction across the
recorded flashes; it does not reproduce the much larger host percentage.
There are seven distinct presents per recorded range, no moving trajectory
and no original range128 baseline. Serial polling cadence differed across
the original/scalar sessions, so total intervals cannot support a matched
throughput claim.

The scalar report's zero input-queue-drop increments do not establish smooth
input or simulation. Input-gap high-water reached 202 ms, and `dropped_ticks`
rose from 38 to 279 at range64 and 361 to 603 at range128. These inherited
defects remain visible in the benchmark contract. This mission has **no new
physical timing result**.

## Narrow transport hypothesis

Candidate: retain the same scene, traversal, lighting, input and strip
ownership, but use pre-swapped RGB565 palettes for HUDless world conversion.
The display already needs SPI-order bytes. A prepared palette can emit those
bytes directly, removing the separate full-frame swap pass in that case.
HUD/menu/portrait output retains the normal native-RGB565 renderer followed by
an explicit swap; it must match the complete reference wire stream exactly.
The separate clock-qualification path continues through its native-order
sink. This is a compile-time isolated target, never combined with the new
mesh or empty-space acceleration targets.

The bounded added storage is two 256-entry uint16 palettes (1,024 bytes),
with 512 swaps at palette construction. For each HUDless native frame the
hypothesis removes 76,800 uint16 loads, shifts/combines and stores from the
dedicated submit-side loop. Actual CPU savings depend on the Xtensa compiler,
cache behaviour and task schedule. A static count or host benchmark is not
an ESP32 timing measurement. If the target disassembly still performs the
same per-pixel swap or if any native/wire/HUD parity fails, reject the claim.

Full host qualification compared 1,356 fresh native frames: 812 Crystal Run,
260 plain Longwood Nightwood and 284 Roofed Atlas. Another 24 presentation/menu
parity frames are excluded from native performance counts. In total,
105,984,000 RGB565 pixels match the native renderer after exactly one swap.
The actual-adapter oracle passed 16 native/HUD pairs and 60 released failures.
ASan, UBSan and float-cast checks passed the same suite. LeakSanitizer cannot
run under this executor's ptrace instrumentation; that failed attempt is
retained and leak checking is explicitly disabled for the successful run.

## Ownership and failure boundary

The existing pipeline admits two distinct non-overlapping buffers, one
outstanding transfer, joined row jobs and a frame mutation fence. A failed
configuration retains the prior valid configuration. Tests cover
undersized/overlapping buffers, render into a borrowed buffer, double
submission, failures on each strip and late/retired work. Wire-order output
must never cause a second swap or allow a live buffer to be modified.

Inherited waits require an explicit limitation: the original worker uses
`portMAX_DELAY` and LovyanGFX's completion wait has no error result. Treating a
timeout as transfer completion would let the pipeline free or reuse a live
buffer and is incorrect. This experiment introduces no additional worker,
queue or wait. A full fault-bounded transport replacement would need a
documented abort/release mechanism or retained quarantined storage; it must
not claim safety merely because a timeout was added.

`WAIT-BOUNDARY.md` traces the reachable waits and supplies an executable
retained-storage example. The all-waits gate is explicitly **NOT SATISFIED**;
normal ownership qualification is not fault-bounded hardware recovery.

## Evidence status

* Completed source-matched reference and scalar clean-cloud image receipts; no rebuilt
  app is called the previously flashed binary without a matching hash.
* Completed installed Arduino/IDF/LovyanGFX audit and targeted Xtensa disassembly.
* Passed exact wire-frame parity with HUD on/off, negative oracle and lifecycle tests.
* Delivered independent target app packages, partition bounds, static DRAM/IRAM/flash,
  declared dynamic storage and supplementary stack-usage objects.
* Runtime internal/DMA free heap, largest block, stack high-water, service gap
  and all actual board timings remain **NOT MEASURED** unless supplied by a
  later authorized physical evaluation.
