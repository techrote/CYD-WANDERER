# Crystal Run 017

An isolated CYD-WANDERER evaluator based on Longwood Shape Lab 016. No change to the daily-driver target, source VISI0NS effects, or existing board profiles. Retain 016 as rollback. Target: classic ESP32-2432S028R, no PSRAM, ILI9341 320×240 at 40 MHz, ESP32 240 MHz. Build with `pio run -e cyd-cavern-crystal-run` from this directory.

## The run

A 144×28×12 cell volume: a broad central run, two independently reconnecting side loops, six chambers, and 22 crystal group sites. Cyan crystals and veins lead through violet stone, with amber markers at some turns. There are no objectives or ladder gates. The central five cells are clear along the entire run. Crystal columns have vertical diagonal cuts: the hybrid mode uses the analytic wedge for one cell parity and explicit two-triangle intersection for the other. The cuts are local 45° shapes, not a general free-mesh renderer. Both share the same body collision.

- Cruise starts at 8 cells/s. Tap **Menu → Cruise Speed** to cycle 3 / 6 / 8 / 12. A serial **S** selects 12; **W** returns to 8.
- Drag in the world to turn and drive. **STOP** brakes. **BOOT** toggles the HUD; if the menu is open, it resumes the run. Tap **RANGE** to cycle draw distance (default 64 cells).
- At 115200 baud, **A/B/C/E/F/G/H** choose seven fixed views. **K/V/M/J** select cube/analytic wedge/two triangles/hybrid without changing the map. **6/9/7** select draw range 64/96/128, **?** prints counters, and **p** pauses/resumes. Use fixed views and unchanged distance for geometry comparisons.

## Evidence

[Camera contact sheet](evidence/crystal-run-017/camera-views.png) (host RGB565, views A/B/C and E/F/H); [floor plan](evidence/crystal-run-017/layout.png) (west spawn amber, cyan crystals, teal reachable tile centres). This is the actual map renderer, not mockup artwork.

`tests/cavern_crystal_run.cpp` checks 2,215 body-clear reachable centres, both independently reconnecting loops, seven real camera views, exact full/banded output, and both intersection paths. Movement reaches 0.2 cells per 60 Hz tick, stops at the far wall, remains blocked for 60 ticks, reverses, and survives branch/chamber steering and crystal contact. The scheduler permits up to 12 simulation ticks per presented frame for this target so 6 FPS does not inherently cap movement below cruise. That is not a touch-to-photon measurement or a guarantee of 6 FPS on the panel. On-device frame pacing and touch feel need a physical pass.
