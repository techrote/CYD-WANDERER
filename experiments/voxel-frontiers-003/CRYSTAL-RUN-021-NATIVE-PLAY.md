# Crystal Run 021 · native play

020's native 320×240 stationary pass overflowed the resistive touch queue and triggered a safety pause. Every repeated released sample was queued even when nothing changed. 021 suppresses only redundant samples in native-requested modes, never press, changed positions, release or first invalid input. The genuine overflow/cancel fence remains.

- **N** still means true 320×240 every frame and no upscale. It is the strict quality/control mode, not the recommendation for fast motion. A genuinely overloaded input queue is still a safety reason to pause.
- **P** keeps the native image at rest but changes to the clean 160×60 path during touch or motion. If a press arrives during an expensive stationary frame, the optional presenter stops at the next drained strip, permits dispatch, and paints a new complete frame at the lighter resolution. No retained pixels/combing in that motion path. Once released and stopped, it returns to full 320×240 after a brief idle hold. No change to the map or motion dynamics.
- Other raster keys and the diagnostic 80 MHz lease remain available. No new framebuffer. `?` reports the actual presented raster, adaptive state, early native exits and coalesced sample count. No claim of full-native motion FPS or touch-to-photon until measured separately.

Host fixtures cover press/release/invalid order, duplicate idle and held samples, wraparound timer logic, a partially presented native frame that releases DMA and restores a fresh frame, actual steering through Session and STOP, and the 020 raster controls.
