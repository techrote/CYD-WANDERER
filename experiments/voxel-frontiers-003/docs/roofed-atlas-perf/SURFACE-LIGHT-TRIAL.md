# Roofed Atlas · optional surface detail and local lighting

Source-only experiment on Roofed Atlas 005 `a5bbd77114272e62822a0b9c5bcbeb78169bffc9`. Do not use as the timed 005 control. Default grid, flat and Gouraud images remain exact; neither effect is enabled at boot.

- Enable Gouraud (`l`), then `x` for **material masks** and/or `o` for **baked local lighting**. Both options are volatile. The status line distinguishes requested flags and the last completed presentation (1 = masks, 2 = lighting). Grid and flat ignore the option bits.
- The material masks use 24 bytes of authored 8×8 patterns and the **existing first-hit** UV. Slabs use staggered seams, mineral beams expose a sparse branching motif, and basalt/oxidized metal can show irregular darker pockets. Relief alters the existing fog band by at most one step: this is not a texture RGB fetch or a filtered normal/specular map. Features fade between 3 and 9 cells to reduce distant shimmer; optical shimmer remains untested.
- The light pool is baked into a 14,157-byte flash lookup at the grid corners; four small fixture-local clamped quadratic falloff envelopes contribute to a shared grid. These are not visibility-aware lights and may leak through thin walls. Geometry-derived AO adds one bit per grid corner (1,770 bytes), lazy rebuilt only on first enable or after geometry rebuild; a corner recessed beyond a planar four-neighbor occupation receives modest darkening. Both are interpolated by the existing Gouraud triangles. No additional rays, display transfers, save bytes or geometry edits. Existing material 6 remains on the stock path.
- [Three matched poses](surface-a-b.jpg), rows: camp, upper regulator chamber, lower pump; columns: original Gouraud, masks only, local lights/AO only, both. The lighting reads best at the lower pump; masks are intentionally subtle in the current 8-band palette. Test low-speed motion before promoting either. Do not interpret static samples as panel scans.

## Verification

```sh
c++ -std=c++17 -O2 -pthread -fno-fast-math -ffp-contract=off -Ivendor/visions/include \
    tests/cavern_surface_detail.cpp cavern/cavern.cpp -o /tmp/roof-surface
/tmp/roof-surface /tmp/surface-a-b.ppm
pio run -e cyd-cavern-research
```

Routed 166 sampled poses across three completed journeys. Stock grid/Gouraud hashes equal the independently rebuilt exact 005 reference (`d6d9496127453dd5`), two-branch surface rendering is byte-exact with serial, 400,586 first-hit material-6 samples keep their RGB565 values, and collision/progress state, 64-byte saves, maximum/total ray counts remain unaffected. Each option changed 165/166 poses. Linked firmware 472,081 bytes; native Cavern object 27,704 bytes versus 25,932. No COM board was touched.

One rotated-order x86-64 warm camp-pose run (7 blocks per mode, 32 full projections per block, no LCD/OS isolation) returned median 2.358 ms off, 2.512 masks, 2.584 lamps/AO, and 2.655 both. **Not ESP32 timings**. Separate cold AO rebuild, steady-state render, full-frame wall FPS, and low-speed shimmer/contrast when testing physically; leave 005 performance settings and effect admission thresholds untouched.
