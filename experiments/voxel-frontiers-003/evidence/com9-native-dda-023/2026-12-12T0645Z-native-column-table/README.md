# Native 320×240: exact column-factor table

[Matched control](https://github.com/techrote/CYD-WANDERER/tree/4cce4eedbfefd64c64e7196c26532f7008340e94/experiments/voxel-frontiers-003), scalar DDA enabled. In the native landscape hot loop only, use a read-only table for `(x + .5f - 160.f) / 220.f`. Y, row direction composition, DDA order, geometry, shading, sample count, scan certification, collisions and saves are unchanged. Replaces per-sample division, not a ray. Size observed in host binary: 1,280 bytes read-only; mode object remains 32,420 bytes. No change to strip callback cadence.

336 native paths/frames, 25,804,800 fully evaluated samples, 13,440 callbacks and 636 collision ticks; RGB565, ray/work and simulation/save witness records identical. Wrong central column negative changed the image and work fingerprint. Internal separately recomputed ray oracle is unchanged by construction; actual renderer equivalence is the RGB565 hash and work/state witness, not a per-ray candidate instrumentation claim.

Pinned-core x86-64 EPYC 9V74, GCC 14.2, O2 no fast math/FP contraction: two ABBA passes over the same 336 cases. Median projection **6,614→6,251 µs**, p95 8,122→7,569 µs; matched median −5.00%. Split matched median −3.36% and −6.83%, so treat result as directional. Measurements are projection work only. No COM9, firmware build, ESP32 cache/flash timing, or display/touch benchmark run. Do not promote yet; next compile isolated firmware object and confirm that Xtensa actually exchanges division for a load without a spill or IRAM/flash conflict.

Reproduce from the pinned experiment directory by copying native-u.py and run.sh into it and running `bash run.sh <allowed CPU number>`. Raw timings and each oracle are retained.
