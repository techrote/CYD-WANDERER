# Voxel Sideworld — Lantern Engine Expedition

**Experimental / Draft / HOLD.** The successor preserves Prism Cut, Mycelial Vault,
Relay Foundry and its complete lower service-tunnel route, then adds five longer
authored stages. Restore the abandoned Lantern Engine network by exploring the
mineral pass, underground aqueduct, machine shafts and suspended causeways.

This is a real side-on occupancy game. Empty caves, occupied ceilings, platforms,
ladders, water, gates and collision all read the same packed material grid. The
shallow oblique faces add presentation depth; this mode does not claim to be a
general three-dimensional voxel volume.

## Play and controls

| Control | Effect |
| --- | --- |
| A/D or Left/Right; hold either scene half or footer LEFT/RIGHT | Walk with acceleration and braking |
| Space / Action; upward steering swipe | Jump, begin a ladder climb, or operate a nearby unrestored lever |
| W/S or Up/Down while at a ladder | Begin climbing upward or reverse downward |
| Shift while walking | Precision walking at 1.2 cells per second |
| E / Recover footer | Return to the last safe relay or lever checkpoint |
| C | Center the camera without changing world position |
| Parent menu / Escape / BOOT after startup | Pause, controls, quality and scenario selection |

Touch requires one contact. Hold LEFT or RIGHT, slide upward at least 18 native
display pixels, then return within six pixels of the original contact to rearm
the next swipe. A ladder swipe starts a collision-checked climb. Keep the walking
direction held to leave the opening at its upper deck. Begin a contact in the
world above the footer and drag downward to reverse a climb; the keyboard Down
control has the same role. No simultaneous touch is required. The climb remains latched while you travel up
or down; you do not need repeated taps. To reverse from a footer hold, release
that contact first, start the next contact in the world with room below it, and
drag downward. This avoids trying to drag beyond the bottom of the screen.

The action is contextual: near an unrestored lever it opens that lever's actual
solid gate; elsewhere it jumps or starts a ladder climb. A restored lever cannot
close its gate accidentally. Lamps change state and the objective line confirms
the new checkpoint. The original movement, coyote time, jump buffering and
Foundry service route remain available in scenes 0–2.

Calm is the default. It removes moving distant parallax and camera look-ahead.
The optional depth presentation uses the same fractional camera position.
Reference and Balanced use filtered geometry in the five new stages; Fast uses
nearest samples and intentionally changes quality.

## Eight stages

| Scene | Stage | Geometry and route |
| --- | --- | --- |
| 0 | Prism Cut | Preserved mineral terraces, underpasses and broken span |
| 1 | Mycelial Vault | Preserved deep cavern descent and ascent |
| 2 | Relay Foundry | Preserved gantry and complete alternative service tunnel |
| 3 | Glass Strata | 480 × 96 cells; hanging mineral roofs, a high switch gallery, backtracking to its archive, then terraced needle formations |
| 4 | Fungal Aqueduct | 512 × 96 cells; occupied vaulted ceiling, a high spore relay, shallow wading chambers and a drain lever |
| 5 | Counterweight Works | 448 × 96 cells; a 48-cell shaft, upper machine bus, ladder openings, lower inspection route and a gate operated from the upper deck |
| 6 | Aurora Causeway | 512 × 96 cells; a complete high road and a complete lower route, with two ladder returns and optional archives below the broken spans |
| 7 | Lantern Engine Vault | 512 × 96 cells; two independently gated mezzanines, upper exploration detours and the final Lantern Engine core |

The five new stages have eleven required relay nodes, five lever circuits and
sixteen optional archives. Their principal authored journeys take roughly one
minute to one and a half minutes of uninterrupted simulated movement each.
These are control-trace durations, not human playtime estimates. Deliberate
exploration, route choice and recovery add to the journey.

Aurora's high road is a four-jump skill route. Missing either principal causeway
span leads to an actual lower floor and a climb back into the expedition, rather
than a death plane. The lower route has its own discoveries and completes all
required objectives. Glass Strata, Fungal Aqueduct, Counterweight Works and the
final vault place optional archives behind upper-route backtracking.

Required relays and operated levers establish a checkpoint only at an
unoccupied, supported body position. Manual recovery preserves switches,
restored relays and archive discoveries in the current resident stage. Restart
or scenario replacement starts that stage again. Shared campaign persistence
belongs to the parent Engine; this mode does not serialize an unbounded mutable
world or claim persistent within-level inventories.

