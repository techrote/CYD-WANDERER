# Lumenopolis — native city exploration

Choose CITY in MENU, Lumenopolis in the browser, or key 4. This is original VISI0NS `voxelworld` preset 2: the same 128×128 height/material map, 320×240 indexed renderer, building silhouettes, windows and civic road network.

You begin stationary at the eastern civic-ring/grand-avenue junction. Explore slowly, STOP before inspecting an intersection, and use reverse to back away while retaining the viewpoint. The central spire and plaza approach identify the centre; radial streets link the civic ring to other districts. VIEW controls horizon framing.

City travel holds a stable default horizon while turning; it does not inherit the automatic tour's yaw modulation. The original non-travel tour remains unchanged. No automatic turn recovery or return to an orbital route is imposed on travel.

## Actual geometry and collision

The city is a heightfield. Roof heights and streets are real cells; under-roof spaces are not traversable. Eye height remains the native city's 75 world units. Building, lit-building, spire and high stone/vegetation cells block travel at the existing clearance threshold. Avenue/plaza cells retain two-cell clearance from high lots. Axis sliding applies requested motion without inventing movement or changing heading.

The existing 101,376-byte arena is retained. There is no additional map, persistent image buffer or geometry allocation.

## Ordinary-input qualification

An independent map reader builds a passable-lane graph from material heights and protected-lane rules. It plans a loop through the plaza approach, north radial junction, western boulevard, southern boulevard and original eastern junction. All movement/settings then enter as ordinary App contacts; the witness never writes pose, heading, collision cells or course configuration.

Before the workspace interruption, this implementation traversed five landmarks and a 236-cell connected route, with wall stops/slides and scene-menu recovery. Those uncommitted local bytes are not presented as a qualified published identity. The published reconstructed source reruns the route, independently checks every applied displacement, and preserves raw contacts and actual renderer output in CI.

The new city is a coherent free-exploration addition; it introduces no quest/save system or common engine.
