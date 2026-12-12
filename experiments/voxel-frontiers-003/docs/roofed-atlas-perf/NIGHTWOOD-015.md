# Nightwood 015 · Longwood track

A separate 112×32×12 packed Nightwood variant for testing farther views. It expands beyond 014’s 32×32 footprint without extending the production cave, its rollback, or its save namespace. A long trail links two playable detours: a northern survey loop and a southern gully path. The moonpool is a low reflective surface study, not a water simulation. Markers at the far end are real occupied cells, not a screen overlay; bark has vertical grain, pale trunks have interrupted horizontal marks, and the pool has fine directional ripple relief. Movement, collision, sky and drawing use the existing renderer/controller.

![Walkable main trail, bypasses and moonpool in the native map plan](nightwood-015-plan.png)

![Far clearing and moonpool at native display coordinates](nightwood-015-East.png)

## 48 / 64 / 96

Build `cyd-cavern-nightwood-long`. Use the footer **RANGE** touch action or serial `R` to cycle all seven ranges; press BOOT to toggle the normal clean view. Serial `0 / 6 / 9` selects 48 / 64 / 96 directly. The prior 32/24/18/12 controls are unchanged. `A` fixes the long trail, `B` fixes the dense view, `F` is the far midpoint and `G` is the moonpool. `?` distinguishes requested from presented range. Boot at 48, stock 40 MHz, same texture/presentation defaults, scanlines off. No NVS writes or cave progress access.

![Long trail at 48 (left) and 96 (right)](nightwood-015-range-ab.png)

| View | 48 cells | 64 cells | 96 cells |
|---|---:|---:|---:|
| A long trail | 232,115 | 234,576 | 236,891 |
| B dense stand | 202,838 | 202,838 | 202,838 |
| C near clearing looking down trail | 235,850 | 238,302 | 240,240 |
| F midpoint looking toward the east end | 208,318 | 210,408 | 210,408 |
| G moonpool | 201,228 | 201,228 | 201,228 |

Numbers are host DDA step workloads, not FPS. On A, 64 adds 1.06%, 96 adds 2.06% versus 48, with only 392 changed displayed pixels between 48 and 96. Peak walk reaches 106 steps at A/96, proving the old 96-step ceiling would have capped some rays. Longwood allows 192 steps per ray and stores occupancy as a 16-bit column plus one material-trait byte (10,752 bytes total) rather than expanding the cave's 4-bit material array. Forest uses neither the cave corner-occlusion bitset nor the cave save; the original cave stays at its original volume and 96-step bound. At the proposed near-dense conditions a long-range cap has no reason to affect timing materially.

Host qualification: six views × seven ranges; matched full/strip and scanline on/off RGB565, fixed state and save, positive travel along the main path, foot-level corridor clearance, real open sky, reachable moonpool view, and single-press RANGE cadence. [Host trace](nightwood-015-host.txt). New binary not yet measured on a CYD; memory numbers are linked resources, not a start-up heap test. Suggested controlled run:

```text
python tools/nightwood_range_bench.py COM9 --view A --view B --cap 64 --cap 96 --seconds 3
```

Run only against this candidate, with no simultaneous touch and with the serial connection closed afterward. Preserve the exact 014 image as rollback. A pooled-water visual does not establish swimmability, hydrodynamics, lighting simulation or physics.
