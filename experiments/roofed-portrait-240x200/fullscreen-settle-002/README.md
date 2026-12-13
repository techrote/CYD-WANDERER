# Fullscreen Atlas settle 002 (superseded candidate)

COM13 app-only write verified at `0x10000`; non-app regions unchanged. App SHA-256 `cd83c8cf8316eef7c0b423c503faedc2c4bba7683c59938d321d4a0ce5f13e6e`, verified device MD5 `8c7e3cd28687bcba3c4ef7355d9de677`. COM14 was not accessed and remains the fullscreen Auto 3 Tier base for comparison.

Initial implementation holds one-third for 85 ms after a turn and half for 200 ms after motion. New touch edges interrupt an ongoing native frame at a safe strip boundary. Camera, controls, HUD and assets unchanged.

Adverse observation: full serial status replies can starve the frame loop. Under this artificial gap one attempted straight stop showed frame 207 (19,200 samples, 99 ms preceding interval) followed directly by 208 (76,800 samples, 851.259 ms interval, including serial-induced delay). Identical pose and zero reported touch queue drops. This is not a measurement of ordinary gameplay hitch severity. The purely time-based policy allowed the bridge to expire without a completed half-res frame. Candidate 003 makes the half-res bridge mandatory and adds compact telemetry so the probe itself does not consume the settle window. On-panel perception remains for owner verification.
