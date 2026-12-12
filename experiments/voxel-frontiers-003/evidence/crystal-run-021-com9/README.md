# Crystal Run 021 · COM9 stationary and handoff evidence

The app at `0x10000` matched the released candidate byte-for-byte; pre-app ranges and exact 020 rollback were preserved. Source d6dc50d03179ef6defe08384708903c389ac59b4; app SHA-256 `aa4384d13dbe69141e794b726361f87582ce0a4a1742a0597b8784d2999504cc`.

Fixed H camera, 64 cells, hybrid geometry, 40 MHz panel, HUD on, no touch. Each row is a single short window.

| Mode | Presents/s | Sampled pixels | Projection ms | Conversion ms | Touch drops |
|---|---:|---:|---:|---:|---:|
| Full 160×120 | 5.792 | 19,200 | 136.6 | 3.7 | 0 |
| Strict native | 1.749 | 76,800 | 524.3 | 5.2 | 0 |
| Adaptive at rest (native) | 1.722 | 76,800 | 528.8 | 5.2 | 0 |
| Clean half-height | 9.045 | 9,600 | 70.6 | 3.7 | 0 |

Native coalesced 301 redundant acquisitions during its 3.43-second window; adaptive idle coalesced 250 in 2.90 s. Native exceeds the simulation catch-up cap and dropped 134 and 114 ticks in the two native samples. The half-height control exposed different actual workload than the 020 short run; not a stable cross-build comparison. This establishes stationary native no longer pauses from duplicate reports, not full-native playability. Host fixture exercised finger pressure transitions and abort/drain/fresh frame; physical drag and optical handoff are owner checks, not yet measured. Left COM9 at spawn in adaptive P with cruise 12 selectable and serial closed.
