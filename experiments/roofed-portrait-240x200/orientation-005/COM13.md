# COM13 balanced physical acceptance

App-only write verified by readback; protected regions unchanged. COM14 was not accessed. Same physical CYD, 80 MHz LCD, four ABBA passes: portrait, landscape, landscape, portrait. 280 completed frames and all 70 state hashes/ray counts match across passes; 276 timing rows after excluding the initial frame of each pass. No input queue drops, native aborts or collisions in the synthetic route. All 76,800 panel pixels sent in 30 strips per frame. Physical firmware throughput, not optical refresh.

| Render tier | Portrait FPS | Landscape FPS |
|---|---:|---:|
| native | 3.55 | 3.52 |
| half | 9.21 | 10.64 |
| third | 17.52 | 18.92 |
| mixed | 6.41 | 6.66 |

The measured route used identical camera states and ray counts, with different horizontal/vertical fields of view. Fixed setup and matched poses do not mean identical ray traversal. Landscape was faster during the two motion tiers on this route, while native was practically tied. Results do not establish different input latency under physical finger movement. Sequence in each pass: 0–7: 76800 rays; 8–21: 19200 rays; 22–30: 8560 rays; 31–31: 19200 rays; 32–39: 76800 rays; 40–51: 19200 rays; 52–59: 8560 rays; 60–60: 19200 rays; 61–69: 76800 rays. The route confirms half-res presentations between turning and native at rest. It does not reproduce or measure the user's original occasional hitch perceptually. The setup remains experimental.

[Physical readback](com13-orient005-flash.json) · [Raw route](com13-orient005-route.txt) · [Validated counters](com13-orient005-results.json).
