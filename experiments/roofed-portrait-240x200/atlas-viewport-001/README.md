# Roofed Atlas · viewport lab 001

Draft candidate, exact clean source [dd9f1361](https://github.com/techrote/CYD-WANDERER/commit/dd9f13614e00ec68b15eb2ee51a1b50c7516fe66). [Compiled application](firmware.bin), [build identity](build.json). This artifact is the ESP32 app image only, intended for the established classic-CYD `0x10000` app slot after checking the board/partition map; it is not a complete flash image.

The paused menu's bottom left cycles modes, right cycles output height 180 → 160 → 120. Native, Adaptive, Corners, Field 1, Field 4, Field 2, Fixed Half, Fixed Third and Fixed Quarter at each height. Fixed modes use actual 2×, 3× or 4× nearest-neighbour replication on both axes, rather than interlacing. A last narrow block is clamped and sampled at its own center. Field 2 alternates pairs of portrait columns; if pair and combing compare favorably during play, its window count should fall from Field 1's 120 to 60. Field 4 remains for comparison with 30 windows. All fields retain the complementary pixels from an earlier pose. Adaptive fixed spatial fallback retains coherent frames with no leftover columns.

All three native viewports preserve the 220-pixel focal length: reducing height reduces vertical FOV and ray count together, keeping the common centered rays and horizontal FOV. A changed average steps-per-ray would show the importance of what was cropped. Fixed and adaptive comparisons should report completed present rate, projection, panel transfer, ray counts and steps; field cadence is not per-pixel refresh. Benchmarks against a different renderer or board are not aspect-ratio controls.

Earlier owner evaluation: Field 1 reads as a deliberate effect in linear motion but becomes strongly temporal while turning; Field 4 is distractingly blocky; Adaptive was acceptable. Field 2 needs an actual moving panel evaluation. No physical FPS is established for this binary by its compile or .bin. The COM14 240×180 build was left unchanged. On first attempt COM13 remained in normal boot; no write began on that attempt.

[Host regression and ray-work comparison](HOST.md). These are not ESP32 frame timings.
