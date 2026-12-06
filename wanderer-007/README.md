# Wanderer 007: slower Basalt traversal

The original Basalt Cathedral scene now travels at 30% of 005/006 movement
speed: 4.5 Q8 units/tick instead of 15. Crystal Floodlands still travels at
15 Q8 units/tick. Fractional steps accumulate in both axes; this does not
cap display FPS, change the renderer, replace a scene, or change portals.
The stock autopilot path is unchanged.

Apply [the full patch](stock-course-steering.patch) to the clean pinned
VISI0NS source `8a5cab55e814993361ba0aa3724746eacaa110a4`, not on top of an
earlier Wanderer patch. Build `pio run -e cyd-wanderer` and test only on COM9.
For Windows line ending normalization use `git apply --ignore-space-change`.
The app image built at 694,928 bytes, SHA-256:
`7f99bcf883842e57f1452df2d9422bdc623304413bc8fd2d86f0bef998628ec8`.

Host witness: 40 neutral ticks measured 180 Q8 in Basalt and 600 in Crystal;
40 reverse ticks in Basalt returned to its starting X. Both Basalt steering
arcs, both directions of scene transfer, two stock opening frames and menu
isolation also passed. The ESP32 build passed. Boot now prints
`CYD-WANDERER stock-port-007`. The [006 measured defaults and live timing](../wanderer-006/README.md)
are retained. 007 is flashed and verified on COM9; see the [hardware receipt
and live timings](com9-live-witness.md). Subjective smoothness and
physical touch response still need the owner’s playtest.
