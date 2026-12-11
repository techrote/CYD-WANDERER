# Roofed Atlas 012 — perspective-correct coherent spans

Separate research implementation; no change to the renderer, default build, device state or touch. It builds against 011, which supplies the independent first-hit texture. This measures whether visiting fewer occupied-cell candidates is useful, not whether the texture itself needs perspective correction.

## Implemented

A block of 4, 8, 16 or 32 horizontal samples is eligible only if:

- the two endpoint traces start at the same empty cell and have matching ray-direction signs;
- both follow the same entire boundary order to the same solid cell and entry face;
- comparisons have margin; near ties, near-zero directions, distant or ambiguous results fall back to the normal per-pixel ray.

With fixed signs, comparing two boundary times is equivalent to cross-multiplying positive denominators. The resulting inequalities are affine in the screen X coordinate: if the ordered crossing is strictly earlier at both endpoints, it is also earlier between them in exact arithmetic. Induction over the shared path gives the same first occupied cell. The implemented margin is conservative empirically, not a formal proof of all floating-point behavior.

Once eligible, use Blinn's shared reciprocal (DOI 10.1109/MCG.1992.10028). For each sample interpolate u/w, v/w, 1/w. Recover both world coordinates with one reciprocal. Do not interpolate between faces, across silhouettes, or through an occluder.

## Initial reproducible host result

127 route poses, 2,438,400 reference rays per block size. All certified hits matched reference first cell, entered face, material and step count. Block 8 certified 1,120,192 samples; it replaced **840,144 / 2,438,400 (34.455%)** interior DDA walks. No mismatch in the 011 1/8-cell texture quantization with block 8. Block 4 had one texel mismatch and is not a pixel-equivalent candidate. Worst block-8 depth/UV difference was 0.000001907 cells. No RGB, lighting-band, or hardware equivalence claim: the finer diagnostic UV checksum differed slightly; quantized texture equality alone is insufficient.

Three alternating-order host runs on 32 sampled route poses timed ray+UV only. Public DDA 46.98 / 50.69 / 48.82 ms, gated block 8 44.13 / 45.13 / 47.01 ms (4–11% lower). This is not the production prepared-ray baseline, full frame speed, or ESP32 evidence. Endpoint verification still does work on rejected blocks; the current double-precision implementation is not intended for Xtensa deployment.

## Reproduce

From experiments/voxel-frontiers-003:

```sh
g++ -O3 -std=c++17 -Ivendor/visions/include \
  research/roofed-coherent-spans/test.cpp cavern/cavern.cpp -o /tmp/roofed-spans
/tmp/roofed-spans
```

## Next gate

Use the prepared-ray path as the real baseline. Try one traced endpoint and a float or bounded fixed-point replay of its crossing inequalities at the other endpoint, preserving the tie fallback. Compare final RGB565 against full rays on oblique walls, exact seams, ladders and restored rooms. Measure accepted/fallback work, projection time and touch gap on a diagnostic build at matched poses before considering a product variant. Keep 011 texture independently testable.
