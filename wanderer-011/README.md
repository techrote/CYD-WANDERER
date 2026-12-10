# WANDERER 011 — Native Exploration

Experimental / Draft / HOLD. Physical touchscreen and performance acceptance are **NOT-RUN**.

This isolated successor combines the retained 008 heading behaviour with the 010 forest camera and adds a real signed throttle, stationary observation, independently owned view input, a compact settings menu and selectable terrain-correct tree visibility. The historical 008 and 010 tags, binaries, patches and releases are unchanged.

## Try the actual game

Open [browser/index.html](browser/index.html), or run `browser/000PLAY.bat` on Windows. The single-file JavaScript bundle embeds the compiled C++/WASM core and works from an extracted folder without a server or network connection. It executes the same App, terrain, simulation and renderer as the firmware; browser timing is not ESP32 timing.

The three deliberately retained travel environments are Amber Rift, Amberbreak Forest and Low Squall. Choose them on the page or through the on-device MENU. New environments remain the scope of the separate Voxel Frontiers track; this native firmware preserves its VISI0NS-derived identity.

## Controls

| Contact begins in | Action | On release |
|---|---|---|
| Main landscape, left/right of centre | Continuous proportional turn | Keep the resulting heading |
| Bottom throttle strip | Reverse on the left, stop at centre, forward on the right | Keep the selected throttle |
| Right VIEW strip | Forest: real 8–15° downward perspective pitch. Other scenes: horizon framing | Keep the selected view |
| Top-left STOP | Stop movement immediately | Stay stationary |
| Top-right MENU | Open settings | Settings own subsequent touches |

A gesture keeps its original owner until release, including when it crosses another zone. Lift before changing from VIEW to steering. The resistive panel needs one contact only.

Settings expose nominal scene speed 25–200%, turn speed 16–194°/s, sensitivity 50–200%, an 008-style third-width steering/direction mode, exact 14° forest camera reset, a terrain-occlusion reference/correction selector and optional overlay hiding. STOP and MENU remain visible with the overlay hidden. New 011 mode starts stationary; choose a throttle to move. Settings are session-local and this firmware does not introduce NVS writes.

Keyboard: hold Left/Right to turn; Up forward, Down reverse, Space stop; H toggles settings; 1–3 choose an environment. Opposing held turn keys are neutral; releasing one restores the remaining key. A throttle change retains held steering. Focus loss, cancelled capture, menu and scene changes clear held input and stop cruise. An ordinary pointer release retains throttle.

The separate Windows native package includes its own `000PLAY.bat`, entering Forest directly without a browser. Its dedicated travel witness drives the real Win32 keyboard, mouse, capture, focus and HUD event handlers and binds a GDI capture to the executable. The preserved gallery smoke remains a separate regression check.

See [CONTROLS-COMPARISON.md](CONTROLS-COMPARISON.md) for the precise differences between the historical firmware and selectable control modes. In 008 LEGACY mode, the modern VIEW and bottom-throttle zones become the historical three-zone steering/direction area; return to 011 CRUISE for independent pitch and continuous throttle. The [actual gameplay recording and native gallery](evidence/media/index.html) show the implementation through ordinary controls.

## Causal findings

The reconstructed 008 and 010 `course.h`, `app.h`, `app.cpp` and production `board.h` are byte-identical. A 010-specific physical root cause therefore cannot be asserted from those files. Neither version implements continuously adjustable speed. The open HUD consumes generic parameter drags, making HUD ownership a demonstrable plausible explanation for the reported vertical-only interaction, but not a physical diagnosis.

011 also corrects two independently witnessed lifecycle defects: cancellation previously left course steering active, and unconditional rearming after a genuine release-triggered menu transition could swallow the immediately following contact. Native and browser qualification found and corrected a separate keyboard ownership problem and secondary-pointer interception. See [CAUSAL-ANALYSIS.md](CAUSAL-ANALYSIS.md).

## Camera and renderer

The default forest retains the 7.5-cell eye, 12/256-cell nominal 60 Hz stride, true 14° downward transform, actual steered billboard positions and terrain-preserving dry-water conversion. View changes do not move the player or rebuild the terrain. The bounded 8–15° range stays inside the existing source frustum.

Forest MENU offers TREES REF (the default) and TREES FIX (terrain-correct billboard occlusion). FIX reuses terrain ray traversal and 1,598 bytes of per-sprite column visibility scratch, retaining the tree population and sprite geometry. The independent oracle and adjacent matched experiment cover 512 poses and 245,432 sprite columns with zero disagreements. FIX costs about 5–6% more host projection time in the controlled comparison; physical cost remains unmeasured, so REF is the default. The earlier 15.3% ordered-sweep result remains adverse evidence. See [FOREST-VISIBILITY.md](FOREST-VISIBILITY.md) for raw measurement methodology, the bounded optimization and the separate VIEW-input reuse improvement.

## Build and qualification

[reconstruct.py](reconstruct.py) authenticates the pinned VISI0NS donor and applies the complete [native-exploration-011.patch](native-exploration-011.patch). Do not apply it on top of 008 or 010. The new branch is a source/evaluation candidate, not a production release.

```sh
python wanderer-011/reconstruct.py --output engine
cmake -S engine -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target wanderer_011_tests wanderer_parent_review wanderer_graphics_tests visions --parallel 2
ctest --test-dir build -C Release -R wanderer --output-on-failure
python -m pip install platformio==6.1.18
pio run -d engine -e cyd-wanderer
```

The complete firmware pins are in the reconstructed `platformio.ini`: Espressif platform 7.1.3, Arduino framework 4.20017.260907+sha.dcc1105b, Xtensa 8.4.0+2021r2-patch5, LovyanGFX 1.2.32 and the exact XPT2046 commit. CPU 240 MHz, LCD SPI 40 MHz, classic ESP32, 4 MB flash, no PSRAM. Native Windows launches with `visions.exe window --travel 0`.

The on-device raw touch mapping→input queue→App→scene path is exercised by a synthetic hardware/RTOS fixture. The independent parent matrix covers 243 ordinary-HUD configurations. These witnesses do not exercise a physical panel. ASan/UBSan runs are distinct from physical acceptance; this hosted environment rejects LeakSanitizer under ptrace, and that limitation is retained.

## Hardware evaluation and delivery

Use [PHYSICAL-EVALUATION.md](PHYSICAL-EVALUATION.md) for an authorized spare-board evaluation and [BUILD-AND-FLASH.md](BUILD-AND-FLASH.md) for source, components and rollback. No device is flashed or reset by any build, test or package script. COM13/008 is the preserved reference; historical COM names do not identify a current device.

The original 010 digest in the mission text was truncated. The actual 702,800-byte historical image and live asset agree on `c242db83c051a0b2ce2019d13eb44781a09481814882e667305b0304dbb1c63f`.
