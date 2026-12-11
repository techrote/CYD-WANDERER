# COM9 — coherent scanlines 013: do not promote this path
2026-12-11 23:34 UTC. Exact diagnostic source [bd4532a0](https://github.com/techrote/CYD-WANDERER/commit/bd4532a020dd6e1c2c4a4a718a95a5d07cba3e1b), tree `89c2b8f76128e3b5e5c2dbd0478a1ef19177ff28`. Diagnostic application flashed/read back exactly, 011 retained, bootstrap/partition table/selector/NVS untouched by the flash. No other boards changed.

Same stationary restored pose (21.5, 1, 11.5), 132,606 DDA step-equivalents, same original 011 texture, dual-core cached Gouraud and banded 4-row jobs, 40 MHz SPI. Two sparse windows per mode.

| Mode | Presented FPS | Projection (ms) | Certified pixels |
|---|---|---|---|
| Scanline off | 11.381, 11.378 | 68.497, 68.491 | 0 |
| Scanline on | 10.859, 10.859 | 72.516, 73.445 | 1,464/19,200 |
  
Approximately +4–5 ms projection and -4.6% presented FPS; 7.625% coverage at this pose versus the much broader host route population's 32.27%. No input drops were reported in these stationary windows; that is not movement latency qualification. The original 011 bench achieved ~11.91 FPS with the texture at this pose in a separate session, so even 013-off may have overhead; investigate the disabled-path instruction layout before moving it into baseline. The next narrower test would pull selection outside the row's pixel loop and cheaply reject unpromising spans before certificate setup, then test both near-wall and oblique motion on the board.

Left the 013 diagnostic live with reworked textures **on**, scanlines **off**, serial closed. That art is not the same mode as the ABBA above. Separate opt-in texture + scanlines boot image was compiled and packaged only, **not flashed**; app SHA-256 `c9a6cec5d3742a6187cb9b14f5d63cc39865c65a5fe3091f388e2af0cbfde1f2`. [Preview and operator controls](SCANLINE-013.md). No release or merge.

```text
{
  "port": "COM9",
  "mode": "no_reset",
  "address": 65536,
  "app_bytes": 482192,
  "app_sha256": "61fdd0ed4ff762e34b96b5dca98fc15555038daff38302a3507b2754f8e8b78d",
  "rollback_sha256": "a78edd6844799d052617448716b0f200b7bc66aa2ed9e312033ab63e4d78c63e",
  "saved_span_bytes": 482192,
  "unchanged_below_app": true,
  "exact_readback": true
}
{
  "samples": [
    {
      "window": "off-a",
      "pose": [
        21.5,
        1.0,
        11.5,
        1.5708,
        0.0,
        0.0,
        132606
      ],
      "matched": true,
      "frames": 25,
      "seconds": 2.1966,
      "fps": 11.381,
      "projection_us": 68497,
      "dma_wait_us": 1263,
      "drops": 0,
      "scan_pixels": 0
    },
    {
      "window": "on-a",
      "pose": [
        21.5,
        1.0,
        11.5,
        1.5708,
        0.0,
        0.0,
        132606
      ],
      "matched": true,
      "frames": 24,
      "seconds": 2.2102,
      "fps": 10.859,
      "projection_us": 72516,
      "dma_wait_us": 1249,
      "drops": 0,
      "scan_pixels": 1464
    },
    {
      "window": "on-b",
      "pose": [
        21.5,
        1.0,
        11.5,
        1.5708,
        0.0,
        0.0,
        132606
      ],
      "matched": true,
      "frames": 24,
      "seconds": 2.2102,
      "fps": 10.859,
      "projection_us": 73445,
      "dma_wait_us": 1251,
      "drops": 0,
      "scan_pixels": 1464
    },
    {
      "window": "off-b",
      "pose": [
        21.5,
        1.0,
        11.5,
        1.5708,
        0.0,
        0.0,
        132606
      ],
      "matched": true,
      "frames": 25,
      "seconds": 2.1972,
      "fps": 11.378,
      "projection_us": 68491,
      "dma_wait_us": 1271,
      "drops": 0,
      "scan_pixels": 0
    }
  ],
  "audition": 32,
  "valid": true
}
```
