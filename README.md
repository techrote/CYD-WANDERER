# CYD WANDERER

[Download Roof Atlas 006](https://github.com/techrote/CYD-WANDERER/releases/tag/roof-atlas-orientation-006) · [Browse the Roof Atlas gallery](https://techrote.github.io/cyd-evidence/#com14) · [Compare the three runs](docs/ROOF-ATLAS-EVIDENCE.md)

## Roof Atlas · Portrait and landscape

Explore the same route in both orientations. **Auto 3 Settle** lowers the sampling cost during movement and restores detail at rest. Use **ROTATE** (`G`) to change orientation or **DEMO** (`Q`) to run the comparison. Touch, BOOT or `!` cancels the run.

**006 fixes the landscape menu after ROTATE.** The labels are larger, with the same touch boundaries. COM14 passed a cold boot and owner retest after an app-only upgrade. [Compare the menus and read the test results](https://techrote.github.io/cyd-evidence/full-images.html#rotate).

For a fresh 4 MiB ESP32-2432S028R with ILI9341, follow the [full-image guide](https://github.com/techrote/CYD-WANDERER/releases/tag/roof-atlas-orientation-006). Only the FULL-4MB file goes at zero. It replaces all existing data. The 006 full bundle was verified offline.

| COM13 route · 005 | Portrait | Landscape |
|---|---:|---:|
| Native sampling | 3.55 FPS | 3.52 FPS |
| Half resolution | 9.21 FPS | 10.64 FPS |
| Third resolution | 17.52 FPS | 18.92 FPS |

[Orientation 005 evidence](https://github.com/techrote/CYD-WANDERER/tree/5ba412931ae112f9c02be95492fcb7d65042b98b/experiments/roofed-portrait-240x200/orientation-005) covers four 70-frame passes on one classic CYD at 80 MHz LCD clock. The numbers measure firmware throughput. [Evidence PR #23](https://github.com/techrote/CYD-WANDERER/pull/23) brought the receipts into main. The [firmware tag](https://github.com/techrote/CYD-WANDERER/releases/tag/roof-atlas-orientation-005) points to the separately tested source.

**Check the layout first.** The app-only binary requires a matching bootloader and partition table. The release notes include slot sizes, backup guidance and the image hash. For the broader effects collection, see [VISI0NS](https://github.com/techrote/CYD-VISI0NS/tree/main/docs/fx-atlas/release-2026-12).

## Earlier builds

[008 · Free steering](https://github.com/techrote/CYD-WANDERER/releases/tag/wanderer-008) · [010 · Elevated forest camera with control limitation](https://github.com/techrote/CYD-WANDERER/releases/tag/wanderer-010)

**Historical baseline:** [stock COM14 baseline](docs/stock-baseline-com14.md) and [Wanderer 004](wanderer-004/README.md), which adds three-zone movement and in-scene transfers, with BOOT to open the stock controls. This checkpoint predates the later steering and Roof Atlas builds.

> **Baseline reset.** The standalone re-creation below and the [guided-travel experiment](direct-visions/README.md) are archived prototypes, not the foundation for CYD-WANDERER. The next baseline is unmodified CYD-VISI0NS, qualified on the actual CYD with original atlas scene #090 and its native display pipeline. Do not flash these experiments as the baseline.

**Crystal Floodlands**, a quiet walk on the classic ESP32-2432S028R. The prototype interprets [VISI0NS atlas #090](https://github.com/techrote/CYD-VISI0NS/blob/main/docs/fx-atlas/families/foundation-96.md) as a walkable moonlit shore, not as a port of the original heightfield scene.

- Tap dry ground ahead to walk there; the small mint brackets confirm a destination. The sea and far islands are scenic.
- Drag horizontally to look left or right. A drag never places a destination.
- Walk to the ring between the twin lit posts to cross to the lee shore. The matching landing leads back. No boot, menu, or scoring. The ring must be your destination; walking nearby does not switch.
- A short stretch approaches the left crystal grove before the path opens toward the landing.

## Build

Pinned [PlatformIO](platformio.ini), classic ESP32, 4 MB flash, no PSRAM. From the repo root:

    pio run -e cyd
    pio run -e cyd -t upload --upload-port COM14

COM14 is the dedicated prototype board on the original test rig. On another rig, verify the port first. COM13 was reserved for the untouched VISI0NS reference.

`src/walk.hpp` contains the world, convex walkable shore, camera, RGB565 strip renderer, and the two in-process scene states. Water and sky are scanline fills. Crystal and scenery sprites are depth-sorted camera-facing spans; there is no voxel volume, framebuffer, terrain raycaster, or separate texture for every view. The stock CYD pinout, LCD, touch mapping and release-latch transition pattern are adapted from the [VISI0NS ESP32 port](https://github.com/techrote/CYD-VISI0NS/tree/main/src/platform/esp32); the full VISI0NS effect catalogue and serial OTA loader are not bundled. This first prototype contains two hard-coded shore compositions, not a general external scene-file loader.

## Test

Compile `tests/preview.cpp` with C++17 and the `src` include path (for example `c++ -std=c++17 -O2 -Isrc tests/preview.cpp -o preview`). Run it in the repo root to exercise target rejection, movement containment, arrivals, both scene switches, the release latch, renderer row bounds and depth order. It writes four RGB565-derived PPM views: opening, grove, landing, and lee shore. `python tests/contactsheet.py` assembles them into one PNG.

Serial at 115200: `?` prints status; `o`, `c`, and `l` tap the projected overlook, grove and landing. `w` tries an unwalkable spot from the opening. These test the same picking and walking code, not the touch surface itself.

After a fresh boot, `powershell -ExecutionPolicy Bypass -File tests/commission.ps1 -Port COM14` runs the on-board route and out-and-back scene-switch smoke test. Do not touch the panel until it finishes.
