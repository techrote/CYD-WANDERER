# Roofed Atlas · exact dual-core ray projection 003

Experimental bench candidate. No board reset, connection, flash or physical
FPS result from this change. The flat-lighting option remains independent.
Grid and single-core projection are the defaults. Geometry, saves, rendered
resolution, inputs, HUD and projection arithmetic are unchanged.

## Ownership and bounds

One immutable interpolated frame snapshot carries the camera basis and ray
origin. A job is four internal rows of 160 rays, split two/two using the
already-allocated display worker pinned to the other ESP32 core. Workers read
the frozen volume and write their own indexed rows and row-local counters.
The caller joins before reducing counters and servicing touch. There are 30
jobs and 30 caller-only service points, in the same places as the serial
control. Both paths use the same arithmetic and reduction. Display transfer,
save, touch and simulation never run on the worker or overlap a projection
job. No additional image, new task or per-frame heap allocation. Worker
startup failure leaves the serial path usable. A job is bounded by geometry
and ray cap; no hard wall-time bound or physical touch latency is asserted.

## Check and compare

In this directory:
```sh
c++ -std=c++17 -O2 -pthread -fno-fast-math -ffp-contract=off -Ivendor/visions/include tests/cavern_projection_parallel.cpp cavern/cavern.cpp -o /tmp/roof-projection-003
/tmp/roof-projection-003
pio run -e cyd-cavern-research
```

The native fixture checks serial, concurrent two-half, and reverse-order
scheduling, exact RGB565, total/max ray steps, unchanged 64-byte save and state,
and caller-only service with the mutation fence active. It follows three full
routes including ladder/progress transitions. This is correctness, not timing.

On an authorized compatible unit with the matching layout and verified
rollback, use `?` for status, `v` for projection only, `g` for flat/grid,
`s` for service policy, and `t` for display-row workers. Start with default
sparse service, unchanged `t`, grid, then serial/dual/dual/serial, followed
by the same four windows in flat. Contrast the same camp, horizon, wall and
ladder poses; use measured completed hardware intervals and wall/frame
deltas, ray counts, stack watermark, minimum heap and touch gaps/drops. Check
`projection_parallel_last_present`, not requested mode, and expect 30 jobs
when active. The 10 FPS floor and 12 FPS target are physical criteria.
