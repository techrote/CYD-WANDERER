# Matched host checks

Compile [host.cpp](host.cpp) with the -D flags from the PlatformIO viewport-lab target against `cavern/cavern.cpp`, `vendor/visions/src/pipeline.cpp` and `vendor/visions/src/byte_order.cpp`. Standard C++17, `-O2`, assertions enabled, check source's experiment directory as working directory/include root, plus `vendor/visions/include`. Tested exact firmware source `dd9f13614e00ec68b15eb2ee51a1b50c7516fe66`. The host exercises the projection/display pipeline, not actual SPI, concurrent ESP32 tasks or touch.

```text
height=180 rays=43200 steps=390887 steps_per_ray=9.0483
height=160 rays=38400 steps=354529 steps_per_ray=9.2325
height=120 rays=28800 steps=280708 steps_per_ray=9.7468
9 exact complementary field pairs, 9 fixed-resolution frames with exact replica blocks, and pixel-exact shared native FOV crop.
```

Reducing height at fixed focal length crops cheaper rows at this stationary pose. Against 180, 160 traces 11.1% fewer rays but only 9.3% fewer grid steps; 120 traces 33.3% fewer rays but only 28.2% fewer steps. The common viewport region remains pixel-exact. This makes aspect/workload a plausible contributor across builds, but does not establish the cause of the older two-board 4.99 vs 4.88 FPS comparison. Field 2 output exactly partitions the native reference at fixed camera, with 60 windows and half the LCD pixels per field. Turning perception and throughput are unmeasured; do not recommend it over Adaptive on this evidence alone.
