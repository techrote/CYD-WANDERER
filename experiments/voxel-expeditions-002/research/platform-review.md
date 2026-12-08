# Embedded ownership and progress review

**Experimental / Draft / HOLD. Physical acceptance remains NOT RUN.**

This review covers the successor's real Engine, stock classic-ESP32 adapter,
bounded NVS transport, resource descriptor and independent target-object
inspection. The protected 001 source and its exact archive remain unchanged.

## Resource facts from the target compiler

The firmware lane at source
[8aa1e16ad5b86ed4f3f6ab8eedfe1a8a188a7eb2](https://github.com/techrote/CYD-WANDERER/commit/8aa1e16ad5b86ed4f3f6ab8eedfe1a8a188a7eb2)
printed the actual Xtensa ELF descriptors in
[Actions run 48175865742](https://github.com/techrote/CYD-WANDERER/actions/runs/48175865742).
These are a source-specific engineering snapshot. Final delivery uses the exact
package's freshly decoded resources.json and ELF binding.

| Firmware | Engine bytes | Resident mode bytes | Engine + DMA allocation payload | Engine + DMA + declared task-stack payload |
| --- | ---: | ---: | ---: | ---: |
| Aviator | 108,992 | 108,624 | 119,232 | 131,520 |
| Sideworld | 27,916 | 27,604 | 38,156 | 50,444 |
| Relay Mesa | 10,824 | 10,512 | 21,064 | 33,352 |

Each image has two separately allocated 5,120-byte DMA strips, a declared
4,096-byte worker stack and an 8,192-byte Arduino loop stack. The touch queue is
384 bytes. Static linker DRAM is 25,316 bytes in each snapshot; it already
contains static queue and adapter storage, so those bytes must not be added
again. Compiler object sizes come from the retained flash descriptor, not native
sizeof or an inferred count of gameplay arrays.

The extra 56 bytes in Aviator's Engine are its frame-owned navigation text.
They are not a second image or terrain arena. Linked flash-section usage in
this build is 437,597 / 435,505 / 422,373 bytes for Aviator / Sideworld / Mesa.
Those values are not firmware.bin file sizes. IRAM sections total 62,803 bytes.
The companion [source-specific comparison](platform-comparison-8aa1e16.json)
retains all actual ELF hashes and decoded fields.

These payload totals exclude allocator metadata/alignment, task control blocks,
semaphores, driver allocations and maximum simultaneous temporary storage.
Preferences/NVS may allocate internally during startup or save. They therefore
do not establish free/minimum heap, largest available block or runtime stack
high-water. There is no on-device full RGB565 framebuffer and no second resident
terrain arena. Browser RGBA conversion storage is compiled only into the web
adapter.

PlatformIO selects exactly one mode source and TANGENT_ONLY value per image.
The Engine union therefore contains one mode in firmware; the combined browser
union contains the largest mode, not the sum of all three. Scene recipes refill
bounded existing arrays without allocation. Invalid mode/frame transitions are
rejected before destruction or reconstruction.

## Frame, worker and DMA ownership

The loop acquires touch samples into a fixed queue. Display service callbacks
only acquire/enqueue; they do not mutate the simulation or active renderer.
Overflow cancels input and requires a valid release, rather than replaying an
arbitrary partial gesture.

The Engine advances a fixed 60 Hz simulation before presentation and bounds
catch-up work. Its beginFrame/endFrame interval rejects state mutations.
Projection work, when explicitly selected, joins before row generation.
The same persistent worker handles one synchronous row/projection job at a time.
Its release/acquire publication and blocking completion handshake keep the
stack-local job descriptor alive until worker use has ended.

The display pipeline renders into the peer strip while DMA borrows the previous
strip. It drains the old transfer before submitting the new one, drains again
before returning, and joins row work synchronously. RGB565 byte swapping happens
only after that strip has become the sink's exclusive property. The selected
continuous-address sink sends successive full-width bands into one LCD window;
it does not reduce full-frame wire payload.

NVS service runs only after present returns, both DMA strips are released,
worker jobs join and endFrame clears the mutation fence. A successful periphery
double witness proves this software protocol under its modeled callbacks.
It does not prove physical FreeRTOS scheduling, SPI signal integrity, LCD update
semantics, worst-case driver delays or owner motion comfort.

## Bounded durable progress

The common record is a versioned 64-byte little-endian structure with CRC32.
It contains selected stages, completed-stage bitsets, seeds and render settings.
It does not save a live pose, partial gate state, pointer contact, decoded arena
or unbounded inventory. A resumed selected stage starts at its safe entrance.
With no restored record, firmware deliberately starts the first new expedition.

The transport uses NVS namespace cydexp002. Each separate image has its own two
alternating keys: a0/b0 for flight, a1/b1 for Sideworld and a2/b2 for Mesa.
Those are 128 payload bytes per image; actual NVS flash consumption includes its
own metadata and storage behavior. Mode identity is validated both on read and
before every write, including a combined Engine accidentally switched to another
mode under a previously bound transport.

Only deliberate progress revisions become pending. A two-second quiet interval
debounces revisions; a failed write/readback retries no more frequently than
five seconds. There is no per-tick flash write. Exact readback and CRC validation
must succeed before a write is acknowledged. An interrupted/invalid newest slot
can fall back to the prior valid slot. Revision ordering and time subtraction
handle unsigned wrap.

The native transport witness covers short writes, corrupt readback, fallback,
unavailable NVS, invalid records, quiet-period debounce, frame fencing and
millisecond wrap. Its companion combined-mode witness checks all three key pairs,
mode-change refusal and a CRC-valid wrong-mode payload being rejected without
changing the Engine. In the cited run these passed 38 and 33 checks, respectively.
Physical power-loss behavior remains subject to the actual NVS implementation
and is not established by the Preferences double.

The status command emits expedition-save with ready, restored, pending,
verified_writes and error fields. Saved progress is acknowledged only after
readback. A save may still consume time between frames; its effect on touch
service and displayed cadence must be measured on an explicitly authorized
device. No hypothetical timing is substituted here.

## Arithmetic and measurement decisions

The target inspection compiles the actual production C++ with the pinned Xtensa
compiler and retains objects, disassembly, symbol listings and compiler static
stack frames. With xtensa-esp32-elf-g++ 8.4.0 (esp-2021r2-patch5), the direct quotient symbol
is 16 bytes and has six decoded listing instructions, including one actual
Xtensa quos. The corrected reciprocal symbol is 129 bytes with 48 decoded
listing entries, table loads, mull/muluh operations and correction branches.
That listing includes an ill padding/disassembly entry. The whole projection
listing also includes byte directives and both control-flow alternatives.
These are code-shape observations; neither 48/6 nor symbol-size ratios measure
executed cycles. The reciprocal remains an explicit comparator. No general
reciprocal speedup is established.

Balanced flight projection uses the proven signed-32-bit product bound
73,728 times 24,576 = 1,811,939,328, below 2,147,483,647, while Reference retains
its wider expression. Native exactness witnesses remain the pixel authority.
Static instruction counts include branch alternatives and are not executed
cycle counts or a device-speed measurement.

The Mesa row-range cache adds 120 bytes and retains exact painter order. On
the AMD EPYC 9V45 host with GCC 13.3.0, its paired benchmark rebuilds both
variants, interleaves ABBA/BAAB process order, retains 3,072 raw phase records
across twelve matched poses and checks every RGB565 frame outside timers.
Each pose/variant has 128 retained observations after eight warm frames per
process. The reference comparator removes only the 120-byte range change,
so authored geometry, seed, alpha, output dimensions and quality are matched.

All twelve median total times improved: before/after ratios range from 1.042
to 1.180. Preparation costs increased while complete-row work fell. The four
opening poses illustrate both the benefit and retained adverse tails:

| Opening scene | Before total p50, us | After total p50, us | Before total p99, us | After total p99, us |
| --- | ---: | ---: | ---: | ---: |
| Original Mesa | 527.466 | 447.075 | 555.267 | 617.060 |
| Copper Delta | 487.997 | 427.725 | 520.946 | 601.317 |
| Crown Observatory | 619.043 | 576.209 | 654.407 | 609.739 |
| Signal Foundry | 511.862 | 446.453 | 532.002 | 496.489 |

Three of twelve p99 totals worsened; the largest change was Copper Delta's
third sampled pose, 712.144 to 855.681 us. The cause of those tails is not
established. They remain in the raw CSV and receipt, and the result does not
establish a universal tail-latency improvement. This supports retaining the
small exact cache on the tested host, with target performance still requiring
measurement. Lost development-host timings are not used as delivery evidence.

The bounded interior study separately retains 1,600 occupancy bytes and
19,200 indexed-image bytes in a 21,368-byte native object. At its stationary
entry view the same run measured 109,667 DDA steps (maximum 19 per ray),
preparation p50/p95/p99 1,140.110 / 1,153.149 / 1,174.782 us, and row conversion
31.928 / 32.359 / 37.546 us. Its complete zero-contact key route uses 2,307
fixed ticks. This is a native geometry GO; it is not an admitted fourth
firmware or a target display-speed result.

## Donor custody and notices

All nine vendored display/compute files match the Git blob identities in
vendor/SOURCES.json at this source. That ledger pins CYD-WANDER
e376edd06ef5416a61dbdeb195a496d0c8812784 with the original VISI0NS
8a5cab55e814993361ba0aa3724746eacaa110a4 lineage. All six retained notice files
are identical to the preserved001 copies: Diviner MIT, LovyanGFX, XPT2046,
Emscripten, Apache-2.0 and LGPL-2.1. Component notices remain attached to their
actual components; no blanket original-source licence is invented.

The independent lineage job verifies 19 protected baseline files and all
299 preserved001 files, retains the 27 original005/006/007/008/010 files,
rebuilds and passes the original004 witness against its unchanged pinned donor,
and downloads/strictly verifies the original f6bffcf0 browser and firmware ZIPs.
The later bbc8293 evidence tree is never substituted for those original bytes.

## Remaining physical gate

An authorized owner evaluation should check actual touch alignment and release
behavior, calm slow motion, transitions, recovery and stage-resume behavior;
then record sustained displayed FPS, free/minimum heap, largest internal block,
loop/worker stack high-water, DMA/worker join delays and input-service gaps.
The adapter exposes software counters for that purpose. A full 320 by 240
RGB565 frame contains 153,600 payload bytes; at the stock 40 MHz SPI clock its
payload alone needs 30.720 ms, a theoretical ceiling near 32.55 full frames/s.
Commands, bus ownership, preparation, DMA completion and input service add work.
No host frame-rate conversion is presented as physical LCD performance.

Host renderer timing,
WASM cadence, linker sizes and peripheral doubles cannot fill this gate.

No serial port was opened, no historical COM identifier was assumed to name a
current device, and no reset, flashing or physical hardware operation was
performed by this work.
