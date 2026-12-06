# Crystal Direct: use the original scene

The owner selected [atlas #090 Crystal Floodlands](https://github.com/techrote/CYD-VISI0NS/blob/8a5cab55e814993361ba0aa3724746eacaa110a4/docs/fx-atlas/families/foundation-96.md). This candidate supersedes the miniature re-creation for further testing. Treat the VISI0NS exemplars as working implementations, not as art reference: preserve their scene code, palette, data representation, and proven LCD transport. Pin and use original renderers, not baked thumbnails or rewritten approximations.

## Reproduce

From a separate checkout of [CYD-VISI0NS at 8a5cab55](https://github.com/techrote/CYD-VISI0NS/tree/8a5cab55e814993361ba0aa3724746eacaa110a4):

1. Apply [crystal-direct.patch](crystal-direct.patch) with `git apply /path/to/crystal-direct.patch`.
2. Build with `pio run -e cyd-wanderer-crystal`. The stock `cyd` environment retains its ordinary startup.
3. Flash only the designated CYD-WANDERER test device. On the original rig that is COM14; COM13 is the stock comparison. This board needed manual BOOT and an esptool no-reset upload the first time.

The patch uses Renaissance preset 0, Tidal palette 2, default seed, and the pose after 240 unmodified stock camera updates. It preserves Wrapped 128×128 height/material data, the actual renderer, and original board/SPI/LovyanGFX arrangement with host-endian RGB565 conversion and alternating DMA strips. It adds one-ray picking and bounds the stock camera movement to a tap-selected segment. Sky taps and drags do not place a destination. Navigation in this build is a guided glide along the original waterway. It does not currently implement free shore walking, travelling to other scenes, or journaling.

## Evidence

Host opening compared with both the stock renderer and the published RGB thumbnail: **0 different pixels out of 76,800**, decoded RGB SHA-256 `ae616301d953006533c747633412c5e8be600829848cce377245a4a311089456`. An accepted river pick (122,184) advanced on the original path and stopped; a sky pick did not start motion. The standalone prototype's 13 fps measurement is not a benchmark of this version. The display, touch calibration, visual colour correctness and throughput require COM14 validation; 32.47 fps is not a claim about Crystal Direct.
