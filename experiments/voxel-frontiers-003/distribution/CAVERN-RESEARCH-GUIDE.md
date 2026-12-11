# The Roofed Atlas — separate CYD research firmware

This is an optional experimental successor for the classic ESP32-2432S028R CYD.
It uses the actual 32×32×12 volumetric game, collision, renderer and input router
from Voxel Frontiers 004. The three established game images remain separate.
Disposition: **Draft / HOLD. Physical touchscreen, display cadence, heap margin,
watchdog behaviour and power-loss acceptance are NOT RUN.**

## Start with the offline game

Open `000PLAY.bat` in the companion browser package and choose **The Roofed Atlas**.
It runs the actual compiled C++/WASM game without a server or network. Restore the
three instruments and return to camp; two archives are optional. The upper bridge
and lower mineral nave occupy the same horizontal space at different heights.
The west return shutter opens when the high regulator is restored.

## Single-contact CYD controls

| Contact | Result |
|---|---|
| Hold the world, then drag left/right | Steer relative to the contact's starting point |
| Drag upward/downward in the same world contact | Forward/reverse movement |
| Release | Stop the steering gesture; retain heading |
| LOOK DOWN / LOOK UP footer | Adjust view pitch independently |
| INSPECT footer | Inspect an instrument/archive, or start a nearby ladder transition |
| INSPECT beside a ladder | Ascend from the lower level or descend from the upper level |
| RESUME UP / RESUME DOWN after an interrupted ladder | A fresh contact continues the remembered direction |
| Hold STOP footer | Stop floor travel or suspend an automatic ladder for observation |
| MENU, or the BOOT button during ordinary play | Pause and open the menu |
| CRUISE SPEED in the menu | Cycle through the configured traversal speeds |
| LEVEL VIEW | Restore level camera framing |
| RETURN CHECKPOINT | Return to the last valid instrument checkpoint |
| RESTART ATLAS twice | Confirm a new expedition; any other menu action cancels the confirmation |

No multitouch is required. Use the controls page for the companion keyboard
bindings. A stale or overflowing touch queue pauses the game and requires a real
valid release before another contact can act. This prevents a held finger from
accidentally resuming after cancellation.

A ladder continues automatically after the INSPECT contact is released. Holding
STOP, pausing, losing focus or receiving an invalid contact stops it without forgetting
its direction. Closing the menu or releasing a stale contact does not resume it;
use the fresh direction-labelled footer action. Companion keyboard W/S+Space can
deliberately override the remembered direction. Arrival, checkpoint recovery,
confirmed restart and journal import clear this temporary intent.
STOP/Shift takes priority over an overlapping INSPECT. Releasing STOP or holding
an old INSPECT key cannot resume motion; a fresh action is required. Yaw and pitch
remain available during suspension, while the body stays fixed at the ladder.

## What the archive contains

`firmware/firmware.bin` is the experimental **application-only** image. The
bootloader, partition table and pinned `boot_app0.bin` are separate compatible
components for an explicitly authorized installation. `firmware.elf`, its linker
map, `resources.json` and `build-receipt.json` establish actual target resources.
`SOURCE.json` names the selected source commit/tree, pinned predecessor and the
full production-input fingerprint printed by the running application.
`SOURCE.patch` reconstructs the complete cumulative 004 source from the pinned
Voxel Expeditions 002 predecessor. `SHA256SUMS.txt` and `package-manifest.json`
cover the file inventory. `evidence/` contains native and sanitizer software
witness receipts; their peripheral doubles do not constitute physical evidence.
`evidence/ray-setup/` contains the separately compiled reference and selected
projection experiment, raw paired measurements and actual Xtensa object/stack
inspection. The archive verifier checks the application header's embedded ELF
digest against the packaged ELF as well as the component hashes.

## Reproduce the source and build

Clone `https://github.com/techrote/CYD-WANDERER`, check out the exact `base_commit`
in `SOURCE.json`, then apply `SOURCE.patch` with `git apply --binary`. Alternatively
check out its exact `commit` directly. Enter `experiments/voxel-frontiers-003`.

Use Python 3.12 and PlatformIO 6.1.18. The committed `platformio.ini` pins
espressif32 7.1.3, Arduino ESP32 `4.20017.260907+sha.dcc1105b`, Xtensa
`8.4.0+2021r2-patch5`, esptool `2.41100.260830`, SCons `4.40801.0`,
LovyanGFX 1.2.32 and the exact XPT2046 donor. Run:

```text
python tools/test_cavern_adapter.py
python tools/test_cavern_adapter.py --sanitize
python cavern/run_ray_setup_comparison.py
pio run -e cyd-cavern-research
```

The optional environment runs at 240 MHz CPU and 40 MHz LCD SPI, uses 4 MB flash
and requires no PSRAM. Ordinary `pio run` continues to build the established
three images. Sanitizers require a supported host; an explicitly disabled local
LeakSanitizer is recorded separately from the hosted run.

## Authorized installation and rollback

This archive performs no device operation automatically. Historical COM13 and
COM14 names do not establish present device identity or authorize a write.
Leave the owner's known-good 008 comparison board untouched. Identify the board,
obtain separate owner authorization, preserve the current firmware and NVS, and
compare its actual partition layout before any application-only update.

