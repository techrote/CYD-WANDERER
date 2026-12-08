# Aviator source-bound final review — 114f3f3

**Retain the expanded flight game for the Draft/HOLD evaluator.** Five new
courses, all original courses, the real landing/inspection/contour mechanics and
the corrected Basalt view have passed the scoped software witnesses on source
114f3f39f93d109f872b8f114f9944398e1503ed.

Evidence comes from the completed
[native job](https://github.com/techrote/CYD-WANDERER/actions/runs/48179900408/job/147879735178)
and [media job](https://github.com/techrote/CYD-WANDERER/actions/runs/48179900408/job/147880981354).
[The structured review](114f3f3-flight-review.json) retains exact source identity,
all film byte counts and SHA-256 values, frame/pose receipts and raw summary
figures. This review does not substitute for the parent package/download checks
or authorize hardware acceptance.

## Basalt correction and exact preservation

The actual high-survey pose previously looked into a flat height-76 exterior
curtain. The selected correction replaces only the 1,500 exterior rim cells
with deterministic two-cell terraces, and separates cool lane material from
rust faces and brighter distance fog.

| Previous actual survey view | Corrected actual survey view |
| --- | --- |
| ![8aa survey before correction](8aa1e16-basalt-survey-before.png) | ![114 survey after correction](114f3f3-basalt-survey-after.png) |

The corrected scene has a visible skyline and a readable foreground edge.
The second-contour exit remains a physically close view, with the actual
channel and stepped faces now easier to distinguish:

![Actual corrected Basalt contour exit](114f3f3-basalt-contour-exit-after.png)

The native regression reconstructs the former exterior cells in a read-only
hash calculation and recovers the old Basalt world hash 541d44cc934dfb63. This
proves that interior heights/materials were preserved. The new Basalt hash is
90b4681f18a275e7; its opening mode-frame hash is 43902901366b4784.

All seven other world hashes and opening mode-frame hashes match the preceding
source exactly, including the three original 001 courses. Neither their
palettes nor their movement was changed. The authored rim and coordinate stop
remain explicit finite-sector limits; there is no streaming or seamless-world
claim.

Selected PNG identities, calculated over the exact decoded PNG bytes fetched
from the completed job log:

| Image | Bytes | SHA-256 |
| --- | ---: | --- |
| Previous survey | 2,219 | 2462b417016d3a43fca912679e2e852629d42cb9a42bfb014e6ba18d0532c7e0 |
| Corrected survey | 2,605 | 4a8ad2938caedf463febbc9fd72e7a7ef83aa11c4950a3be59dfda1f5a4245ff |
| Corrected contour exit | 3,553 | 8619115b74d5eb14c6bed9a12eb8f07c6ce35e19df6c5e5f300f4378a8756d41 |

## Ordinary journeys and actual recording cadence

The native lane reports 352,341 core checks, 4,618 joined-parallel checks,
88,384 actual-key checks and 17,864 actual-pointer checks. The optional-spire
witness adds 24,004 checks and visits both physical spires in every new sector.
The prolonged real-controller contour witness circles for 70,000 ticks, keeps
both counters bounded, then completes and lands without a contact.

Each full film below uses a new Engine-rendered frame every two simulation
ticks. They preserve normal fixed-step duration; they are not frame duplication
or a 15-fps clip played faster. The witness also leaves a two-second completed
landing hold at each film's end.

| Actual film | Frames | Recorded fps | Fixed-step seconds including finish hold | Bytes | Contacts |
| --- | ---: | ---: | ---: | ---: | ---: |
| aviator-3-keys.mp4 | 1352 | 30 | 45.05 | 1,597,045 | 0 |
| aviator-4-keys.mp4 | 1970 | 30 | 65.65 | 2,399,124 | 0 |
| aviator-5-keys.mp4 | 2012 | 30 | 67.05 | 2,464,466 | 0 |
| aviator-6-keys.mp4 | 1982 | 30 | 66.07 | 1,969,046 | 0 |
| aviator-7-keys.mp4 | 1795 | 30 | 59.82 | 1,361,783 | 0 |
| aviator-3-pointer.mp4 | 1371 | 30 | 45.68 | 1,659,550 | 0 |

All five keyboard films and the single-contact film complete. The pointer
qualification separately completes all five new courses. These efficient
telemetry-guided paths do not estimate elapsed novice exploration time.

The 60-fps one-pixel slow-yaw probe has 720 frames, 719 consecutive changes,
no repeated-frame run and no zero-yaw simulation step. Its increments range
from 0.0002875328 to 0.0003834963 radians. The 720-frame idle probe is unchanged
throughout. Pitch remains a separate 600-frame probe. Full frame CSVs preserve
actual pose, heading, altitude, clearance and native RGB565 hashes. Repeated
frames during deliberate stopping/landing are retained in the full-journey
receipts; the counts include the complete HUD.

## Controls, landing and novice discoverability

The final navigation strip shows target altitude for high surveys and
inspection/landing, clearance/range for the contour, and real hold progress.
It leaves the heading compass visible. The inspection compass now points into
the actual five-cell three-dimensional sphere before switching to landmark
heading. The cue remains aimed at the inspection volume until the rendered craft is
inside it.

LAND/E establishes persistent hover even when it is too early to finish.
The same single contact can then descend, release and confirm. Completion still
requires the authored pad disc, clearance at most 3.25, horizontal/vertical
speed at most about 0.5 cells/s, cruise off and 45 stable ticks. A proximity
fly-through does not qualify. Takeoff removes the large central completion
banner so optional exploration remains visible.

Boundary and terrain stops now identify the recovery action for 90 ticks.
Four high-speed cardinal approaches, repeated outward climb/descent attempts,
the 89/90-tick cue expiry and a real interior-crown contact/recovery pass.
The three original courses preserve their previous status behavior.

No remaining required-route navigation blocker was found in the scoped
controller and image review. A newcomer still needs the short operator guide:
scenes begin in gentle cruise, the craft eye is three units above its touchdown
datum, and final descent benefits from small drag movements or short key taps.
Physical touch precision, LCD readability, prolonged owner comfort and unaided
novice play remain unmeasured.

## Performance and representation decisions

The production mode remains 108,624 bytes, including its one 24,576-byte
height/material field and one 76,800-byte indexed image. Native steady-core
allocation count is zero. New rim work occurs during scene generation;
the correction adds no per-pixel shader operation or resident arena.

The eight-scene phase run retains 3,456 raw samples after warm-up and rotates
quality order equally. Reference/Balanced match on all 1,216 compared frames.
Fast changes 1,197, so its lower cost is an explicit quality tradeoff.

Host prepare-plus-row times, microseconds, on Xeon 6975P-C / g++ 13.3:

| New course | Reference median | Balanced median | Balanced p95 | Balanced p99 | Fast median |
| --- | ---: | ---: | ---: | ---: | ---: |
| 3 BASALT CROWN | 299.562 | 293.887 | 349.248 | 359.919 | 238.800 |
| 4 LANTERN ARCHIPELAGO | 311.829 | 310.452 | 377.202 | 392.816 | 241.483 |
| 5 AURORA ESCARPMENT | 286.581 | 283.839 | 371.238 | 381.451 | 241.431 |
| 6 CINDER TRANSIT WORKS | 288.585 | 286.557 | 315.731 | 328.425 | 231.121 |
| 7 SUMMIT OF QUIET | 256.375 | 256.482 | 348.555 | 358.505 | 204.616 |

Balanced medians range from about 0.981 to 1.002 times Reference across all eight
scenes. Some are slower. The admitted signed-32 ray products preserve exactness;
no broad host or target speedup is claimed. Target instruction feasibility and
real board cycle timing remain different evidence categories.

The 49,296-byte compact-column prototype still accepts only 462/480 frames,
refuses 235 columns and needs up to 62 raw fallback columns against its limit of
32. Median compact read/hash is 0.376907 ms versus 0.078780 ms indexed, with
0.050616 ms additional encoding. It remains **NO-GO**, and no production image
saving is claimed.

The dense camera study uses 24 poses, 1,687,601 stable comparison pixels and
185,995,036 ray samples. It retains 29 terrain and 273 sky classification
differences under its stated 1.5-unit margin and two-pixel silhouette exclusion.
The selected inverse-pitch projection is retained. Dense sampling has different
work and quality; these timings are not a matched speedup comparison.

The game remains a bounded heightfield survey craft with vertical thrust.
General volumetric interiors, aerodynamics and seamless streaming are outside
this mode's retained claims.

## Disposition and next gate

Software/playability and the specific Basalt correction: **retained for the
experimental evaluator**. Compact-column storage: **rejected with evidence**.
Dense heightfield rays: **research comparator, not the embedded replacement**.

Physical LCD/touch appearance, displayed FPS, minimum heap, stack high-water,
DMA/worker/input timing and owner comfort remain **NOT RUN**.
No board, serial, reset or flash operation was performed.
