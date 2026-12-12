# Why a narrow timeout cannot close the inherited wait gate

**Result: the mandatory no-unbounded-waits gate is NOT SATISFIED.** The wire
candidate adds no wait, task or queue. Normal ownership tests pass; they do not
prove recovery from a hung peripheral or worker. All images remain Draft/HOLD.
No hidden reset, task deletion, watchdog bypass, DMA abort or save change was
added.

This conclusion comes from installed Arduino 2.0.17 / ESP-IDF 4.4.7 and
LovyanGFX 1.2.32 source. `evidence/sdk-source-audit.json` binds the inspected
files by SHA-256; final target receipts include the installed dependency
inventory. Actual linked bus wait/command/submit instructions are retained in
each target's hot-path disassembly.

## Calls an outer drain deadline cannot intercept

| Application call | Actual installed call path | Unbounded operation |
| --- | --- | --- |
| `beginFrame` → `lcd.startWrite` | `Panel_LCD::begin_transaction` → `Bus_SPI::beginTransaction` → `spi::beginTransaction` → Arduino `spiSimpleTransaction` | HAL mutex acquisition uses `xSemaphoreTake(..., portMAX_DELAY)`. A `dmaBusy` check does not certify mutex acquisition. This profile has one display owner, but the function has no fault deadline. |
| `beginFrame` → `lcd.setAddrWindow` | Window commands → `Bus_SPI::writeCommand`, `writeData`, `dc_control` | These functions start and wait for controller actions internally. `SPI_USR` loops have no deadline. A precheck cannot bound a peripheral action started inside the callee. |
| `submit` → `lcd.writePixelsDMA` | `Panel_LCD::writePixels` → `Bus_SPI::writeBytes` | DMA setup waits for `SPI_USR` before installing descriptors. A healthy sole-owner precheck may avoid the ordinary initial wait; it is not an all-path fault proof. |
| `wait` → `lcd.waitDMA` | Panel → bus wait | `Bus_SPI::wait` spins until `SPI_USR` clears and has no error result. Caller polling can avoid this particular call while busy only if the loan remains retained. |
| `endFrame` → `lcd.endWrite` | `Panel_LCD::end_transaction` → bus wait / cleanup | Cleanup itself waits. It is not a documented abort and cannot be called to release a retained timeout. |
| Clock qualification / GRAM reads | `displayClock` and bus read-data/read-pixel paths | Internal busy waits also occur during readback and clock transitions. Bypassing the required qualification would change the accepted clock contract. |
| Touch service on independent SPI3 | XPT2046 `update` → Arduino SPI transaction / `transfer16` | Touch uses separate hardware but also has HAL mutex and `cmd.usr` waits. A frozen-render loop can acquire healthy touch; bounded touch-fault service requires bounded touch-driver operations too. |

The installed classic `spi_reg.h` does **not** define `SPI_DMA_OUTFIFO_EMPTY`.
FIFO waits behind that conditional in the multi-SoC library are not claimed as
reachable here. The unconditional/classic `SPI_USR` paths establish the gap.
The Arduino display path uses HAL ownership and direct registers/DMA
descriptors; it does not call ESP-IDF `spi_device_queue_trans` for these rows.

The [ESP-IDF 4.4.7 SPI master contract](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32/api-reference/peripherals/spi_master.html)
distinguishes submission from a completed result and requires transaction and
buffer storage to remain valid until completion. A wait timeout is not proof
of DMA release. Replacing this transport with queued IDF transactions would
require a coherent bus owner, compatible panel commands/readback and clock
qualification. It cannot safely be mixed into the active Lovyan HAL bus as a
single interchangeable wait call.

## Why returning false is unsafe today

`Sink::wait()` represents completion or a failure that has released borrowed
storage. `Pipeline::present` clears `outstanding` after that boolean result,
runs cleanup and permits removal of the frame fence or resource recovery.
Returning false after a deadline while DMA still owns a pointer would let the
caller reuse or release live storage. Stopping future submissions is not
sufficient.

`Esp32Rows::forRows` and `render` publish a pointer to a stack-local `Job` that
references caller-owned projection, scene, render context and output storage.
Their foreground joins use `portMAX_DELAY`. A timeout-return invalidates those
references while a worker may still read or write them. The worker's indefinite
idle notification wait is normal idle behavior; the unresolved fault gate is
the foreground join/shutdown acknowledgement. Mesh shading using the existing
joined executor inherits the same boundary. A bounded host-thread join cannot
qualify the target's FreeRTOS behavior.

## Safe retained-fault design boundary

A future design needs an explicit completion state for **retained ownership**,
alongside released success/failure. Present state, Projection, RenderContext,
worker job and pixel buffers need stable storage until actual release. A
retained fault must keep Session fenced, stop simulation/render/save mutation,
reject new jobs/submissions, and avoid `endFrame`, worker destruction, resource
reset or task deletion. A late worker may complete into still-owned storage;
the strip becomes retired only after its join is observed.

A visible fault indicator must avoid the faulty LCD: bounded GPIO/backlight
and bounded serial enqueue can report the latch. Healthy-touch acquisition
may continue without game dispatch; full touch-fault recovery needs its own
bounded driver. Recovery must either prove release through a documented
hardware abort or retain storage until owner-directed recovery. It cannot
silently reset the chip or clear saves.

This requires error propagation through the driver paths in the table and a
retained present/worker lifetime. It is larger than a final-DMA timeout patch.
Driver descriptor allocation and actual heap margins remain separate checks;
static mode-size admission does not measure the largest free DMA block.

## Runnable example and negative controls

```sh
python3 experiments/roofed-rendering-lab-001/lane-c/run_wait_example.py --out /tmp/roof-wait-example
```

The example checks retained storage across normal/wrapping clocks, keeps the
buffer and frame fenced during later acquisition opportunities, and detects
unsafe cleanup and a returned borrowed worker context. An intentionally
non-returning callee demonstrates why an outer precheck cannot bound its
internal wait. The **host supervisor** terminates that test process after
0.25 seconds. This is a negative test mechanism, not a firmware abort, device
timing result or hardware emulator. The example is not compiled into firmware
and does not claim the missing driver work has been implemented.
