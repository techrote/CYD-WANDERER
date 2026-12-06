# Wanderer 003: stock VISI0NS plus controls and exits

Build against [VISI0NS 8a5cab55](https://github.com/techrote/CYD-VISI0NS/tree/8a5cab55e814993361ba0aa3724746eacaa110a4). Apply [the integration patch](stock-controls-and-transfer.patch) to a separate checkout and run `pio run -e cyd-wanderer`. Use a complete checkout or include `experiments/voxel-worlds-003` when sparse, so the upstream source fingerprint can read all of its inputs. The source repo and stock checkout are unchanged. No alternate renderer, asset rebuild, palette replacement, LCD addressing changes, DMA changes, or new arena.

- Opening is the original Crystal Floodlands, RENAISSANCE preset 0 / Tidal. The second scene is the original Basalt Cathedral, preset 1 / Noir.
- Always advances at the stock 15 Q8/tick default pace unless terrain blocks movement. Hold an outer third to arc within the stock route corridor; releasing levels steering without stopping. The center toggles direction once per press, not while held. Invalid reads do not change steering or direction.
- The forward Crystal exit crosses original map x=45. Basalt exits forward at x=50 or in reverse at x=13. These are camera positions, not timeouts or menu controls. The travel hook emits a reciprocal preset request only; it is consumed at the end of a simulation step by the original scene selector, which fences touch release and invalidates the display. Both scenes keep their original content.
- No extra labels or menus. The stock serial protocol remains available for diagnosis.

## Verified

[Stock physical benchmark](../docs/stock-baseline-com14.md) is the comparison control, not a claimed performance result for this build.

The [host test](host-witness.cpp), linked to the candidate VISI0NS core, passed: opening frames for both presets match stock pixel-for-pixel, fixed advance, both lateral arcs, one reversal per press, reciprocal in-world exit coordinates, single-use request, two stock App loader generations, and exactly 101,376 bytes of scene arena. ESP32 image built: 693664 bytes; SHA-256 `a5b1764ee9e82c7a1f1fdbae94b6285ac6947883e41e566e33e824a86ef04e3b`. PlatformIO's static RAM estimate matches stock at 40,748 bytes. Device flash, panel-touch and moving performance of this new candidate are pending.
