# Sideworld: bounded occupancy expedition

Experimental / Draft / HOLD. No hardware qualification or baseline admission is
implied. This is a separate game architecture under CYD-WANDERER; it does not
modify the archived walker, native VISI0NS patches, or CYD-WANDER.

## Representation decision

| Candidate | Geometry expressible | Working storage | Decision |
| --- | --- | --- | --- |
| One height per horizontal column | Solid ground with one exposed surface; no genuine cave, bridge underside, or ceiling | 192 height bytes plus materials | Retained as a comparison witness only. It cannot represent the intended negative space. |
| Four-bit material occupancy | Empty/solid cells, tunnels, platforms, bridges and overhangs share one authority with collision | 192 × 64 / 2 = 6,144 bytes | Selected. Generation is bounded, deterministic and allocation free. |
| Sparse runs per column | The same negative space if all runs are retained | Variable unless fixed run capacity is reserved | Rejected for this small world: editing and overflow semantics add complexity without a demonstrated resource need. |

One cell is one simulation unit and eight screen pixels at the default view.
Coordinates use positive x right and positive y down. Materials are not separate
collision geometry: zero is empty and every nonzero cell is solid. The bounded
world is replaced on reset/scene selection. The last relay removes real gate
cells during an authoritative tick. The parent freezes prepared data while row
workers read it and joins them before mutation or mode replacement.

## Gameplay and controls

Three separately selectable expeditions use the same movement contract: mineral
cliffs, a bioluminescent cavern, and an abandoned machine traverse. A small survey
robot restores three visible relay capsules, then reaches the exit mast.
Checkpoints keep a recovered fall local. The route is relaxed and untimed.

The authoritative fixed-step controller uses horizontal acceleration, gravity,
short buffered jumps, a brief coyote window, bounded collision substeps, and
one-cell automatic stepping on grounded surfaces. Ordinary progress uses the
same input structure on native, browser and ESP32. Touch is single-contact:
horizontal steering remains active while an upward drag requests a jump. The
shared platform owns pause, release fencing and focus cancellation.

## Rendering contract

The front cross-section is drawn directly from occupied cells; exposed top/side
faces are a bounded oblique extrusion of that same occupancy. Decorative distant
silhouettes have no collision and use a common interpolated camera. The calm
profile locks the distant layer to remove independent parallax movement.

Rendering produces only the requested RGB565 span. There is no device-sized
framebuffer, per-cell object, per-frame allocation, or hidden collision floor.
Sprite overlays and relay indicators are bounded analytic shapes.

## Independent witnesses

- Occupancy vs collapsed-heightfield disagreement at real cave/bridge voids.
- Avatar bounds, grounded/airborne/wall/ceiling contact and collision agreement.
- Large-frame-gap handling through the shared fixed-step platform.
- Full-row/partial-span equality and guard words at clipped/outside spans.
- Deterministic reset, replay and world regeneration for all scenes/seeds.
- Ordinary-input completion of all three courses, with source/input trace IDs.
- Long traversal, repeated resets, stationary-frame stability and software
  allocation counting.
- Native render output, low-speed motion sequences, and scoped timing
  distributions. Host times are not ESP32 frame-rate claims.

This file records the representation decision. Executed implementation results,
vertical route measurements and retained negative evidence are in QUALIFICATION.md.
