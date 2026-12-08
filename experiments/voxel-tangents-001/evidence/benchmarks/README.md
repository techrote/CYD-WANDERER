# Interleaved benchmark evidence

This is a compact, byte-for-byte copy of the successful run at
build/benchmarks-interleaved/20261208T192053Z. The original experiment receipt,
JSON, CSVs, summary and logs are unchanged. COPY-MANIFEST.json maps each retained
file to its original path and SHA256. The executable is deliberately omitted
from this evidence subset; its exact SHA256 remains in the original receipt.
REPORT-TABLES.md and table-audit.json are separately derived from the copied
raw samples, without changing measured outputs.

## Reproduce

From experiments/voxel-tangents-001 on a host with Python 3 and a C++17 GCC
compiler:

    python3 tools/run_benchmarks.py --baseline evidence/benchmarks/original-sequential-benchmark.json

The runner creates a fresh timestamped directory under
build/benchmarks-interleaved, compiles the actual four shared C++ sources and
records source hashes before and after execution. It fails rather than producing
a successful receipt if any bound source changes. No network access, board,
serial device or physical flash operation is involved. The Python runner uses
POSIX process accounting; these retained results were produced on Linux.

The exact compiler, flags, host CPU information, commands, source identities,
binary identity, process timings and context switches are in receipt.json.
The measured binary SHA256 is
022338236b1015b0315ba3e5b13de83b60e2fcd0ab77995b8307e484940740d6.

## Measurement scope

Every scene has three actual Engine instances, the same seed 0x12345678, the
same two ordinary simulation ticks per frame and interpolation alpha 0.5.
Execution order rotates every frame. After eight warmups, each quality has 120
samples and occupies each timed position exactly forty times.

Preparation measures Engine::beginFrame, including mode preparation and shared
HUD text formatting. Rows measure 240 actual Engine::renderRow calls, including
the shared overlay. Full RGB565 image hashing, parity comparisons, telemetry
inspection and result recording are outside both timers. Host-only capture
arrays are not firmware allocations. Preparation plus rows excludes simulation
ticks, LCD transfer, physical input and display pacing.

Reset timing is separate and measures rebuilding the current selected scene
through Engine::select. Each mode's reset performs initial default Balanced
preparation, so reset measurements for the three quality slots are the same
operation. Constructor timing separately measures placement construction of the
Engine's default Aviator scene and excludes allocator latency. Tick and timer
overhead distributions are also separate. Native mode and Engine sizes are not
total firmware RAM or measurements of target free heap.

The source calls no worker executor in this benchmark. Shared-host scheduling,
frequency and cache conditions remain uncontrolled. The reported tails and
context switches must remain visible; this run does not establish board FPS or
a universal algorithmic gain.

## Correctness and interpretation

All 896 Reference/Balanced full frames and authoritative status comparisons
passed. Isometric Fast also passed all 128 exact image and work-counter alias
comparisons. Aviator Fast doubles depth steps, while Sideworld Fast omits
front-face micro-detail shading; both changed pixels in every retained frame.
Their results are quality tradeoffs.

The original sequential-block benchmark is retained unchanged as
original-sequential-benchmark.json, with its earlier path/hash in
original-sequential-origin.json. It measured hashing inside rows and retained
80 frames; this benchmark excludes hashing and retains 120. Absolute old/new
times therefore are not a matched before/after speedup.

The original Isometric Balanced/Fast medians differed by roughly 2.83 times even
though those names select the same algorithm. Interleaving reduced the median
paired ratio to 1.034, with noisy p95/p99 ratios 1.712/2.434. Variation between
these aliases is not evidence of an algorithmic optimization.

REPORT-TABLES.md provides independently recomputed p50/p95/p99 tables and pooled
reset/tick p95 values. Its audit recomputed 189 renderer percentiles from the
raw CSVs, verified 40/40/40 order counts, and checked exact source/output hashes.
