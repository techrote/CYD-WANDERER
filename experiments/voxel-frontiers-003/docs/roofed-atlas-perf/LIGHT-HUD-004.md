# Roofed Atlas · vertex lighting and clean view 004

Separate experiments built on [the measured dual-core image](COM9-ABBA-003.md).
Grid remains the default. The game is still a true-3D packed voxel raycaster.
No geometry, save format, ray budget, or resolution change.

![Identical camp pose: grid, flat, then vertex-lit](lighting-004.jpg)

- **Grid:** first-hit material, face axis, distance shade, and patterned edges.
- **Flat:** same material/axis/distance, without patterned edges.
- **Vertex-lit:** field values at four world-space face corners, interpolated
  across two triangles into the same material/axis/distance palette. This is
  Gouraud-style lighting, not a mesh rewrite. The indexed palette still shows
  some bands. Material-6 ladder/instrument shading keeps its exact grid path.
  Serial `l` toggles this study; `g` selects/toggles grid/flat independently.
- **BOOT:** during play, press once to hide every HUD element, again to restore.
  While hidden, the whole screen is world input; no invisible footer, brake,
  or menu hitboxes. A short world tap inspects; drag still moves and turns.
  A touch held across the switch is fenced. If already paused, BOOT resumes.
  Serial `u` invokes the identical control for A/B. Serial `p` and normal
  visible menu controls retain pause.

The HUD path is skipped after terrain conversion. Ray workload and the full
RGB565 LCD transfer stay unchanged; don't infer an FPS gain from less overlay
drawing. Run HUD on/off/off/on at identical lighting, pose, projection worker,
full frame transport and sparse service. Then compare flat/vertex/vertex/flat
with HUD mode fixed. Confirm requested shading and last-presented HUD/shading
in telemetry. Compare wall/completed-frame FPS, exclusive projection and
presentation separately. Physically try old menu/footer areas in clean mode
and verify BOOT restoration and ladder access. No benchmark, rollout or
physical acceptance is asserted by native captures.
