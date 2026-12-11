# Build, components and authorized installation

The experimental 012 application reconstructs from the pinned CYD-VISI0NS donor `8a5cab55e814993361ba0aa3724746eacaa110a4` plus the complete `native-exploration-012.patch`. It is not layered on top of 008 or 010. The GitHub repository branch preserves the historical files unchanged.

## Reconstruct and build

```sh
python wanderer-012/reconstruct.py --output engine
python -m pip install platformio==6.1.18
pio run -d engine -e cyd-wanderer
```

Those commands use the repository layout. From the root of an extracted evaluation ZIP, the reconstruction command is `python source/reconstruct.py --output engine`; subsequent build commands are the same. The complete engine patch and the browser binding/build scripts are under `source`. The evaluator and Windows native executable run directly without rebuilding or downloading anything.

For an already available donor checkout, append `--donor-repo PATH`; a separate checkout is still created. The script refuses to overwrite an existing output directory. The emitted `WANDERER-012-SOURCE.json` binds donor, complete patch and actual firmware input fingerprint. The donor worktree is intentionally marked dirty because the complete successor patch is applied.

Pinned packages: Espressif32 7.1.3; framework-arduinoespressif32 4.20017.260907+sha.dcc1105b; toolchain-xtensa-esp32 8.4.0+2021r2-patch5; tool-esptoolpy 2.41100.260830; tool-scons 4.40801.0; LovyanGFX 1.2.32; XPT2046 d57f64c8b5f2bc5b8d10d121550806eeff7b06d9. The default board is classic ESP32-D0WD-V3, 4 MB flash, no PSRAM, 240 MHz CPU and 40 MHz LCD SPI.

## Component identities

The package carries a SHA-256 inventory for every file and a separate linked-resource report. Firmware application size and flash partition capacity do not describe free runtime RAM. The application partition begins at `0x10000` and has `0x300000` bytes; the bootloader, partition table and boot-selection seed are separately listed.

The renderer retains one 101,376-byte arena and two 10,240-byte display strip allocations. Scene and App objects are additional. During scene admission, the old and replacement scene objects can briefly coexist before the shared arena is reset; the linked-resource report includes that bounded peak. The forest object contains the 2,880-byte pitch-row map and 1,598-byte visibility scratch even in TREES REF. The render worker requests 4,096 stack bytes; framework stack configuration and additional driver/RTOS overhead are reported separately. CPU sampling adds tick hooks rather than tasks. Physical free heap and stack high-water remain unrun.

The package guard requires the bootloader, partition table and `boot_app0.bin` to match the complete preserved 008 components. Fresh hosted qualification verifies the actual compiled components. A successful compile and matching components do not establish a physical boot on a new board.

## App-only evaluation on an explicitly authorized compatible board

Identify the actual board, existing partition layout and selected application slot. Preserve the known-good COM13/008 reference. Historical COM14 does not establish current identity or authorize any write. No script in this candidate opens a serial port automatically.

Only after separate owner authorization and after verifying the SHA-256 manifest, an app-only update on the matching layout is:

```sh
python -m pip install esptool==4.11.0
python -m esptool --chip esp32 --port VERIFIED_PORT write_flash 0x10000 firmware/firmware.bin
```

The package does not require erasing flash, NVS, bootloader or partitions for this compatible app-only update. `status` should identify revision 12. The current candidate starts stationary in Amber Rift; choose throttle or open MENU for Forest, Squall or City.

A separately authorized fresh-board installation must use the complete matching component set: bootloader at `0x1000`, partitions at `0x8000`, boot-selection seed at `0xe000`, application at `0x10000`. Treat this as an additional physical gate. It is not executed by the build or package workflow.

## Rollback

The immutable 008 application is 699,504 bytes, SHA-256 `819a68a756255c1c4ab1a4e156304502e97d2c0d550ceeb5119789c3afa084d6`. Its complete preservation archive is included under references. Restore that exact app at the verified matching offset only with owner authorization. Preserve any current settings or flash content the owner wants before changing the board.

The immutable 010 application is 702,800 bytes, SHA-256 `c242db83c051a0b2ce2019d13eb44781a09481814882e667305b0304dbb1c63f`. It remains a camera reference with an unresolved physical control complaint. It is not the known-good turning acceptance reference.

## Offline evaluator and native host

`browser/000PLAY.bat` opens the offline C++/WASM evaluator in the default Windows browser. Firefox is a first-class target. To rebuild its actual core, use Emscripten 3.1.74 and `python wanderer-012/browser/build.py --source engine --emxx PATH_TO_EMXX`.

From an extracted package, the corresponding command is `python source/browser/build.py --source engine --emxx PATH_TO_EMXX`; it writes the rebuilt bundle and receipt beside those source bindings. That build needs the pinned toolchain, while ordinary playback remains offline. The original packaged browser bundle stays in `browser` for exact comparison.

For the native Windows candidate, build `visions` using CMake and launch `visions.exe window --travel 0`; routes 1, 2 and 3 are Forest, Squall and City. The optional native GUI remains separate from firmware and from the browser's host-only RGBA buffer.
