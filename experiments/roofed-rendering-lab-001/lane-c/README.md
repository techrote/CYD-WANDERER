# Lane C: wire-order palette and target delivery

**Draft/HOLD. No physical device, emulator, flash, merge or release operation.**

[RESULTS.md](RESULTS.md) is the completed target/transport report. The
[immutable delivery manifest](evidence/FINAL-DELIVERY-MANIFEST.json) records
13 isolated app packages and the separately rejected large Longwood mesh.
The inherited unbounded LCD, touch and worker waits remain a mandatory HOLD.

This isolated transport candidate preserves the scalar roof renderer and emits
SPI-order RGB565 during the indexed-palette gather. The two 256-entry palettes
cost exactly 1,024 extra bytes and are prepared once per scene reset. HUD,
menu and portrait composition retain native RGB565 composition followed by one
swap. All clock probes use the original native-order display sink. No queue,
task, DMA buffer or wait is added. Macro-off targets retain their original
render-row signature and display adapter layout.

The candidate removes a separate 76,800-pixel swap loop from a HUDless native
frame. This is 153,600 bytes of loads plus 153,600 bytes of stores in the
source-level operation count. It does **not** reduce LCD payload, the number of
world samples, geometry, shading or any physical timing measurement. A later
board comparison must justify its small extra memory cost and complexity.

## Reproduce the host qualification

From the repository root, with GCC supporting C++17:

```sh
python3 experiments/roofed-rendering-lab-001/lane-c/run_transport.py --out /tmp/roof-lab-wire --cpu 6
python3 experiments/roofed-rendering-lab-001/lane-c/run_transport.py --out /tmp/roof-lab-wire-sanitized --cpu 6 --sanitize --smoke
```

Choose an available CPU instead of 6 when needed. This runner builds Crystal
Run, Nightwood and Roofed Atlas cases from the shared mandatory workloads. It
compares every RGB565 wire byte, including both HUD states, and checks scene,
movement and save hashes, fresh sample counts, expired strip ownership, clipped
spans and ended-frame guards. Alternate presentation/menu cases are additional
parity guards; their samples are not reported as native performance results.

The ownership test compiles the actual `vendor/visions/src/esp32.cpp` adapter
and pipeline against a borrowed-buffer oracle. That oracle retains the DMA
pointer until drain and detects writes while borrowed. It exercises rejected
buffer/queue sizes, double submit, every native-strip submit failure and every
released wait failure. Intentional double-swap and live-buffer-write negative
controls must be detected. This is a software contract test, not an ESP32 or
panel emulator.

Conversion timings are a separately labelled host microbenchmark. A fixed
prepared native strip is sampled with alternating ABBA/BAAB order, eight
warmups, 32 groups and 32 strip conversions per timed batch. Corresponding
strip timings are summed and divided by repetitions to describe one frame's
conversion work. Projection and SPI are excluded. Every group, including
slower groups and outliers, remains in the raw CSV. `evidence/host-probe/`
retains the earlier one-conversion-per-clock-call probe, whose very short
samples had severe scheduler/timer noise. Its `nightwood` file used the larger
**ShapeLab Longwood fixture**, as recorded by its compile flags; it is not the
mandatory plain Longwood scene. The completed qualification uses plain
Longwood without `CAVERN_SHAPE_LAB`. Neither the earlier scene mismatch nor its
outliers are silently replaced by the later declared protocol.

## Build the independent target

```sh
pio run -d experiments/voxel-frontiers-003 -e cyd-cavern-crystal-run-wire
```

The target extends the scalar lab control and enables only
`CAVERN_WIRE_PALETTE=1`. It boots fresh native landscape 320×240, HUDless, at the
40 MHz LCD control clock. The build receipt rejects combinations with mesh or
empty-prefix acceleration. The declared stack, DMA and scene storage budgets
are inspected from the linked Xtensa descriptor; runtime free/minimum heap,
largest blocks and task stack high-water remain unmeasured until an authorized
physical run. `TRANSPORT-AUDIT.md` records the installed SDK, bus and wait
contract distinctions.

## Packaging and source custody

`package_app.py` accepts a clean exact Git checkout and completed target build.
It verifies the receipt, input blobs, expanded flags, Xtensa ELF, app image
checksums and app-to-ELF digest. Its archive contains exactly one `.bin`, the
application, plus compressed diagnostics and exact partition assumptions.
It contains no partition, bootloader, OTA-selector or NVS replacement image.
`--verify` checks the resulting ZIP independently against Git source blobs,
member hashes, CRC, image structure and embedded source fingerprint.
Final packages pin the strict common benchmark protocol separately from their
firmware source tree. Verification therefore needs the public control commit
`ae5675796c3487be1a1ffaa837423f1087fa46f0` in the clone as well as the image's
own commit; a full clone of the published lab branches supplies both.

`identity_guards.py` edits a private copy of the real mesh include and confirms
the production inventory invalidates its fingerprint. The source checkout is
never mutated by this negative control. Final published images must be rebuilt
or re-linked after the published commit is known so the receipt names that
exact clean source, not a prior local checkpoint.

## Remaining failure boundary

**The no-unbounded-waits gate remains unsatisfied by the inherited driver and
worker.** LovyanGFX waits on the SPI busy register without a deadline, including
some submit operations. The worker borrows a stack job and joins with
`portMAX_DELAY`. A timeout cannot return while those references remain live.
The current Sink contract says a failed wait has released its buffers; simply
adding a timeout would violate that contract and risk use-after-free. A safe
future fault-latched design must retain the frame, buffers and worker job,
stop submissions, and service input without mutating their contents until a
documented abort or actual drain. This candidate does not claim that work is
complete and adds no overlap requiring such a new lifetime.
