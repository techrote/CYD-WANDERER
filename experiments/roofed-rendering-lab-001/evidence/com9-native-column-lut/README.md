# Exact native landscape column coordinates

Draft/bench only. The 320-wide native landscape projection repeats exactly the same horizontal coordinate division for every row. Calculate the 320 unmodified binary32 coordinates at compile time (1,280 bytes table), and only use them for that raster. Preserve portrait, lower resolutions, geometry, hit depths and lighting. Rolling Y-mask remains enabled.

All **812 Crystal Run cases** match the previously measured rolling-mask build in first-hit stream and RGB565. Matched x86 host ABBA/BAAB: 24 poses, 384 samples, median ratio 0.95375 (4.6% faster); 3 poses slower. As a separate alternative, four-addition exact empty-prefix batching also matched 812 but returned median 1.0028, so it was not included in this firmware.

App-only test binary [native-column-lut.bin](native-column-lut.bin), 478,528 bytes, SHA-256 `dde59c1b0b14f8886c1480cf79d4d5881e4ad2fb8c0a5846764e384b09db83c8`. Built with the pinned Xtensa GCC 8.4.0 PlatformIO target `cyd-cavern-crystal-run-lab-native-column-lut`. The [build receipt](build-receipt.json) pins the source file hashes; its base + dirty state reflects the local build environment. No physical gain claimed before the COM9 test. Keep a complete app-span rollback and never write bootloader or data regions.
