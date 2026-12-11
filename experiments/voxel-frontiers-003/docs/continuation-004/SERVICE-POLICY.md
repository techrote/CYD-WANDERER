# Roofed Atlas cooperative service policy

The optional research adapter retains an acquisition-only callback after every
four completed internal rows, including the final block. Its 160 × 120 projection
therefore executes 30 callbacks. Simulation, input dispatch, NVS writes and frame
replacement remain outside the owned projection/display lifetime.

## Why the scheduling experiment is bounded

Final 003 delayed one scheduler tick at every callback. The 004 default uses an
8,000 µs elapsed-work budget: at each unchanged callback location it acquires input
if due, observes elapsed time since the last wake, and delays one tick when the
budget has expired. It checks acquisition again after waking.

The interval is an 8 ms budget plus at most one four-row computation/acquisition
chunk. It is not a hard wall-time bound. If every chunk already exceeds 8 ms,
there are still 30 sleeps. If a complete projection takes less than the budget,
there can be no internal sleep; the existing end-of-loop delay remains. The last
callback accounts for the trailing row block. Unsigned arithmetic handles the
32-bit microsecond counter wrapping.

Serial s selects the retained every-callback yield policy for comparison. Both
policies use the current pre/post-yield acquisition checks. The comparison path
is not a byte-identical final 003 adapter. No watchdog setting, task priority,
worker lifetime, stack allocation or simulation authority is changed.

## Exact pinned framework observations

The inspected Arduino framework is the pinned
4.20017.260907+sha.dcc1105b package. Its classic ESP32 dio_qspi sdkconfig declares
CONFIG_FREERTOS_HZ=1000, Arduino loop core 1 and an 8,192-byte loop stack, task
watchdog timeout 5 seconds, panic enabled and CPU0 idle monitoring. The framework
starts loopTaskWDTEnabled as false. These are compiled framework defaults, not
physical runtime observations or a reason to disable watchdogs.

The inspected delay implementation calls vTaskDelay(ms / portTICK_PERIOD_MS).
With that pinned configuration delay(1) is one scheduler tick. The target adapter
asserts the expected 1 kHz configuration at compile time.

Retained source hashes:

| Framework file | SHA-256 |
| --- | --- |
| tools/sdk/esp32/dio_qspi/include/sdkconfig.h | 0c59411564977afd6dd8f0175d018309608c95c0d1a3ad34d02bd93ab67bde3d |
| cores/esp32/esp32-hal-misc.c | d6374832d4e7d987e8c9eb71aa36f12e6f03a5d16c298a139a6b222a108788d1 |
| cores/esp32/main.cpp | 130ee85dbf77f5343ce3b7a4f9b9355316fb293105603af8cd70ebbcaff5d9ff |

## Read the right measurements

Status reports actual projection/service time, callbacks, yields and yield time,
maximum observed work interval, total and projection acquisition counts, current
queue occupancy, queue high-water, drops and acquisition gaps. Compare these with
simulation, dispatch, raster, transfer/wait, completed presentation interval,
heap minimum, largest internal block and row-worker stack high-water.

An 8 ms acquisition budget is not an 8 ms input-to-motion guarantee. Queued samples
are dispatched only after the joined frame has ended. A slow projection/display
can still defer motion, fill the bounded queue and trigger the preserved pause /
valid-release fence. Acquisition count must accompany a yield-policy comparison.

## Practical physical comparison — pending separate authorization

First verify the printed source fingerprint and correct optional research image.
At an unchanged paused pose, record status for both serial s policies with the
same row-worker selection. Repeat a short ordinary turn and forward/reverse
movement at the same cruise speed. Retain raw status, wall-contact state and
queue populations. Check STOP and menu/release behavior, then sustained traversal
for watchdog/reset evidence. Do not infer performance from the host clock model.

Production adapter tests execute real setup, polling, queue, dispatch, projection,
display join and teardown against explicit peripheral doubles. They cover the
retained policy, zero-elapsed projection, simulated 50 / 500 / 2,000 / 9,000 µs
chunks, overflow fencing and identical display pixels. The separate budget test
covers counter rollover and wake-time accounting. Physical touch cadence,
watchdog behavior, CPU time, LCD intervals, heap margin and stack high-water are
NOT RUN.
