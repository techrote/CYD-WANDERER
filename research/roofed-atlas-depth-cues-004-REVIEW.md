# Roofed Atlas depth-cue review — bounded research, frozen product retained

## Disposition

**Keep the qualified Voxel Frontiers 004 product at `f64a370c22f233f34c713420aed079364655c328`, tree `0a9c40e99724e67e8ed2a64168e6d7c1f8c003ad`.** This review does not replace any firmware, WASM, browser package or source recipe.

Specialist recommendation after viewing all eight actual matched triptychs:

- Retain the warmer lower-floor palette as a useful, minimal research option. It improves visible lower-floor/wall separation in several views without another per-frame operation, but does not resolve the rail-occluded western view.
- Reject the combined upper-floor recolour in its present form. Its purple upper floor approaches the purple protective rail, weakening the floor/rail boundary in the western look-down view. The small host cost increase has no compensating improvement there.
- Keep the complete evidence for a later deliberately selected candidate. A positive palette experiment alone does not justify silently replacing a fully qualified delivery.

These are visual judgments from actual renderer output. They are not owner acceptance or an ESP32 performance result. Parent selection remains separate.

## Exact experiment and recovery

| Item | Identity |
| --- | --- |
| Isolated branch | `research/roofed-atlas-depth-cues-004` |
| Executed research source | `0b0ab050f6afb7d7e8da66bda39c90ef09ea6586` |
| Research source tree | `83d956e6bea3cdb4aff1778fb4a1474559ab6128` |
| Durable generated evidence | `c5a91ae0f840b03cfc08c56bb3b16633efdb6a0f` |
| Generated evidence tree | `ca71248c3a03ec405ba9015ad20af15048eabff4` |
| Workflow | [48691242131 — PASS](https://github.com/techrote/CYD-WANDERER/actions/runs/48691242131) |
| Actual evidence archive | [artifact 16476148011](https://github.com/techrote/CYD-WANDERER/actions/runs/48691242131/artifacts/16476148011) |
| Archive bytes / hosted digest | 273,669 / `698d60e8418c93364971728190be001bbe4c8bf041c617c256837c83aa646433` |

The artifact digest above is the hosted artifact metadata, not a claimed second local download. The exact source, patches, actual RGB/PNG identities, raw timings, comparison driver, shared input trace and complete file inventory are preserved in [the experiment directory](https://github.com/techrote/CYD-WANDERER/blob/c5a91ae0f840b03cfc08c56bb3b16633efdb6a0f/research/roofed-atlas-depth-cues-004) and its [MANIFEST.json](https://github.com/techrote/CYD-WANDERER/blob/c5a91ae0f840b03cfc08c56bb3b16633efdb6a0f/research/roofed-atlas-depth-cues-004/MANIFEST.json). This sibling review document is outside that original manifest and does not alter it.

The [result receipt](https://github.com/techrote/CYD-WANDERER/blob/c5a91ae0f840b03cfc08c56bb3b16633efdb6a0f/research/roofed-atlas-depth-cues-004/generated/RESULT.json) binds the selected product, native compiler, capture source and full comparison population. The [runner](https://github.com/techrote/CYD-WANDERER/blob/c5a91ae0f840b03cfc08c56bb3b16633efdb6a0f/research/roofed-atlas-depth-cues-004/run_visual.py) checks the frozen product tree before preparing independent candidate translation units. Product source files are not edited in place.

## What changed

| Variant | Deliberate rendering change | Runtime implication |
| --- | --- | --- |
| Reference | Exact qualified f64 rendering | Baseline |
| Warm lower | Material 2 palette base changes from RGB (79, 102, 113) to (138, 111, 77) | Same existing palette slots and lookups; no added per-frame operation |
| Warm lower plus upper cue | Same lower palette, plus downward horizontal hits on rock material 1 at y = 4 select existing material 4 | One additional conditional in the ray-colour path; occupancy and material cells unchanged |

The experiment retains the 32 × 32 × 12 volume, 6,144-byte packed occupancy, 19,200-byte indexed image, 160 × 120 internal resolution, same palette capacity and 25,932-byte native Cavern object. The displayed captures are actual 320 × 240 production output. Three frames are concatenated without resampling, in the order **reference / warm lower / warm lower plus upper cue**.

No extra image buffer, target task, simulation rule, control mode, collision rule, saved field or geometry is introduced. The existing depth shading, material pattern, side shading and scene UI remain active.

## Actual visual review

All captures use the same production `Session` keyboard inputs. The route starts at camp, visits the lower nave and pump, climbs and traverses Crown Return, brakes and looks down from the western gallery, walks closer to its rail, turns along the gallery, and walks around the northern rim to the eastern open edge. There are no position or camera setters. The shared 5,063-tick trace hashes to `f6f2fcd6e44c91efeb67dd660be488d0313ec5bb092ef487aeaac50e05dca457` in every variant.

| Actual view | Warm lower changed pixels / 76,800 | Combined changed pixels / 76,800 | Interpretation after viewing |
| --- | ---: | ---: | --- |
| [Camp opening](https://github.com/techrote/CYD-WANDERER/blob/c5a91ae0f840b03cfc08c56bb3b16633efdb6a0f/research/roofed-atlas-depth-cues-004/generated/camp-opening-comparison.png) | 10,660 | 10,660 | A warmer walking surface separates from the blue walls. It approaches the portal's brown family, so this is a material cue rather than a universal contrast increase. |
| [Lower nave](https://github.com/techrote/CYD-WANDERER/blob/c5a91ae0f840b03cfc08c56bb3b16633efdb6a0f/research/roofed-atlas-depth-cues-004/generated/lower-nave-comparison.png) | 1,622 | 1,622 | A small visible strip at the wall and pillar base more clearly reads as floor. |
| [Lower pump](https://github.com/techrote/CYD-WANDERER/blob/c5a91ae0f840b03cfc08c56bb3b16633efdb6a0f/research/roofed-atlas-depth-cues-004/generated/lower-pump-comparison.png) | 2,406 | 2,406 | The lower-floor strip separates from the wall; existing red mechanism paving and yellow equipment remain distinguishable. |
| [High return gallery](https://github.com/techrote/CYD-WANDERER/blob/c5a91ae0f840b03cfc08c56bb3b16633efdb6a0f/research/roofed-atlas-depth-cues-004/generated/high-return-gallery-comparison.png) | 0 | 5,750 | Warm lower correctly leaves this upper view unchanged. The combined version makes the upper floor purple, improving wall/floor hue separation in this particular view. |
| [Western balcony look-down](https://github.com/techrote/CYD-WANDERER/blob/c5a91ae0f840b03cfc08c56bb3b16633efdb6a0f/research/roofed-atlas-depth-cues-004/generated/balcony-look-down-comparison.png) | 0 | 18,112 | The rail blocks the lower floor. Warm lower cannot help this geometry. Combined turns the blue upper-floor foreground purple like the rail, weakening their boundary. |
| [Western balcony near rail](https://github.com/techrote/CYD-WANDERER/blob/c5a91ae0f840b03cfc08c56bb3b16633efdb6a0f/research/roofed-atlas-depth-cues-004/generated/balcony-rail-look-down-comparison.png) | 0 | 1,896 | The large rail surface dominates. Neither palette change establishes the hidden lower-room depth. |
| [Along western gallery](https://github.com/techrote/CYD-WANDERER/blob/c5a91ae0f840b03cfc08c56bb3b16633efdb6a0f/research/roofed-atlas-depth-cues-004/generated/along-western-gallery-comparison.png) | 0 | 4,854 | Warm lower preserves the reference. Combined makes the upper path purple but brings it closer to the existing purple rail. |
| [Eastern open edge look-down](https://github.com/techrote/CYD-WANDERER/blob/c5a91ae0f840b03cfc08c56bb3b16633efdb6a0f/research/roofed-atlas-depth-cues-004/generated/balcony-open-edge-look-down-comparison.png) | 12,478 | 12,478 | The visible lower floor becomes brown against blue-grey vertical surfaces, providing the clearest useful lower-level separation. The combined variant adds nothing here. |

The four reference balcony/gallery frames reproduce their earlier qualified capture hashes. Pose, heading, pitch, tick and input authority agree between all three candidates. The warmer palette is a partial response to the observed ambiguity; it does not make invisible geometry visible, alter the camera or establish better temporal coherence from still images alone.

## Equivalent work and retained timing tails

Each candidate is compared against reference through three complete ordinary routes and braked pitch/yaw sweeps. Intentional colour differences are counted. State authority, ray-work and cooperative callback populations must still agree.

Each comparison covers 683 adjacent ABBA/BAAB pairs, 2,049 rendered frames, 157,363,200 compared output pixels, 18,808 ordinary simulation ticks and 122,940 service callbacks. Native mode size is 25,932 bytes on both sides.

| Host candidate/reference projection ratio | Warm lower | Warm plus upper |
| --- | ---: | ---: |
| Median | 0.9993765519 | 1.007870851 |
| p05 | 0.9853414666 | 0.9929982654 |
| p95 | 1.014447735 | 1.026715379 |
| p99 | 1.066141043 | 1.037287187 |
| Maximum | 1.202179399 | 1.124081090 |
| Pairs slower than reference | 320 / 683 | 570 / 683 |
| Intentionally different output pixels | 19,729,308 | 22,753,232 |

The warm-only median is effectively unchanged in this host population. The combined path's median is approximately 0.8% higher. These are native Linux projection measurements from the named run and compiler, with raw adverse tails retained; they do not establish target frame rate, input response, display cadence or energy use.

For each candidate, exhaustive cell/material comparison over all 32 restoration/archive configurations found zero changed material cells, zero air-to-solid or solid-to-air changes and zero removed support faces across 393,216 classifications. The additional 589,824 sampled supported poses, 3,168 ladder-height samples and 32 exact 64-byte record roundtrips found no regressions. These sampled continuous checks supplement the unchanged cell relation; they are not described as an exhaustive enumeration of continuous space.

## Qualification boundary and next action

The bounded native research workflow passed. No ESP32 firmware or WASM was compiled, no browser or Windows executable was replaced, and no hardware was used. Target static memory, flash size, physical colour appearance, input responsiveness and completed display intervals are unmeasured for these variants. Physical acceptance is **NOT RUN**.

Keep the frozen f64 evaluation downloads as the owner recommendation. If the parent later selects the warm-only palette for a new candidate, retain these matched captures and run the applicable exact-source package/target/browser gates for that candidate. The rejected combined upper cue should not be carried forward merely because its equivalent-work checks pass.
