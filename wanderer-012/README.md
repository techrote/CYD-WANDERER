# WANDERER 012 — Fine Steering and Lumenopolis

**Experimental / Draft / HOLD. Physical acceptance: NOT-RUN.**

012 preserves 011's signed cruise and independent camera control. It corrects a real low-rate steering dead spot, reduces repeated forest projection arithmetic without changing the compared pixels, and opens the original Lumenopolis city for free exploration.

The qualified 011, historical 008/010 files, tags and release assets remain unchanged. The newly reconstructed candidate requires its own hosted qualification; see RECOVERY.md for the current state.

## Play

Extract the standalone Windows package and double-click **000PLAY.bat** to enter Forest in the actual native C++ executable. In the firmware/evaluation package, **000PLAY.bat** opens the matching offline browser evaluator. Both packages include `browser/000PLAY.bat`; Firefox is a first-class target. Playback needs no server or network after extraction.

| Landscape | Key | Useful first action |
|---|---|---|
| Amber Rift | 1 | Slow cruise, steer along the canyon, reverse near a bank. |
| Amberbreak Forest | 2 | Stop, look with VIEW, then turn and select a signed cruise speed. |
| Low Squall | 3 | Compare stationary viewing with a slow flight through the storm trough. |
| Lumenopolis | 4 | Explore the civic boulevard, plaza approach and radial streets. |

The on-device MENU provides RIFT, FOREST, SQUALL and CITY. Lumenopolis retains the real original heightfield, buildings, protected road lanes and collision; it is not a volumetric cave.

## Controls

| Contact starts in | Action | On deliberate release |
|---|---|---|
| Landscape left/right of centre | Proportional steering | Retain heading |
| Bottom strip | Reverse left, stop centre, forward right | Retain signed throttle |
| Right VIEW strip | Forest 8–15° downward perspective pitch; other scenes' horizon framing | Retain view |
| Top-left STOP | Stop immediately | Remain stopped |
| Top-right MENU | Open settings and stop motion | Settings own following contacts |

A contact retains its original owner across zones. Lift before changing controls. The resistive panel uses one contact. Focus loss, cancellation, lost capture and menu/scene changes stop motion; intentional release retains cruise.

Keyboard: hold Left/Right to steer, Up forward, Down reverse, Space STOP, H MENU, 1–4 landscape. Opposing keys stay neutral; releasing one restores the other. F1 shows native help; F11 toggles fullscreen.

MENU retains speed 25–200%, turn rate about 16–194°/s, sensitivity 50–200%, 008-style legacy mode, forest-view reset, TREES REF/FIX and overlay hiding. STOP and MENU remain accessible. Settings are session-local; there are no new NVS writes.

## Changes and evidence

**Fine steering:** 011 truncates fractional angular steps each tick. At minimum turn rate and sensitivity, a valid contact outside the deliberate dead zone can request turning yet never move heading. 012 carries the bounded remainder and clears it on release/cancel/zero/reversal. No bob, forced roll, auto-recentering or new input mode is added. See CONTROL-REFINEMENT.md.

**Forest:** a 4,224-byte immutable table replaces repeated bounded height-projection arithmetic. The retained first matched experiment found approximately 21% lower REF and 17% lower FIX host projection cost, with equal compared pixels and work. This is not an ESP32 FPS or physical responsiveness claim. The new source runs independent scalar, image and geometry oracles in hosted qualification. TREES REF remains default. See FOREST-VISIBILITY.md.

**Lumenopolis:** free movement uses the existing city geometry, eye height, protected-lane collision and axis sliding. It starts stationary at the civic junction without an autopilot pre-roll. City travel uses a fixed default horizon while turning. Its ordinary-contact qualification visits five landmarks and returns around a connected route without writing pose or geometry. See LUMENOPOLIS.md.

[Actual recorded gameplay](evidence/generated/media/index.html) is included in qualified packages. The native city route and input trace are under `evidence/generated/city` in Windows packages and in the native CI artifacts.

## Source and acceptance

`reconstruct.py` applies the complete `native-exploration-012.patch` directly to pinned donor `8a5cab55e814993361ba0aa3724746eacaa110a4`. Never stack it onto 008, 010 or 011. Package receipts bind exact repository commit/tree, patch, browser source inputs and compiled outputs.

Read BUILD-AND-FLASH.md and PHYSICAL-EVALUATION.md. No build or package script flashes, resets or erases a board. The owner's 010 physical input observation remains unresolved; the historical App counterfactual did not reproduce its reported vertical-camera behaviour.
