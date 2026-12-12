# Roofed warm/cool 009 — separate archival visual comparison

**Draft/HOLD. PHYSICAL NOT RUN for every newly built binary.**

This optional branch preserves the exact visual change from full Roofed 008 app source `738985df0dd2dbcb73e22ba2d0d1985ff9c7f600` (tree `29cac65e708a6e7ce023f02482317ab1066135f0`) to warm/cool 009 app source `7c60facb13d1e231f5d9c6dae0314ba02574874e` (tree `674923b134238fd92a7559b88b1d6932c645901c`). Its immutable PR base is `reference/roofed008-738985df-selective001`.

## Why this is a separate visual branch

The selective 008 performance PR starts from frozen Frontiers #6, preserving its grid look, BOOT pause, HUD and 40 MHz defaults. Full historical 008 also contains Gouraud shading, cached corner light, optional first-hit masks and lamp pools, a distinct BOOT/HUD handler, and experimental clock probes. Warm/cool009 depends on that shading/palette infrastructure. Stacking this exact visual patch directly on the selective performance branch would silently import those other features.

This branch therefore stays on the preserved full 008 source. It is not a candidate for direct merge into the selective infrastructure branch or main. Source-only changes already present at `7c60` are retained exactly; this branch adds only archival CI and these handoff notes. No art or scene was redrawn.

## Exact-source execution and result meaning

The archival workflow checks out frozen app source `7c60` for both native witnesses and firmware. Its driver uses the separately pinned packaging implementation at `7a4d12e25ad0ae69c8a3fd561ce88c4e4381ff43`. Artifact names carry the archival PR head, while each inner receipt records the actual app source and tree. This explicit join prevents synthetic merge or wrapper commits from being mislabeled as compiled source.

The isolated build is `cyd-cavern-research`, PlatformIO 6.1.18 and the exact versions in `7c60`'s `platformio.ini`: classic 240 MHz ESP32, no PSRAM, 4 MB device flash,320×240 RGB565 panel,160×120 internal image and 40 MHz boot reference. The app's actual partition size and ELF/resources are read back before packaging. Native accent/strip/adapter witnesses are software only; no emulator or CPU time is called CYD FPS.

## Historical physical evidence

[The original COM9 report at `8e86052`](https://github.com/techrote/CYD-WANDERER/blob/8e860525651792c26ad19507954519c7d17e31ed/experiments/voxel-frontiers-003/docs/roofed-atlas-perf/COM9-ACCENT-009.md) binds original app SHA-256 `3377f7d67a330c42de64e291b9d3a80671c8cbba617ada875052847ba0261928` (475,536 bytes) to7c60. It records exact readback, an owner lamp sighting, and continued difficulty reading featureless blue walls. The camera moved during the enabled window, so there is no matched-pose009 on/off FPS result. A newly rebuilt source-identical app still needs its own binary receipt and **PHYSICAL NOT RUN** status.

The exact historical 008 app reference is SHA-256 `16f2a36939fa7c669ee458fac7d0dc81d86fd1a6ac458079d279bb425ec3cd3f` (474,480 bytes). Its12.47 FPS fixed-pose Gouraud anchor is not whole-route acceptance and does not establish this branch's new binary performance.

## Future authorized #9/#10 comparison

Verify candidate package and actual board/partition identity, retain the pre-test app and overwritten-span hashes, and use app-only rollback without erasing NVS.009 boots with the warm/cool option off. On this historical image, `l` selects Gouraud and `w` toggles warm/cool; `v` and `b` select joined and banded projection. Match the intended option bits, 40 MHz, fixed camera/seed, and HUD state before comparison. Keep the 80 MHz probe unused for this 40 MHz test.

Compare camp, close blue wall, grazing, long view, ladder, room restore and moving turns. Record sparse completed-frame intervals, optical seams/shimmer, navigation cues, real touch continuity, unwanted heading/throttle changes, STOP/INSPECT/menu ownership and save restoration. Require no extra rays or altered journal/state for a lighting toggle. Seek 12 FPS with 10 FPS ambitious-route floor, retaining failures as active research rather than deleting the track. Recheck with serial monitoring closed if a recurrent hitch appears.

The original control behavior belongs to this preserved historical branch. Issue #10 edge-look controls are a future separate experiment and are not added here. On any regression, restore the exact pre-test bytes and verify their readback; do not substitute a similar-named rebuild.

## Admission condition

Review the selective infrastructure PR first. Keep this archive on HOLD until a future reviewer explicitly accepts its full 008 shader/control prerequisites or separately extracts a qualified opt-in visual target. Neither the original lamp sighting nor a successful software build supplies that decision.

## Retained historical harness failure and separate repair

Run 48900557152 built and packaged the exact frozen 009 firmware successfully, and its native visual/strip witnesses passed, but the original board-adapter test did not compile: the retained Lovyan peripheral double lacked `setClock`, `waitDMA`, and `readRect` declarations used by historical clock probes. Failed artifact 16584020368 is preserved with SHA-256 `1b209749f61a9167b43cbe556a5fbb8a5dfd33b182dde340f129a73f4a83e06e`.

The archival branch now supplies a separate mock overlay and driver, with their own commit and hashes in the receipt. Frozen app source and original tests remain unchanged. The three unmodeled APIs abort if invoked; this permits testing the ordinary adapter path without pretending to emulate panel GRAM, physical clock qualification or DMA timing. A repaired-harness PASS is explicitly distinct from the failed untouched historical harness. The actual firmware continues to build from exact source `7c60facb`, independent of the overlay.

### Archive workflow follow-up

Run `48902095386` rebuilt the unchanged frozen 009 firmware successfully. Its native job stopped before adapter compilation because the wrapper still used the pre-split checkout working directory. The follow-up changes that one step to invoke the separately bound mock-only harness against `source`; it does not alter historical application, asset, save, or test sources. This infrastructure failure remains adverse evidence rather than a firmware failure or physical result.
