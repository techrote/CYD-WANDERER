# Roofed Atlas projection: exact work and bounded setup reuse

The selected implementation moves immutable DDA setup out of individual rays.
It retains the same 32×32×12 packed volume, 160×120 indexed production image,
96-step ray limit, 48-cell distance limit, axis tie decisions, materials, shading,
collision and ordinary-control routes. It does not add persistent storage.

## What changes

`Cavern::prepare` computes the camera cell, fractional offsets and initial cell
material once per complete image. The vertical ray direction is constant across
each image row, so its sign, reciprocal and first boundary distance are prepared
once per row. The private camera-only `rayPrepared` retains the horizontal setup
and the original bounded traversal. The public `ray` remains unchanged as the
conservative geometry oracle and invalid-frame fallback.

The fast path requires finite trigonometric values and a finite camera origin
inside the volume. Ordinary image-plane directions have magnitude below 2.264
per component, independently of heading and pitch. They cannot all be zero.
No integer conversion occurs before the finite, in-volume origin check. The
frame service callback acquires input but cannot mutate simulation authority
before the image is finished. This ownership rule is part of the adapter test.

## Exact-source experiment

Run `python cavern/run_ray_setup_comparison.py` from the experiment directory.
The reference is commit `30e5e2ff0087b68e9b1b1d540323aeb16b867350`.
Reference and selected C++ sources and their respective common headers compile
inside separate namespaces. Only explicit ordinary Input fields cross that
boundary; this prevents the newer progress header from silently changing the
reference implementation.

Both complete routes and subsequent full turns and pitch-limit observations
run through ordinary controls. The comparison checks 5,619 complete RGB565
frames (431,539,200 pixels), 13,038 ordinary ticks, identical per-frame ray work,
and 30 service callbacks per image per implementation. It compares interpolation
at 0, 0.37 and 1.0. Its 1,873 adjacent ABBA/BAAB timing blocks use identical poses
and complete projection work. Every timing sample, including slower selected
samples, remains in `trials.csv`.

The receipt binds both Git identities, the actual materialized sources,
compilers, input hashes, raw measurements and output inventory. The independent
archive reader recalculates populations, quantiles and adverse counts from raw
rows and checks every compiled-source transformation against Git. A dirty
development run remains diagnostic evidence and cannot become a final package.

Initial development medians for selected/reference projection time were 0.930,
0.944 and 0.943 in successive controlled host runs. Their adverse sample counts
were 508, 468 and 486 respectively; p95 ratios were 1.247, 1.110 and 1.132.
These are retained experiment results, not a target-device performance promise.
Use the final package's source-bound `summary.json` for its selected measurement.

## Target resources and practical limits

The actual pinned Xtensa compiler can augment the same experiment using
`--target-compiler PATH`; `--target-only` accepts only the unchanged clean native
receipt and does not rerun or replace the host timings. It preserves the original
native receipt separately. The optional firmware job performs this augmentation
after its pinned toolchain installation.

The inspected Xtensa 8.4 development objects kept the persistent Cavern size at
25,932 bytes. Compiler per-function stack frames changed from prepare 128 plus
public ray 176 bytes to prepare 176 plus private ray 128 bytes: 304 bytes in
either direct hot-path pair, before the fill lambda and other callees. The
defensive fallback pair is 352 bytes. These are compiler frames, not complete
transitive stack depth or measured physical stack high-water. The existing
8,192-byte loop stack is unchanged. The final linked image and exact target
objects, rather than host object sizes, establish flash and static DRAM.

The host projection comparison excludes device scheduling and display transfer.
The research firmware still performs 30 cooperative `delay(1)` service calls
per frame and reports their time separately within projection. Physical ESP32
FPS, input latency, display cadence, watchdog behaviour and free-heap/stack
margins remain **NOT RUN**. Match the actual camera, geometry, movement and wall
contact when evaluating them; stationary travel is not a rendering gain.