| Component | Qualified stock-layout offset |
|---|---:|
| bootloader.bin | `0x1000` |
| partitions.bin | `0x8000` |
| boot_app0.bin | `0xe000` |
| firmware.bin | `0x10000` |

An app-only write at `0x10000` is appropriate only after confirming this exact
compatible app-slot layout and the intended boot selection. A full component
installation is a separate authorized operation. Do not erase flash or NVS as a
default preparation step. A separately authorized local session may use the
pinned Espressif uploader with these verified components and offsets. Restore
the saved predecessor components/layout to roll back; do not move historical
release tags or substitute the research binary for a historical asset.

## Save behaviour

The research image uses the distinct `cydcave003` namespace and does not open the
established games' `cydexp002` namespace. Its two alternating 80-byte records wrap
the 64-byte CAV3 progress payload with a sequence number and CRC. Loading validates
both the outer record and inner gameplay semantics before mutating the world.
A corrupt or torn newest slot falls back to the older valid one. A checkpoint
restores a known safe position rather than an arbitrary mid-transition pose.

Writes occur only after the joined display frame, two quiet seconds after a
progress change, with at least five seconds between attempts. Every accepted
write is read back byte-for-byte before it replaces the older slot. Failed
writes retain the prior valid record. Mocked NVS tests cover these paths; physical
power interruption remains an explicit owner test.

If both physical records are rejected, merely opening the game does not rewrite
them. A subsequent genuine progress or configuration change can create a new
record. This differs from the browser's stronger corrupt-storage policy, which
requires a valid import or deliberate restart before automatic replacement.

## Timing and resource interpretation

`resources.json` comes from the linked Xtensa ELF, including the compiler-emitted
Session size, packed volume, 160×120 indexed image, two 5,120-byte DMA strips,
4,096-byte row-worker stack and 8,192-byte loop stack. Static DRAM is separate
from heap allocations, driver state, allocator overhead and runtime free heap.
Application partition capacity is flash space, not available runtime RAM.

At 115200 baud, `?` prints JSON status, `p` pauses/resumes, `t` selects the
existing joined row worker or serial row conversion, and `s` toggles the default
8 ms elapsed-work service policy against the retained every-callback yield policy.
Both policies use the current acquisition checks; the latter is not a byte-identical
003 adapter. The status separates:

- `simulation_us`: the measured simulation-advance call;
- `input_dispatch_us`: acquisition, dispatch, menu/BOOT and serial handling,
  including any reset work triggered there;
- `projection_us`: image preparation, including its cooperative service cost;
- `projection_service_us` and `projection_service_calls`: acquisition/yield time;
- `raster_us`, `display_transfer_wait_us` and `present_us`: display-pipeline phases;
- `persistence_us`: deferred save servicing;
- `completed_interval_us`: consecutive completed presentations, including work
  between them; the first interval is zero;
- input gaps/drops, dropped simulation ticks, ray steps, free/minimum heap,
  largest internal block and row-worker stack high-water.

Projection services acquisition after every four internal rows, including the
last row block. There are still 30 callbacks per frame. The default policy invokes
`delay(1)` after at least 8 ms of observed work since the previous wake; a slow
four-row chunk can exceed that budget. The comparison policy delays at all 30
callbacks. Status includes `projection_yields`, `projection_yield_us`,
`projection_run_us_max`, `projection_service_legacy`, `input_acquired_samples`,
`projection_acquired_samples`, `input_queue_occupancy` and `input_queue_highwater`.
These separate actual acquisition populations from sleeping and queue pressure.
Dispatch still waits until the owned projection/display frame ends, so the 8 ms
service budget is not an input-to-motion latency guarantee.
No simulation mutation or NVS write is allowed within the frame fence. A hard
96-step DDA limit per pixel bounds ray traversal, but neither this bound nor
hosted execution speed establishes useful physical FPS. Matched physical poses,
moving and paused cases, and wall-contact state must accompany measurements.

## Physical evaluation matrix — all rows NOT RUN

1. Verify chip, flash size, LCD rotation, stock clocks, raw touch mapping and
   printed source fingerprint against `SOURCE.json`.
2. Start, hold and release left/right turns; inspect persistent heading; combine
   steering with forward, reverse and each cruise setting.
3. Adjust pitch, release, then steer and move again. Test STOP, menu transitions,
   BOOT pause and scene-independent release recovery.
4. Traverse all three complete ordinary routes, all three ladders, the roofed bridge,
   the passage beneath it, instruments, optional archives and camp ending.
5. Compare identical moving, paused, dense and wall-contact views with row worker
   on/off. Record each timing phase, completed intervals, queue gaps and drops.
6. Run extended traversal and pause/restart cycles while recording heap minimum,
   largest free block, stack high-water and any watchdog/reset evidence.
7. Save, reboot only when separately authorized, restore both slots and test
   deliberately interrupted writes under an agreed recovery procedure.

Retain adverse results. A compiled image and successful peripheral-double tests
do not close any of these physical acceptance rows.
