# Compact native and sanitizer qualification evidence

These are copies of actual execution receipts and logs. The original receipts
are unchanged; COPY-MANIFEST.json records original paths, byte counts and SHA256
identities for each retained copy. Executable binaries and large image/trace
capture directories are intentionally omitted from this compact evidence subset.
Their hashes or reproduction commands remain in the original receipts and
module evidence. This is not an executable distribution.

## Contents

| Directory | Evidence and scope |
| --- | --- |
| native | Parent's full native qualification receipt, its nine bound test logs and original sequential benchmark JSON |
| sanitize | Parent's full ASan/UBSan/float-cast-overflow qualification receipt and nine bound test logs |
| esp32-review | Independent real-adapter peripheral-double test: 73 native and 73 ASan/UBSan assertions; unchanged source-bound receipts; empty diagnostic streams |
| esp32-review/stack | Six actual pinned Xtensa compiler static stack-usage files for the modes and Engine |
| aviator-thread-sanitizer | Actual persistent-thread Aviator projection test under ThreadSanitizer, with its original result and empty diagnostic stream |

The parent native and sanitizer receipts bind the same source fingerprint:
f277fe5e2c4e6738b072a8b4e5d7955e50e515b60e4119718f8615965edcf103.
They retain their original build commit/tree and dirty-worktree status. Exact
file hashes identify the tested code; later documentation commits do not change
those identities.

The compact logs include all three game-mode witnesses, independent Aviator
geometry, joined projection, shared Engine/input ownership, real ESP32 adapter
queue behavior and Sideworld single-contact controls. Only receipt-bound parent
logs were selected; older unbound temporary test files were not substituted.

## Reproduce

From experiments/voxel-tangents-001:

    python3 tools/build.py host
    python3 tools/build.py host --sanitize --no-leak-sanitizer
    python3 tests/run_esp32_review.py
    python3 tests/run_esp32_review.py --sanitizers

The parent sanitizer lane disables leak discovery because the execution
environment uses ptrace. Other sanitizer checks remain enabled; this is recorded
in its receipt. The standalone adapter sanitizer lane enables ASan and UBSan and
also records disabled leak discovery.

For Aviator ThreadSanitizer reproduction, run from aviator:

    g++ -std=c++17 -O1 -g -pthread -fsanitize=thread aviator.cpp test_parallel.cpp -o /tmp/aviator-tsan
    TSAN_OPTIONS=halt_on_error=1 /tmp/aviator-tsan

Its broader source/artifact receipt is
../../aviator/evidence/source-receipt.json relative to this directory.
The code uses a persistent native worker with synchronous joins. This test does
not run FreeRTOS or electrical DMA.

## Limits

The ESP32 adapter witness includes real board mapping, setup, acquisition,
dispatch, loop, Engine and the vendor display pipeline. Peripheral doubles
supply raw touch samples, allocation failures and display transfers. They prove
the exercised software paths, not physical touchscreen calibration or LCD
acceptance. The double's worker runs rows sequentially; concurrent projection
parity has separate native threaded evidence.

The target stack files contain static per-function frame sizes. They are not
peak worker-stack measurements and do not include all RTOS, library or interrupt
costs. Actual free/minimum heap, largest block, worker high-water, input gaps,
LCD output and touch behavior remain physical evaluation items. No physical
device, serial port or flash operation was used for these retained executions.
