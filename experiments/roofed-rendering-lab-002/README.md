# Roofed rendering lab 002 — first implementation checkpoint

**Issue #20. Draft/HOLD.** Neither candidate is promoted; no board or physical access, no new agent mission, no changes to PR #19 or mainline. The current research branch is based on the evidence-only successor db00d4aeb81c4dd968f9c4190cead898efa8349c of the physically compared exact-prefix source 657a3ad390a6bc6463f3f8cbefd3db369e7b24c4. The matched scalar control remains ae5675796c3487be1a1ffaa837423f1087fa46f0.

## Cost attribution intake

The late [physical A/B](https://github.com/techrote/CYD-WANDERER/blob/b75554a0a11b0d45aa09970bfb2fad7ed494d162/experiments/roofed-rendering-lab-001/evidence/com9-native-physical-20261212/NATIVE-AB.md) shows a 19.0–20.8% projection reduction across four stationary poses/ranges; A then B, not ABBA. [Worker evidence](https://github.com/techrote/CYD-WANDERER/blob/b75554a0a11b0d45aa09970bfb2fad7ed494d162/experiments/roofed-rendering-lab-001/evidence/com9-native-physical-20261212/WORKER-AB.md) supports dual4: 342 ms vs 657 ms single4. At H/128, 916,496/1,275,608 logical events bypass scalar decisions; no FP additions eliminated. [Quiet evidence](https://github.com/techrote/CYD-WANDERER/blob/b75554a0a11b0d45aa09970bfb2fad7ed494d162/experiments/roofed-rendering-lab-001/evidence/com9-native-physical-20261212/CLOCK-LOW-RATE.md) shows 341.87 ms projection, 354 ms completed interval (2.82 firmware presents/s); 80 MHz did not improve this pose. Not optical/input-to-photon or moving cadence.

The inherited [target audit](https://github.com/techrote/CYD-WANDERER/blob/db00d4aeb81c4dd968f9c4190cead898efa8349c/experiments/roofed-rendering-lab-001/lane-a/TARGET-AUDIT.md) reports libgcc __divsf3 for horizontal reciprocals, 5 instruction types per prefix-loop iteration including stack delta reload, 1,453 linked bytes and 192 B entry frame for Crystal rayPrepared. Source counts are not cycles. Up to 153,600 horizontal reciprocals and 76,800 screen-u divisions per native frame; compiler may fold constants or hoist some work. 76,800 fresh ray samples and accepted shade/geometry remain.

### A0 — measured-stage diagnostic

CAVERN_LAB_COST samples rotating 1/64 of landscape pixels (1,200/frame). Each row owns its private counters, reduced only after the existing worker join. Records raw elapsed direction, reciprocal/setup, conservative prefix, scalar suffix including material lookup and hit construction, nested shaped intersection, shading, row setup, frame setup, joined job wall, and a 32-pair clock calibration. Sampled counts include rays, DDA rays, material reads, shaped calls, logical and skipped events. Host uses truncated monotonic nanoseconds; Xtensa uses local CCOUNT cycle deltas with wrap-safe subtraction. No logging from workers or inside pixel loops; requested serial status adds a separate record. Clock overhead, branch overhead, scheduler interruptions and worker stacks require independent measurement. Nested shape cannot be added to inclusive suffix; worker CPU-cycle totals are not wall-clock. Material lookup is counted but not separately timed yet. No new bounded-wait claim.

### B1 — native U-table (all supported pitch)

Independent compile flag CAVERN_LAB_NATIVE_U_TABLE, only native landscape: 320 exact binary32 values, constexpr flash table 1,280 B. Replaces repeated u division, preserves original operations after it. No per-Projection or Cavern allocation. Not the old 160-wide U-table workload. Cache contention / target compiler benefit not established.

### B2 — exact zero-pitch XZ cache

Independent flag CAVERN_LAB_XZ_CACHE. Enabled only for valid native landscape without scanline optimization, sp == 0 and cp == 1. Compute dx/dz, reciprocal and first crossing once per column; on all other paths keep original per-ray math. Direction invariants follow from forward == 1 for every row. Sentinel threshold and multiplication evaluation order unchanged. Stores 320 * 24 = 7,680 bytes in inactive indexed-image scratch above the native 8-row strip; memcpy avoids alias/alignment UB. Frame ownership freezes and rewrites this scratch before the workers read it. No temporal ray reuse, no extra framebuffer, no reduced sample count; each pixel still performs independent 3D DDA, shapes and shade. Up to 152,960 fewer horizontal reciprocal evaluations on eligible frames (153,600 to 640, not a cycle or FPS estimate); disabled for nonzero pitch. Candidate witnesses use the actual cached values. Need full parity, mixed raster/ownership/worker tests, target resource/stack audit and board A/B. Extra reads and cache overhead may regress.

## Executed initial arithmetic evidence

Standalone strict GCC 14.2 x86-64 kernel, deterministic generated directions, including signed zero and pitch +/-0.6: 19,660,800 zero-pitch setup comparisons, 68,812,800 native table setup comparisons, **zero** bit mismatches in dx/dz/delta/first crossing. These populations overlap; not distinct renderer rays or frame tests. Retained negative controls: replacing successive additions with first + n*delta differs in 887,356/1,000,000 sequences; reciprocal with a truncated exact seed + one float Newton iteration differs in 456,867/1,000,000 trials (maximum 2 ULP). The latter seed is generated from the true reciprocal and is only an adverse numerical control, not an implemented faster reciprocal algorithm. Reject both as exact paths. Preserve raw summary in evidence/kernel-local.json and reproduce using kernel.cpp.

## Reproduction

From repository root:

    g++ -O2 -std=c++17 -fno-fast-math -ffp-contract=off -I experiments/voxel-frontiers-003/cavern experiments/roofed-rendering-lab-002/kernel.cpp -o /tmp/roofed002-kernel
    /tmp/roofed002-kernel
    python experiments/roofed-rendering-lab-002/run.py --scene crystal --variant xz-cache --out /tmp/roofed002-xz --timing

Use a fresh output directory per scene/variant. Default equality runs the full existing 812 Crystal, 284 Atlas or 260 Longwood case selector. --smoke is explicit. --timing uses smoke poses and preserves ABBA/BAAB raw trials; --timing-full enables full matched host timing. Variants u-table, xz-cache, cost-prefix and cost-scalar are separately compiled against the actual corresponding pinned control. Both pixel/hit negative controls and state/save/step/strip checks are retained. The previous physical scalar/prefix pair is NOT replaced by a rebuild. Target PlatformIO environments extend the existing lab native scalar/prefix configurations. Do not flash without separate authorization.

## Remaining gates

No full renderer host, target linked image or physical measurements from this checkpoint should be assumed until actual run receipts are available. Do not combine candidates until their independent correctness and cost are established. Next after measurements: row-invariant exact Y crossing sequence or conservative integer event ordering, and axis/SurfaceReworked32 specialization with exact signed rounding. Prior macroblock, X-run and multiply shortcuts remain rejected. CAV3 export/CRY1 import and inherited LCD/touch/worker bounded waits are HOLD. Complete full geometry/pitch, moving and worker parity, phase cost attribution with observer-effect control, target disassembly, per-scene tail timings, source-matched packages and finite later quiet board campaign.
