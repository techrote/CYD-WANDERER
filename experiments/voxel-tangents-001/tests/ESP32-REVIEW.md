# Independent ESP32 adapter review

The Aviator specialist reviewed the shared ESP32 adapter, allocation protocol,
worker lifecycle and original vendored display pipeline independently of the
parent's implementation. This is software qualification. No board, LCD, physical
touch panel, serial port or flash operation was used.

## Reproduction

From the experimental root:

```sh
python3 tests/run_esp32_review.py
python3 tests/run_esp32_review.py --sanitizers
python3 tests/run_esp32_review.py --xtensa-cxx /path/to/xtensa-esp32-elf-g++
```

The optional target compile uses the pinned Xtensa 8.4.0 compiler and the firmware
optimization/math flags to emit static `.su` records for each mode and its Engine.
It does not rebuild, upload, run or change firmware. All production source hashes
and commands are recorded in `build/esp32-review/*-receipt.json`.

## What executes

The test includes the real `platform/esp32/main.cpp` and `board.hpp`, links the real
Engine, Aviator and vendor pipeline, and calls the real setup, acquisition,
dispatch and loop functions. Peripheral doubles replace Arduino, LCD, touch,
heap capability allocation and the platform worker APIs. The worker double runs
rows sequentially: these assertions do not qualify FreeRTOS scheduling or
electrical DMA. Separate native threaded parity and ThreadSanitizer evidence
exists for Aviator projection.

The assertions cover calibration endpoints and midpoint rounding, ADC endpoints,
invalid raw coordinates/negative pressure, last valid coordinates retained on
release, exact stock bus pins/40 MHz clock/orientation requests, two simultaneous
5,120-byte internal DMA allocations, internal mode allocation, every startup
allocation failure, worker-unavailable fallback, defensive touch initialization
failure, and cleanup.

The critical lifecycle case holds a real Engine frame open while the real display
service callback collects forty samples into a 31-entry usable queue. It checks
that authoritative ticks, pose, progress and mutation-rejection count are
unchanged. After the frame ends, real dispatch observes overflow, cancels cruise,
discards the queue and fences the still-held contact. Neutral simulation stays
still; release followed by a fresh drag restores yaw. An invalid acquisition
independently exercises the same cancellation and recovery path. The real
pipeline then runs through the real loop with mock transfer delays and checks
joined frame exit and later sample dispatch.

Ordinary serial pause and worker-toggle commands exercise independent row and
projection dispatch. With a frozen pose and identical Balanced quality, the
full submitted image hash stays equal across sequential, projection-only and
row-plus-projection selections. Reference quality bypasses projection dispatch.
Peripheral-double counters establish the adapter's selection behavior; actual
thread concurrency is qualified separately, and device speed remains unmeasured.

## Findings and corrections

The initial adapter accepted a false return from touch initialization. The parent
added a visible failure path and resource cleanup; the test exercises it. The
pinned XPT2046 driver currently always returns true from `begin(SPIClass&)` after
software initialization. Therefore initialization telemetry cannot establish
controller presence or physical touch acceptance. The adapter's release fence
is independently testable even while physical calibration remains pending.

Review of the later worker toggles found that projection telemetry could claim
active projection parallelism in Sideworld or Isometric, which have no such
dispatch. The parent was notified to restrict this field to Aviator. A selected
toggle is distinct from evidence of work actually performed. The final adapter
now restricts both the command and telemetry to Aviator.

The service callback performs acquisition and queue writes only. State mutation
occurs after `present()` returns, row work has joined and borrowed strip ownership
has ended. Queue overflow and malformed samples revoke flight's persistent cruise
and require release before a new touch gesture. No remaining ownership or queue
defect was found in these exercised paths.

The original display pipeline renders into the peer strip while one transfer is
outstanding, waits before the next submission and drains before frame exit.
Failure paths return ownership before `fail()` stops the worker and frees the
engine/strips. The worker's borrowed Job/context pointers are cleared after its
semaphore join; shutdown is called between synchronous jobs. No mode reset or
world replacement is reachable from the acquisition hook.

## Static stack inspection

The pinned target compiler reports these per-function static frames at `-O2`:

| Function | Static frame bytes |
| --- | ---: |
| Engine renderRow | 32 |
| Engine drawOverlay | 176 |
| Aviator renderRow / reticle | 48 / 48 |
| Sideworld renderRow / overlayPixel | 112 / 64 |
| Isometric renderRow / drawTileRow / drawObjectsRow / project | 80 / 112 / 80 / 48 |
| Aviator optional projectColumns | 160 |
| Largest inspected core frame, Aviator world construction | 272 |

These are individual function frames, not peak task stack. The deepest visible
row call chain is roughly 352 bytes before the Scene/worker wrapper and external
calls. No recursive row path, variable-size local array, full device framebuffer
or per-object row allocation was found. The persistent worker reserves 4,096
bytes, but a real high-water reading is still required because compiler spills,
FreeRTOS, library calls and interrupts are not established by this source-level
sum. The mode image and world arrays live in the internal arena, not worker stack.

## Limits that remain physical

The target pin configuration, software capability requests and startup errors are
qualified here. Actual touch orientation, pressure/noise, LCD colour/orientation,
transfer correctness, maximum input gap, minimum free heap, largest block and
worker stack high-water must be measured on an explicitly identified classic CYD.
Hosted mock elapsed time is a test stimulus, never a device performance result.
