# Crystal Run 022 · COM9 physical sample

Exact app-only readback SHA-256 `009aedac58fc082bc13806308b11c03149073fbabcee97f9bc25fc177307a907`; protected pre-app regions unchanged, 021 rollback preserved. Source 5d6e8aa45324e5ae651f0074e416f2996dfed0f0.

Same H pose, 64 range, hybrid shapes, 40 MHz, HUD on. Short stationary successive windows:

| Mode | Presents/s | Ray steps | Projection | Conversion |
|---|---:|---:|---:|---:|
| Plain half-height | 10.28 | 158,364 | 58.9 ms | 2.9 ms |
| Half-height + selective edge rays | 6.62 | 188,998 | 115.4 ms | 5.0 ms |
| Portrait 120×60 source, 240×240 viewport | 8.80 | 126,451 | 58.5 ms | 28.9 ms |

Plain/edge repeated twice in ABBA order; portrait sampled once. Edge refinement traced 1,716 extra rays and had zero new input drops in these windows. Ray steps rose ~19% but total cost was disproportionate; spatial edge scanning, single-core refinement, and per-strip overhead are candidates for a controlled breakdown. Portrait is a map/layout test, **not** strict 240×240 native projection; its rotated UI composition adds conversion overhead. No moving FPS, touch-to-photon or optical claims. Left COM9 at spawn with T selected, serial closed.
