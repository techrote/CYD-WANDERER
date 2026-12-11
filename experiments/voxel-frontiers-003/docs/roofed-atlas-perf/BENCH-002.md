# Roofed Atlas grid/flat lighting: bench package 002

**Ready for an authorized hardware comparison, not physically qualified.**
No firmware was flashed. COM13 is the original measured reference and should
not be overwritten for this comparison.

[Bench ZIP](CYD-Roofed-Atlas-flat-AB-175fc307-bench.zip) · 512,593 bytes
· SHA-256 f2cd1d810501d2cf0abfda4cd21860cfec319fa3c09b9e603cb55f795f7f8929.
[Machine-readable manifest](bench-report.json).

Exact firmware source 175fc307f129c066dd4a750c3d0d962f9d500a89, tree
f9843525740f045af96e783a11e45d6c58b82d8a, clean Git checkout.
PlatformIO 6.1.19 / espressif32 7.1.3 / Xtensa GCC 8.4.0; LovyanGFX
1.2.32 and pinned XPT2046 d57f64c. Build: within
experiments/voxel-frontiers-003, run pio run -e cyd-cavern-research.
esptool 4.11.0 accepted the ESP32 image checksum and validation hash.
Candidate app: 420,464 bytes, SHA-256
b308d932844d13fbcc5d0e54d51b10016a8f1ecd689e16e1e51c79b8d07e2ddf.
Reference app SHA-256
e7f4e6df96a0ac38f7eca2eb54ac7b971c34901a4b2a8f88b863c1ee07be6638,
from the authenticated original action artifact; its unmodified application
is included for rollback. Candidate/reference bootloader, partition table,
and boot_app0 bytes match exactly. App0 capacity is 1,310,720 bytes.
Confirm boot selection, actual on-board layout, and restorable progress
before any app-only operation on a designated test board. No erase needed
for the same layout; do not use these checks to infer another board's layout.

## Bench sequence

1. Preserve COM13 as the control. On a separately authorized classic CYD on
   the devrig, verify source fingerprint and boot layout, then confirm the
   current reference app or its exact rollback. If the board is already in
   another primary evaluation, leave it untouched until that checkpoint ends.
2. Boot the candidate in its default grid mode with default projection
   service; confirm the same row-worker setting throughout. At camp,
   long-view, near-wall and a ladder, stand still and compare a series
   of same-pose 20-second grid / flat / flat / grid windows. Serial g
   changes shading only; ? reads status. Discard the switch frame and
   accept classification only from flat_shading_last_present.
3. Observe actual LCD frame intervals with sample count and wall-window
   frame deltas. Separately report projection_us minus projection_service_us,
   presentation time, 60 Hz simulation ticks and dropped due ticks, input
   drops and maximum touch gaps. Do not estimate FPS from host ratios or
   from simulation ticks. Test a matched real-touch route and check ladder
   cues, press/drag response and visible backing. The current grid controls
   and visual setting remain available. Restore experiment setting or firmware
   as agreed, and confirm the restored source and saved position.
4. Ambitious floor 10 FPS, target 12. If flat doesn't reach the floor, retain
   the measured result and pursue exact-image parallel projection. The HUD
   preference merits its own A/B; this build does not alter controls or HUD.

No physical operation, measured CYD speedup or release promotion is asserted.