## Finding your way

The short context line under the title explains a nearby ladder or lever.
The required counter combines relay beacons and lever circuits. Walk beside a
diamond-topped relay to restore it automatically. A lever has a raised handle;
tap ACT/JUMP or press Space nearby to operate it. Small glowing striped archive
boxes are optional: walking beside one dims it, and it does not advance the
required counter. The exit is the taller mast at the far right.

| Stage | Main journey | Optional exploration |
| --- | --- | --- |
| Glass Strata | Follow the rising mineral path and pass the first beacon below the hanging roof. The next long ladder reaches a narrow upper gallery. Leave it to the right and operate the lever; its gate opens the mineral pass farther right. Continue over the stepped ridges to the second beacon and exit. | At the gallery top, walk left to the bright archive. Jump across the ladder opening when returning right. More archives lie along the later ridges. |
| Fungal Aqueduct | Follow the ground down through the first shallow pool. Climb the ladder immediately beyond it and follow the upper fungal deck right to the high beacon. Walk off the right end to regain the lower floor. Operate the floor lever farther right, then continue through the second damp chamber and up the final slope. | The raised deck extends left of its ladder. Its archive rewards turning left before crossing back; the later pool and final rise have further discoveries. |
| Counterweight Works | Restore the first floor beacon, descend into the machine well, then climb the tall central ladder. Follow the upper bus right past its beacon to the lever. A second ladder opening lies just beyond: jump it to continue along the deck, or descend and follow the lower floor. The opened gate leads to the stepped foundry and final beacon. | Turn left on the upper bus to inspect the old cabinet, then jump back over the ladder opening. The approach below the deck and the later stepped machinery have additional archives. |
| Aurora Causeway | Restore the first upper beacon. Choose the high road by jumping the broken spans and ladder apertures, or walk through the principal breaks to reach the safe lower floor. Each lower section has a ladder returning to the upper route before the next required beacon. Finish along the right-hand causeway. | The complete lower route reaches the archives below both principal spans. A third discovery lies beside the later upper terraces. Falling from the high road remains a route choice rather than a lost life. |
| Lantern Engine Vault | Climb the first mezzanine and operate its right-hand lever. Return to the lower floor and continue through the opened barrier. Climb the next tall ladder, operate the second lever, then continue right through its barrier to the Lantern Core beacon and exit mast. | Both mezzanines extend left of their ladder and contain side archives. Inspect both sides of each upper deck; jumping the ladder aperture makes the return straightforward. |

The normal one-cell terraces can be walked. Jumping is useful for the causeway
gaps and the openings cut through raised ladder decks. Hold your travel
direction throughout the jump. For repeated touch jumps, bring the contact back
near its original height before swiping again.

If a tall striped barrier blocks the route, look back for the preceding ladder
gallery or lever. Recovery returns to the most recently restored supported
relay or lever, so it can also provide a calm way back to a known platform.
Restart deliberately clears the current stage's switches and discoveries.
Completion of the stage and shared campaign selection are separate from this
temporary within-stage state.

The five new stages frame the robot lower in the view than the original scenes,
with a target foot position of 176 native pixels before world-boundary clamps.
This leaves more room for overhead route structure. The original scenes retain
their earlier framing; neither setting changes collision or jump reach.

## Representation and resource envelope

The successor reserves one **24,576-byte** material arena, enough for 512 × 96
four-bit cells. Two 16-bit active dimensions bring the World object to **24,580
bytes**. The measured native Sideworld object is **27,604 bytes**. The original
scenes retain active 192 × 64 dimensions, original geometry and original route
hashes. Storage is reused when changing stages; there is no second resident
world, streaming cache or RGB565 framebuffer.

The larger arena is a deliberate fourfold increase over the predecessor's 6,144
occupancy bytes. It is still substantially smaller than the Aviator arena. Stage
recipes are bounded code and constant data, with no heap allocation or asset
decoding during reset, fixed update, preparation or row rendering. Invalid
capacity requests leave the current world intact.

Materials 9 and 10 have explicit special meaning: 9 is a passable ladder and 10
is shallow passable water. All other nonzero materials are solid. Water slows
walking; it is one cell deep and is not a swimming or fluid simulation. Ladder
climbing sweeps the same body against real occupancy, including ceilings. The
small upper dismount impulse changes velocity, never position.

