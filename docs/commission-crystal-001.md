# Crystal Floodlands 001: COM14 commissioning

2026-12-06. Firmware source [b44c04d](https://github.com/techrote/CYD-WANDERER/commit/b44c04d4edd889b48b024dc8dd19e27d83f281bc). PlatformIO statically accounted for 377,321 bytes of application flash and 24,892 bytes of static RAM. Flashed firmware file: 377,680 bytes; SHA-256 `95d9548da0871ac9dea0f89c672e6f2b528bb01de906cbbe56c9287128e38c7e`.

- The automatic bootloader reset reported wrong boot mode 0x13 and wrote nothing. Manual BOOT then RESET followed by esptool `--before no_reset` worked on the ESP32-D0WD-V3. Esptool verified all four written regions and reset into the prototype. The COM13 VISI0NS reference was untouched.
- Windows desktop self-test and four renderer views passed before the flash. The board printed `selftest=PASS touch=1`.
- Serial tap test: water (290,115) rejected, overlook (-1.68,7.19) and grove (-3.21,14.38) arrived, posts triggered generation 1, and the matching posts on the other shore triggered generation 2. The frame count continued from 10 through 156 to 281 and the switch count advanced 0→1→2 without rebooting. Final state: first shore, four arrivals, stopped.
- Mean reported renderer + LCD submission time 75.3 ms, maximum 80.9 ms; roughly 13 frames/s. Not a full frame-pacing capture. A human touch calibration/drag check and visual inspection of the physical display remain unverified. The serial test uses projected screen points and the real movement/transition code but does not inject touch-controller samples.
