# 011 — world-anchored wall texture trial

This is relief on the wall surface, not a circular light pool or a screen-space overlay. Blue rock gets bedding, seams and sparse fractures. Horizontal faces get a separate staggered seam pattern. Stronger bands remain visible farther away; fine marks fade sooner to limit shimmer. The first-hit world coordinate drives the texture. Gouraud lighting, geometry, collision, touch, and the save format stay intact.

- Start with the regular Roofed Atlas build and its Gouraud path. Send serial `y` to toggle strata independently, then close the serial session for normal play. Default is off. The A/B below shows the same close blue wall at the same pose, off (left) and on (right).
- A 2 KiB read-only signed LUT stores wall relief. No extra rays. Lighting and the existing display path are reused.
- Host: 127 moving-route A/B poses; banded vs full rendering match exactly with the texture on; switching it off restores the baseline; save bytes, state and total ray steps are unchanged. Independent ray checks confirmed 21,308 marker samples unchanged. The example changed 17,286 native RGB565 pixels independently identified as blue wall. This is not a hardware FPS or navigation acceptance result.
- Device check: freeze a near-wall pose and capture matched off/on frames and frame times; repeat at a grazing angle and during a turn; close the serial logger for movement feel. Check whether the bands give useful motion cues, not just whether pixels changed.

![Same blue wall, off and on](strata-011-ab.png)

## Perspective reference

James F. Blinn, *Hyperbolic Interpolation* (1992), DOI 10.1109/MCG.1992.10028, explains perspective-correct interpolation of texture coordinates for polygon scan conversion. This trial does not need to interpolate UVs between screen samples: actual first-hit world positions already provide the face coordinates. Retain the paper as the reference for a separate same-face span or polygon-tiling experiment. There, interpolate `u/w`, `v/w`, and `1/w`, and compare the reconstructed UVs with the existing ray hits before benchmarking. Do not interpolate across occlusion or face changes.
