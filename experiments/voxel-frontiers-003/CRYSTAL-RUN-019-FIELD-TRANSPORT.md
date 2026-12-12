# Crystal Run 019: interlace transport correction

COM9 booted the exact 018 app and rendered full frames (7.291 presents/s at stationary spawn, 64-cell range). The first interlace enable did not return telemetry; no 018 interlaced FPS was obtained. The application used `LovyanStreamSink` for both paths. Its contiguous GRAM contract rejects gaps and never accepts a first window at y=2. This failure is independently reproduced using the actual adapter source.

019 sends whole frames through the previous continuous writer. The field path uses the already available `LovyanSink` rectangle transport, so every field window has its own LCD address. If a field is rejected, the pipeline releases DMA, the experiment turns itself off, the next loop restores the whole frame, and `field_failures` increments. No geometry, motion, range preset, HUD control or flash-layout changes. Uppercase **I** still toggles modes; boots full-frame.

The adapter witness compiles the actual `vendor/visions/src/esp32.cpp` against a mock of the LovyanGFX and FreeRTOS boundaries. It reproduces the stream rejection and witnesses 120 correctly addressed field windows plus complete DMA ownership release. The existing 28 field-pair renderer/pipeline tests still apply. No physical 019 result until repeated on COM9. Do not use 018's failed toggle as a performance datum.

Run from this experiment directory:
```sh
g++ -O2 -std=c++17 -DARDUINO_ARCH_ESP32=1 -I. -Itests/cavern_window_mocks -Ivendor/visions/include tests/cavern_window_sink.cpp vendor/visions/src/{esp32,byte_order,pipeline}.cpp -o /tmp/field-transport && /tmp/field-transport
pio run -e cyd-cavern-crystal-run
```
