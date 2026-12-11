# Nightwood 014 · separate forest and draw-range bench

Nightwood is a walkable pseudo-outdoor forest using the real packed Roofed Atlas volume and controller: 75 ground-level trunks and marker posts, irregular boughs, a long eastbound track, connected bypass, and a split-stone clearing. Air opens to a direction-anchored night sky through the canopy; the renderer stops at the world's air boundary while movement still respects it. Bark, dirt and moss use distinct indexed relief; warm survey markers are landmarks, not interactive lamps. No new renderer, scene menu, explicit objectives, dynamic lighting or inherited cave save. The original cave remains a separate target with the same default 48-cell depth.

![Nightwood long track and denser bypass, native render](nightwood-014-views.png)

## Controls and measurement

Build the separate PlatformIO target `cyd-cavern-nightwood`. Defaults: dual-core, cached Gouraud, four-row bands, forest texture, scanlines off, 40 MHz SPI. No NVS campaign reads/writes from this target. The usual world gestures navigate; BOOT hides the HUD during play, and the touch menu returns to the trailhead. Keep serial closed except during direct commands/benchmarks.

- Serial `0 / 1 / 2 / 3 / 5` sets depth to **48 / 32 / 24 / 18 / 12** cells, `R` cycles; `?` reports requested and presented ranges. The cap is camera ray depth, not Euclidean range. The last five cells fade toward haze; the cutoff also stops DDA, so it can save work as well as change appearance.
- Nightwood serial `A / B / C / E` resets position/view/speed to long track, dense bypass, split-stone clearing and diagonal approach. No touch input during comparisons. From the repo experiment folder, `python tools/nightwood_range_bench.py COM9 --view A --view B --cap 24 --cap 18 --seconds 3` records paired ABBA windows, first/last pose, completed frames, ray steps, projection and DMA wait. A read-only geometry/render measurement with diagnostic camera positioning; it never flashes. Run only on the authorized board with this image already loaded. All settings are ephemeral; the script exits at 48, closes serial and writes a new evidence file.
- All software timings below are host reference results, **not** CYD FPS. Hardware run and moving visibility/fading acceptance not yet performed.

## Matched ray work, internal 160×120

| View | 48 | 32 | 24 | 18 | 12 |
|---|---:|---:|---:|---:|---:|
| A long track | 225,862 | 225,862 | 220,996 | 208,861 | 185,681 |
| B dense bypass | 203,351 | 203,351 | 203,351 | 203,351 | 194,796 |
| C clearing | 195,761 | 195,761 | 195,761 | 195,761 | 195,761 |
| E diagonal approach | 203,679 | 203,679 | 203,677 | 202,504 | 198,437 |

24 reduces work by only 2.2% on the long track; 18 saves 7.5% and 12 saves 17.8% there. Dense or near-blocked views gain little or nothing. That is why the image boots at 48, not 12. Same view 48 left / 12 right:

![Long track draw-distance A/B, native render](nightwood-014-range-ab.png)

Host fixture verified three corridors, actual forward movement, a ray that sees open sky, range/pose changes fenced from active frames, all 20 pose/range combinations exactly equal for full/strip and scanlines on/off, plus frozen simulation state and save bytes. The compiled Nightwood target should be evaluated separately from the cave and never overwrite an unrecorded board state.
