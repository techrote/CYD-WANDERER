# Fullscreen Roofed Atlas: settle bridge

Standalone Draft/HOLD image. Same world, controls, 240×320 fullscreen orientation, 80 MHz display lane and fixed tiers. In Auto 3 Tier, turning drops to one-third immediately; a short turn lease prevents flutter. Motion settles in half resolution before restoring native. After each movement burst, the renderer must actually finish a stationary half-res frame; elapsed time alone is not enough. The native rendering path yields to new touch after a safely drained LCD strip without adding a full-frame buffer. This is not an optical-performance or fixed touch latency claim.

The compile-time test covers idle, straight movement, immediate turn priority, short post-turn dwell, input lease, clock rollover and a simulated 799 ms gap where the bridge must not be skipped. The source-matched app was built successfully. Physical testing is tracked separately.

Comparison: [unmodified fullscreen tiers](https://github.com/techrote/CYD-WANDERER/tree/63b36e381f237b6a2c0a2c9363f9e7bbe1aaa6f3/experiments/roofed-portrait-240x200/fullscreen-tritier-001) and [settle-002 timer-only adverse result](https://github.com/techrote/CYD-WANDERER/tree/48b0230926e065754b705c88bc0b7b86bd61cb0d/experiments/roofed-portrait-240x200/fullscreen-settle-002).