## Rendering and comparison

Both legacy and successor render directly into caller-owned RGB565 row spans.
The five new stages interpolate the camera and filter neighboring geometry
samples. Slowly moving fungal and industrial background silhouettes use coverage
blending. Stationary scenery does not animate noise or random particles.

Balanced reuses the two overlapping source-row sample pairs as it advances
across each output row. Samples carry colour and explicit coverage so ladder
gaps and shallow-water blending keep the correct background. Four small integer
temporaries replace repeated geometry work; no row cache or mode storage is added.
It also skips hidden background work beneath fully occupied samples and bounds
overlay work to prepared ranges. It must reproduce Reference pixels exactly.
Fast removes that filtering and some decorative work; its timing is not a
matched-quality speedup. Row workers read frozen prepared state and must be
joined before any simulation or scene mutation.

The isolated retained-kernel comparison compiles both previous and rolling
Balanced paths from identical source. Four process ABBA groups retain 256
samples per variant and stage, with source/binary hashes and explicit CPU
identity. Every compared frame and the resident mode size must match. Adverse
timing ratios remain in the report. The comparison macro is an engineering
witness; ordinary builds use the rolling path.

The phase benchmark retains 64 samples per new stage in ABBA order: 32 Reference
and 32 Balanced, after eight warmups. Pose, seed, alpha, calm setting, output and
pixels are held equal. The report includes prepare and raster phases, median,
p95, p99 and all raw samples. Those measurements are host work without LCD/SPI
transport. No host result is a physical CYD frame-rate claim.

## Reproduce

From the successor experiment directory:

```sh
python3 sideworld/run_qualification.py
python3 sideworld/run_expeditions.py --output sideworld/evidence/expeditions
python3 sideworld/compare_coverage.py --output build/benchmarks/sideworld-coverage
```

The first command repeats the original Sideworld geometry, physics, route,
render and allocation witnesses against the successor. The second compiles the
new witness, executes all eleven route variants through three independent
controller instances, runs ASan/UBSan/float-cast checks, and packages the resulting
native evidence. Pillow assembles actual RGB565-derived frames into the atlas,
GIFs and occupancy/route diagrams. If ffmpeg is installed, it additionally
creates MP4 versions. It does not manufacture scene content.

The full new witness verifies each route through direct binary Input, the actual
InputRouter key boundary, and an actual single-contact footer/swipe boundary.
The resulting authoritative state must agree every tick. Its route cards read
public Status only and cannot write positions, geometry or progress. They are
authored-route-assisted qualification, not a claim about unaided discoverability
by a new player.

Generated output includes:

- Complete key and pointer event CSVs for five mandatory routes, five exploration
  variants and the alternative Aurora high road.
- Exact Reference/Balanced comparisons, arbitrary split spans and guard checks.
- Capacity refusals, passable-material checks, safe checkpoints, real ladder
  ceilings, bounded high-speed sweeps, invalid inputs and long traversal.
- Zero hot-path allocations and actual joined native-thread row equality.
- Two native climb/approach recordings and a five-second precision-walk sequence.
- Raw ABBA phase timings, source hashes, raw-frame hashes and archive inventory.

Pointer CSVs contain `tick,kind,down,x,y,valid`. Apply every `pointer` row in
order and advance the game once at the following `advance` row. Coordinates
are native 320 × 240; browser tests must map them through the displayed canvas
rectangle. Advancing once per pointer event would change the replay.

## Qualification and remaining gates

The initial local successor ran 225,126 checks, including all eleven routes and
exact keyboard/touch parity, before its execution environment became unavailable.
The cumulative recovered source adds complete ladder bounds and feedback timing
to its new-scene state hash, and repairs a capture-harness calm-setting mismatch.
Those changes require qualification on the exact recovered Actions commit;
historical local results are not substituted for that result.

The first full local capture attempt correctly failed because only one compared
model switched to parallax/camera look-ahead. The recovered witness configures
all three models identically. Its slow-camera gate allows the continuous
look-ahead easing during initial precision-walk acceleration, while retaining
subpixel position and changed-pixel traces and a frozen-frame check.

Physical LCD appearance, touch ergonomics, sustained displayed FPS, heap/stack
high water, DMA timing and personal motion comfort remain **NOT RUN** unless
separately supported by authorized physical evaluation. No serial port, board
reset or flash operation is performed by these witnesses.
