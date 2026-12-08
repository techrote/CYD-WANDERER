# Riverless forest / WANDERER 010

Flashed and hash-verified on COM14 only. COM13 retains its archived 008 steering build; COM9 remains unchanged. COM14 was left running FX #64, preset 1, travel active, HUD off. Reboot still follows WANDERER's unchanged default scene; #64 can be selected again using the stock WANDERER FX command.

## Camera and terrain

- Travel on #64 uses a 7.5-world-cell eye, versus 4 in 008, and a 12/256-cell stride per 60 Hz tick, versus 24/256. The default view has a true 14-degree downward rotation, not just a lower horizon setting.
- Stock geometry projection uses a wider intermediate lens, followed by a shared inverse perspective transform for ground and billboards. The transform uses precomputed per-row source mapping and reuses the existing frame buffer. Tree positions subtract the actual steered camera X and Y, not the old preset centreline. Foreground trees can occlude the sky, whose underlying colour is uniform across X per row.
- Terrain heights, tree placements, and non-water materials are preserved. In the steered forest only, 429 existing water cells use the original dry ground material, retaining the terrain depression. Stock flythrough still uses its stock water and palette. Explicit horizon overrides retain the original manual framing path rather than imposing the default pitch effect.
- Native comparisons matched 008 for twelve stock preset checkpoints. Native steering verified half travel speed and held heading after release. The preview juxtaposes 008 (left) and 010 (right); the rows are entry and after a turn.

## Device evidence

- COM14 completed-display FPS in moving windows: 23.58–24.08; raw status in COM14-live.json. Physical touchscreen latency was not measured: steering was exercised via the serial diagnostic that uses the app's normal input handler.
- No reported dropped simulation steps or touch inputs in the principal windows. Both tested heading changes persisted after release. A separate ready check left #64 in forward travel.
- Build: clean VISI0NS base 8a5cab55e814993361ba0aa3724746eacaa110a4 plus forest-010.patch; PlatformIO environment cyd-wanderer. The patch was checked against the clean base. Firmware is 702,800 bytes; SHA-256 c242db83c051a0b2ce2019d13eb44781a09481814882e667305b0304dbb1c63f. COM14 app-only write at 0x10000. No bootloader, partition-table or NVS write.
