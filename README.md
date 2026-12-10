# CYD WANDERER

**Current experimental successor:** [WANDERER 011 native exploration](wanderer-011/README.md) adds independent steering, signed variable throttle, stationary observation, camera control, configuration, and a portable evaluator running the actual C++ engine. **Draft / HOLD: physical touchscreen acceptance remains NOT-RUN.** The immutable 008 release remains the known-good physical turning reference; 010 remains the camera reference.

The material below records earlier prototypes. Historical COM assignments and upload commands are not present device identification or authorization to alter hardware. See the 011 physical evaluation guide before any separately authorized hardware session.

**Earlier work:** [stock COM14 baseline](docs/stock-baseline-com14.md) and [Wanderer 004](wanderer-004/README.md), which adds three-zone movement and in-scene transfers, with BOOT to open the stock controls. Hardware qualification of 004 is pending.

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

