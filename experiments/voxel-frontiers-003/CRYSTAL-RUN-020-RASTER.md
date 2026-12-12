# Crystal Run 020 · raster alternatives

Optional modes for an A/B on the same 320×240 CYD. Boots in full-frame mode at 40 MHz. Controls at 115200 baud:

| Key | Mode | New raster samples | LCD pixels |
|---|---|---:|---:|
| O | Original 160×120, doubled in both axes | 19,200 | 76,800 |
| I | 019 alternate row pairs | 9,600 | 38,400 |
| D | 160×120 complementary noise mask | 9,600 | 76,800 |
| L | Clean 160×60, doubled horizontally and quadrupled vertically | 9,600 | 76,800 |
| N | True 320×240, same camera FOV, no upscaling | 76,800 | 76,800 |

The fixed mask chooses one column in each adjacent source-pixel pair, with complementary choices every present and a fixed row-varying pattern (no random draws, not claimed to be spectral blue noise). Paired static outputs recover the exact full frame; between moving fields retained pixels become small flecks rather than long stripes. It uses the contiguous LCD writer. L does not reuse history. N recycles an eight-row indexed strip in the existing image arena, with no new full-screen framebuffer. A full refresh fences menu, clock and mode/pose changes. The old aligned 2× expansion now performs one palette lookup per pair and preserves clipped/odd-x output.

`?` reports projection and row conversion time separately, plus LCD submit CPU time, wait and DMA ownership. The latter can overlap projection; don't add all timings as if sequential. `8` runs the three-pattern 80 MHz GRAM check and leases 80 MHz only if exact; `4` returns to 40 MHz. [Benchmark](tools/crystal_raster_bench.py) compares all five modes at a fixed H view; optional `--try-80` qualifies clock before repeating. Timings are brief stationary samples, not tear visibility or touch-to-photon. Leave moving visual comparisons to the panel.

Host checks: exact static two-field reconstruction and per-pixel moving-pose ownership, repeated rows with no history in half-height, native subpixel variation in both directions, no reread of expired strip, byte-exact output between 4- and 8-job rows, and restored full frame. In the host H view the noise/half-height modes traced roughly half the normal ray steps. Native traced roughly four times the steps; bypassing expansion does not imply higher performance.
