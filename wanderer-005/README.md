# Wanderer 005: touch course steering

Candidate for the COM9 test board; COM13 and COM14 remain reference boards.
Apply the complete patch to a clean CYD-VISI0NS checkout at
`8a5cab55e814993361ba0aa3724746eacaa110a4`, **not** over the 004 patch. Build
`pio run -e cyd-wanderer`. If Git for Windows changed checkout line endings,
`git apply --ignore-space-change` can apply the patch to the same pinned base.

Hold the left/right third to bend the actual course. Movement steps are projected
longitudinally and laterally from the same heading with fixed-point remainders,
rather than advancing the same X distance regardless of the turn. Release
straightens the path inside the collision-checked corridor. Centre still toggles
forward/reverse on the first touch only; BOOT still opens the existing menu.
The original renderer, display transport and scene loader are unchanged.

## Validation

- MSVC host witness passed: both stock opening frames pixel-identical, actual
  left/right course arcs, continuous motion, one-shot reverse, reciprocal scene
  exits, menu isolation and unchanged arena use.
- After 40 steps from the same origin, left/straight/right X was
  `6479 / 6504 / 6479` Q8, and Y was `17005 / 17152 / 17299` Q8.
- ESP32 `cyd-wanderer` build passed, 694,240-byte binary. SHA-256:
  `e23d484f5ec0446f3d68c292c609c1f66b5c4f049de34cdc263ef97ffc63de9f`.
- Physical touch, FPS and return journeys on the actual board are pending.
  This revision does not promote the underperforming grey scene or claim
  any FPS improvement.

## COM9 witness

The exact 005 binary above was written only to COM9's confirmed app partition and booted with ready and touch-ready telemetry. Its inherited startup banner incorrectly says stock-port-004; that is not a revision witness. See ../wanderer-006/README.md for the follow-up.
