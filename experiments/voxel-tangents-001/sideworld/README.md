# Voxel Sideworld

**Experimental / Draft / HOLD.** A real side-on occupancy game for the shared
C++17 tangent evaluator. The primary world is a 192 × 64 grid of four-bit
materials, not a heightfield and not a decorative layer over a hidden floor.
The renderer presents its solid/empty cross-section with shallow oblique faces.
It is not a general three-dimensional voxel volume.

## Play

Walk left/right, jump the broken spans, restore the three relay capsules, and
reach the exit mast. Restoring the final capsule removes an actual solid gate
from the occupancy grid. A missed pit returns to the last restored relay.
Foundry's first broken bridge instead admits a second playable service-tunnel
route that climbs back to the workshop.

| Input contract | Effect |
| --- | --- |
| Input.x / keyboard A,D or left,right | Accelerate and walk horizontally |
| Action / Space / upward steering gesture | Buffered, forgiving jump |
| Alternate / E / Recover | Return to the last restored relay |
| Recenter / C | Center the follow camera without changing world position |
| Parent menu / BOOT after startup / Escape | Pause, controls, replay, scenario and quality selection |

The parent adapter implements single-contact touch steering, upward gestures,
release fences and focus-loss handling. Hold either scene half or the footer
LEFT/RIGHT button to walk. Slide upward at least 18 display pixels to jump,
return within six pixels of the original contact, then slide up again for the
next jump. The captured direction stays active throughout. All four routes
complete through Engine pointer events and fixed-time advance using one held
footer RIGHT contact. The mode never polls hardware or owns DMA buffers.
Physical resistive-panel ergonomics remain an independent gate.

## Three authored expeditions

| Stage | Route and challenge | Measured grounded elevation range |
| --- | --- | --- |
| Prism Cut | Introductory mineral terraces, genuine rock underpasses, one broken span, relay gate | y=40…48: 8 cells / 64 pixels |
| Mycelial Vault | Descend 18 cells into a vaulted chamber, restore its deep checkpoint, jump a five-cell break, ascend broad terraces to the upper shelf | y=30…48: 18 cells / 144 pixels |
| Relay Foundry | Climb to the gantry, cross crates and broken decks, descend into the workshop, then climb to the exit platform | y=34…49: 15 cells / 120 pixels |
| Foundry service route | Miss the first gantry jump, land on the real lower floor, walk beneath the bridge and climb the service ramp back to the workshop | y=34…56: 22 cells / 176 pixels |

Positive y points down; each cell is eight default-view pixels. The listed
ranges come from actual grounded positions in completed control traces and
exclude jump height. All ordinary routes restore three relays, open the solid
gate and finish without recovery or a debug state change. The main paths take
roughly 22 simulated seconds at continuous full input; they are small prototypes,
not a completed long-form game campaign.

![Actual renderer contact sheet](evidence/sideworld-atlas.png)

![Actual initial occupancy with recorded ordinary-input trajectories](evidence/world-occupancy-routes.png)

The world diagram uses the generated material cells. Yellow is the normal
recorded route; cyan is the lower Foundry route. The exit gate is drawn in its
initial closed state and opens before the recorded robot passes it. Scenic
distant ridges, fungi and industrial silhouettes are explicitly noninteractive.

## Implementation

The single authoritative 60 Hz controller uses bounded acceleration, gravity,
AABB occupancy collision, substeps, a seven-tick coyote window, an eight-tick jump
buffer and one-cell grounded stepping. Walls, ceilings, ground, platforms,
underpasses and the relay gate use the same material grid that the renderer reads.
The 8.8 × 14.4 pixel body bounds enclose the robot's visible head/torso/feet; its
thin antenna and ground shadow are presentation only.

The camera updates continuously at the simulation rate, then interpolates
adjacent camera/player poses for presentation. Calm mode removes look-ahead and
locks distant parallax. Optional parallax derives from the same fractional camera
position and coverage-blended ridge edges. The terrain retains its pixel-grid
aesthetic. A five-second slow-input sequence and the actual camera coordinates
are retained; no physical motion-comfort acceptance is inferred from them.

Reset, tick, prepare and row rendering allocate no heap memory. The complete
mode is **9,120 bytes** in the measured native build, including its **6,144-byte**
world. This excludes the parent framework, stacks, display strips and firmware
overhead. No RGB565 framebuffer exists in this mode. Render rows are pure reads
of the prepared frame and can run concurrently after prepare, provided the
parent joins them before changing the mode/world or releasing display buffers.

Reference renders one pixel at a time. Balanced skips hidden background work,
fills occupied cell spans with shared material calculations and bounds sprite
overlay work. Both are tested pixel-identical at opening and moving/jumping
views. Fast removes some decorative detail and is a different quality setting.
Prepared work counters report a full-frame pixel/span budget, a conservative
render query budget and visible exposed face count; they are not mutable
per-worker timing counters.

## Reproduce and inspect

Run from this directory:

    python3 run_qualification.py

This builds the real C++ source, runs the independent geometry/physics/render
witnesses and complete routes, then repeats them with AddressSanitizer and
UndefinedBehaviorSanitizer. It creates a fresh evidence directory, preserving
earlier runs separately so old animation frames cannot enter a new receipt.
Pillow is used only to assemble actual C++ output into PNG/GIF evidence.

- [Qualification report](QUALIFICATION.md)
- [Exact tested source receipt](evidence/receipt.json)
- [Recorded route fixtures](fixtures.hpp)
- [End-to-end single-contact qualification](evidence/touch-receipt.json)
- [Numerical results](evidence/qualification.json)
- [Matched reference/balanced timing samples](evidence/benchmark.csv)
- [Full descent/ascent sequence](evidence/descent-ascent.gif)
- [Slow-camera sequence](evidence/slow.gif)
- [Lower Foundry route view](evidence/foundry-service-tunnel.png)
- [Retained failed housing-clearance witness](evidence/rejected-vertical-housing-clearance.log)

The original walker, VISI0NS lineage and patch chain are untouched. Sideworld is
an independently authored experimental representation using the shared platform
contract. Reuse or promotion into another repository needs a separate owner
decision.
