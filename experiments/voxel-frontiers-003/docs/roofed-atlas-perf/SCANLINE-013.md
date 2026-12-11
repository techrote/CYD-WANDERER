# Roofed Atlas 013: coherent scanline and weathered strata auditions

Two separate ESP32 images from the same commit:
- `cyd-cavern-research`: control/diagnostic, features off at boot. Match 011 with Gouraud, banded dual-core and original texture, then toggle only scanline reuse.
- `cyd-cavern-scanline-strata`: standalone art audition; starts cached Gouraud, banded dual-core, scanline and reworked texture. Experimental; no changed production/default target.

Commands: `l` Gouraud, `v` dual-core projection, `b` bands, `z` coherent scanline, `y` original 011 texture, `q` new texture (takes priority if both are enabled), `?` reports modes and certified pixels. Close serial after changing settings. Same scenes, camera rules, save schema, controls and stock 40 MHz SPI.

One conservative shared 8-pixel grid walk is used only if visible endpoints follow the same ordered crossings with margin and stable direction signs. The remaining pixels reproduce the original DDA's one-axis hit depth and use the existing perspective-correct hit coordinates for shading. No affine screen-space color interpolation. Near ties, grazing limits, ladders, uncertain spans and outside-world hits use the exact reference ray. This is not a polygon renderer.

The weathered variant keeps the broad motion cues of the original while smoothing blocky bands, using pinched mineral strata and quieter fine veins. A second 2 KiB wall LUT is bilinearly sampled at the first hit; a staggered floor pattern has separate relief. No added rays, materials, lighting or geometry changes.

![Same pose 011 texture (left), reworked texture (right)](scanline-013-texture-ab.png)

**Host fixture:** 127 route poses including 83 moving; 786,848 of 2,438,400 internal pixels certified; RGB565 exact with scanlines on/off for original and reworked textures, also split/full; step counts, saves and state unchanged. 21,308 unchanged material-6 glyph samples; reworked capture changed 15,217 blue wall pixels. One host timing pass 302.53 → 273.28 ms across 127 prepared frames, no claim of on-board speedup or full-render equivalence outside this tested population. Physical target: compare identical 011-appearance modes, quiet ABBA + a moving route; assess new texture separately.
