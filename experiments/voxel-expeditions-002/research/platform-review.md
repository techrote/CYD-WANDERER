# Embedded ownership and progress review

**Experimental / Draft / HOLD. Physical acceptance remains NOT RUN.**

This review covers the successor's real Engine, stock classic-ESP32 adapter,
bounded NVS transport, resource descriptor and independent target-object
inspection. The protected 001 source and its exact archive remain unchanged.

## Resource facts from the target compiler

The firmware lane at source
[5f108237e7ef3c416ded699a07db62fa3936813c](https://github.com/techrote/CYD-WANDERER/commit/5f108237e7ef3c416ded699a07db62fa3936813c)
printed the actual Xtensa ELF descriptors in
[Actions run 48171763732](https://github.com/techrote/CYD-WANDERER/actions/runs/48171763732).
These are a source-specific engineering snapshot. Final delivery uses the exact
package's freshly decoded resources.json and ELF binding.

| Firmware | Engine bytes | Resident mode bytes | Engine + DMA allocation payload | Engine + DMA + declared task-stack payload |
| --- | ---: | ---: | ---: | ---: |
| Aviator | 108,936 | 108,624 | 119,176 | 131,464 |
| Sideworld | 27,916 | 27,604 | 38,156 | 50,444 |
| Relay Mesa | 10,824 | 10,512 | 21,064 | 33,352 |

Each image has two separately allocated 5,120-byte DMA strips, a declared
4,096-byte worker stack and an 8,192-byte Arduino loop stack. The touch queue is
384 bytes. Static linker DRAM is 25,316 bytes in each snapshot; it already
contains static queue and adapter storage, so those bytes must not be added
again. Compiler object sizes come from the retained flash descriptor, not native
sizeof or an inferred count of gameplay arrays.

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
stack frames. The direct scalar quotient compiles to the real Xtensa quos
instruction. The corrected reciprocal remains an explicit comparator with table,
multiply and correction work; a general reciprocal speedup is not claimed.

Balanced flight projection uses the proven signed-32-bit product bound
73,728 times 24,576 = 1,811,939,328, below 2,147,483,647, while Reference retains
its wider expression. Native exactness witnesses remain the pixel authority.
Static instruction counts include branch alternatives and are not executed
cycle counts or a device-speed measurement.

The Mesa row-range cache adds 120 bytes and retains exact painter order. Its
separate paired benchmark rebuilds both variants, interleaves ABBA/BAAB process
order, retains 3,072 raw phase records across twelve matched poses and checks
every RGB565 frame outside timers. Final ratios must be read from the current
receipt; lost development-host timings are not delivery evidence.

## Remaining physical gate

An authorized owner evaluation should check actual touch alignment and release
behavior, calm slow motion, transitions, recovery and stage-resume behavior;
then record sustained displayed FPS, free/minimum heap, largest internal block,
loop/worker stack high-water, DMA/worker join delays and input-service gaps.
The adapter exposes software counters for that purpose. Host renderer timing,
WASM cadence, linker sizes and peripheral doubles cannot fill this gate.

No serial port was opened, no historical COM identifier was assumed to name a
current device, and no reset, flashing or physical hardware operation was
performed by this work.
