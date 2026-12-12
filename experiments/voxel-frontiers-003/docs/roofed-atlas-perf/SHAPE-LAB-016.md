# Longwood Shape Lab 016

Separate 144×28×12 packed test scene. Builds the same renderer in three switchable modes, preserving the original published Longwood 015 and Nightwood 014 images. The trail extends beyond 128 cells, with one grove where both shape paths can be viewed close up.

- **Cubes (K):** original packed-cell traversal and collision control.
- **Diagonal half-cubes (V):** tagged trunk cells are vertical half-prisms. Only tagged occupied cells perform an extra analytic plane intersection; a ray that misses the filled half continues through the grid. Actor collision checks the same half-plane against its local footprint; no painted collision. Other cells are cubes.
- **Triangulated diagonals (M):** exactly the same half-prism, but its cut quad is intersected as two real triangles within the DDA cell interval. The grid handles the remaining axis faces. Useful as a controlled cost comparison, not a generic imported mesh renderer. Shared texture lookups still use the existing sampling conventions, not an independently authored mesh UV set.

![Same grove view: cubes, diagonal planes, triangulated diagonals](shape-lab-016-ab.png)

**Host evidence:** on a close test pose, the plane and mesh found the same first material/cell for all 19,200 rays, including 15,792 cut-face hits. Worst depth delta <0.000001 world units; the displayed 16-bit images matched exactly across the two cut-face modes. The cube-to-wedge comparison changed 55,332 display pixels at this close pose. 360 identical movement ticks and independent acceptance of the empty half verified consistent collision. One native run: cube 1.70 ms, plane 2.12 ms, triangles 2.29 ms; do not extrapolate this timing to ESP32 FPS. Scanline reuse is disabled when non-cube geometry is selected; its current visibility proof is for full cubes only.

**Range:** 48 / 64 / 96 / 128 at the long trail in cube mode consumed 232,115 / 234,496 / 236,811 / 238,020 ray steps. 128 reached 139 steps in the longest ray because a ray can cross multiple grid axes; this image raises the DDA step bound to 224. The compact occupancy+trait total is 12,096 B. The same camera and map are used at all four depths. Exact counts and host conditions are in [the witness output](shape-lab-016-host.txt).

## Operator

Build the isolated target `cyd-cavern-shape-lab`. Starts cube geometry (K) at 48; BOOT toggles clean view and the visible RANGE footer cycles eight ranges. Serial: `0/6/9/7` for 48/64/96/128, `H` for the close grove, `A` for the long trail; `K/V/M` to swap geometry and `?` for requested/presented settings and actual shape-check count. A return to cubes is rejected when the player is inside space only available in the cut form. No new save or NVS access.

```sh
python tools/nightwood_range_bench.py COM9 --view A --cap 128 --seconds 3
python tools/nightwood_shapes_bench.py COM9 --cap 64 --seconds 3
```

These tools do not flash. Keep the same view and input state, and close serial after a quiet benchmark. Bench tooling, target build and source are separate from **physical validation**, which has not run at publication. Preserve the exact 015 image for rollback.
