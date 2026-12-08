# Authoring Sideworld expeditions

The authoritative layout is in `expedition_world.hpp`. Stages 0–2 preserve the
predecessor recipes in `sideworld.cpp`; stages 3–7 use the new constant layouts.
Do not change legacy geometry to simplify a new route witness.

## Geometry and storage

The arena holds at most 512 × 96 four-bit material cells. Active width must be
even, at least four and no greater than 512. Active height must be at least four
and no greater than 96. `World::configure` rejects invalid dimensions before
changing any existing bytes. Every recipe must pass the active-dimension witness.

| Material | Rendering and physics authority |
| --- | --- |
| 0 | Empty space |
| 1–7 | Solid rock, surface layers, mineral and structural variants |
| 8 | Solid circuit or exit gate |
| 9 | Passable ladder; rails and rungs are rendered from these exact cells |
| 10 | Passable shallow water; lower walking speed |
| 11–15 | Reserved solid materials; define their palettes before using them |

Use `rectangle` and individual `set` calls to author actual ceilings, holes,
decks and tunnels. Decorative background silhouettes cannot block the robot.
Do not draw a doorway in a solid cell and then special-case collision elsewhere.

New floor profiles are short arrays of authored knots. Integer interpolation
makes real one-cell stairs. Broad steps avoid hiding difficult jumps in a long
slope. Keep ceilings high enough for the entire 1.1-cell-wide, 1.8-cell-tall
body, including the full horizontal footprint across a changing floor.

The maximum tested broken-span widths are the six-cell Aurora gaps. Wider
gaps need their own ordinary-input route; a straight-line distance calculation
does not qualify a platform jump. The lower route must retain its real floor,
ladder returns, all required relays and recovery-free completion.

## Composed spaces and safe routes

The new recipes use floor-following canopies for sheltered cuts and fungal or
machine chambers. Every canopy is solid occupancy with a genuine empty corridor
below it. Keep the narrowest walking and jumping clearances in the authority
grid; a darker background or painted doorway does not create traversable space.
The selected composition probes include supported body poses and a conservative
four-cell upward excursion below representative low roofs.

Machine shaft walls stop above the lower service floor, leaving the approach
physically open, and stay outside the ladder's full body footprint. Inspection
windows in the overhead bus are actual empty cells. Causeway arches begin beyond
the normal fall corridors; neither main broken span is filled by an underside
brace. Both the upper skill route and the lower way must remain independently
complete.

A door's mutable rectangle starts below its occupied lintel and ends immediately
above its floor support. The Fungal drain gate spans y=37..78 inclusive, beneath
the ceiling ending at y=36 and above the local floor at y=79. The two Vault doors
span y=70..79, below their lintel at y=69 and above floor y=80. Do not extend a
gate rectangle into a roof merely to make the closed door look tall. The Vault
door witness opens the declared door cells and checks that lintel and floor
survive.

After authoring, inspect the same ordinary route landmarks at native scale.
Required relays, levers and the robot must contrast against the new foreground;
roof mass should create readable rooms without concealing the path. Preserve
adverse captures when a pass produces sparse or confusing spaces. The
[114f3f review](VISUAL-REVIEW.md) records the framing and composition corrections
and their actual source-bound evidence.

## Ladders and mechanisms

The ladder helper writes a three-cell-wide passable opening from two cells above
the upper deck to the lower floor. It intentionally cuts through that deck.
The two upper rows let the body dismount under ordinary horizontal control.
A centered ladder climb accelerates neither through a roof nor through a wall:
the same body overlap function gates alignment and vertical movement.

Use a separate recipe call for each ladder. Do not create branching ladder
regions or solid support changes while a robot is latched to a ladder; the
current mechanism records a single contiguous span at entry. Moving ladders,
platforms and arbitrary destructible cells are outside this implementation.

A `Mechanism` describes the visible lever position and an exact rectangular
solid gate. Activating it removes those gate cells during the simulation tick.
The rectangle must stop at the floor so it does not remove unrelated support.
Lever positions and required relay positions must each yield a valid checkpoint:
the body must fit at feetY and collide with support just below feetY.

`ExpeditionLayout` has bounded arrays for four required relays, two mechanisms
and four optional archives. Counts declare which entries are active. The current
stages use one to three required relays, zero to two mechanisms and three or four
archives. The exit opens only after every declared required relay and mechanism.
Archives remain optional and do not block completion.

## Route cards and discoverability

`expedition_fixtures.hpp` contains a bounded pilot using public Status and
binary movement/action controls. Its entries are walks, climbs, lever actions,
jumps and a finish approach. It has no world, pose or progress setter.

When adding a stage, first complete the mandatory route, then add an exploration
variant that actually backtracks or takes the alternative geometry. Use
`qualify_expeditions.cpp` to compare direct input, the real key router and a
single-contact pointer route every tick. Retain the failed trace if a route
sticks or a required objective is unreachable. A successful scripted route
establishes playability, not unaided human discoverability.

The graphical cues should make the same route understandable without consulting
the pilot: visible ladder rails, a lever indicator, gate colour/state, contextual
objective text and a readable exit mast. Inspect captured geometry at 320 × 240.
An archive may reward exploration, but required progression must remain visible.

Required progression must be understandable on the standalone display. A hint
shown only in browser HTML is insufficient: the shared Engine displays the
new-stage contextual objective immediately below the title, and its ACT/JUMP
footer invokes the same contextual action. Keep lever, ladder and completion
messages short enough to read at 320 by 240. Use the README's landmark-based
journeys as a human navigation check; they should not require the pilot's cell
coordinates.

The ladder ascent is latched. One Action edge or an upward steering intent
starts it; neutral input continues the climb. A downward world drag or S/Down
reverses it. A held direction controls the small ordinary dismount at the top.
Do not require dragging below a footer contact near the physical bottom edge.
For descent, the player can release and start a world contact with room below
it. Focus or menu cancellation clears the latch, so climbing must be started
again after resuming.

## Rendering and calm motion

The new-stage vertical camera target is 22 cells above the robot's feet
(176 native pixels); legacy scenes retain 17.5 cells. World-boundary clamps can
change the actual on-screen location. Review ceilings, hanging caps and high
deck approaches against that visible window, including the shared title/context
overlay and footer. More abstract map height does not guarantee more visible
structure.

The legacy renderer retains the predecessor's exact output. The new stages use
fractional geometry filtering in Reference and Balanced. Both paths must remain
pixel-identical at matched pose, alpha and settings; Fast is a different quality.

Keep all rendering state in bounded members prepared before workers run.
`renderRow` is a const reader and may not mutate counters, world state, caches
or pointers. New visual features need split-span equality, guard checks, actual
joined-thread parity and allocation witnesses.

Compare all controllers under the same calm setting. Camera look-ahead is part
of the camera state hash, so changing it only for a captured model invalidates a
controller comparison even if body positions still match. Precision-walk
qualification retains fractional camera coordinates and actual changed-pixel
traces, including initial acceleration rather than discarding it.

The two route recordings and the precision-walk recording sample every other
fixed 60 Hz update, producing 30 fps source sequences. Do not lower the movie
rate and then interpret the resulting undersampling as game-motion stutter.
Recordings do not measure physical display cadence.

GIFs are lossy previews with one global palette for the whole sequence and no
dithering. Use MP4 for motion review when available, and native PNG/PPM pixels
for exact visual comparisons. Do not interpret recording palette artifacts as
renderer behaviour. A whole-frame changed-pixel trace can reject complete frozen
frames, but cannot prove uniformity in each individual parallax layer or user
comfort.

## Qualification and delivery

Run both the legacy and successor witnesses after changing content. Verify all
eleven existing route variants, original state hashes, required checkpoint
support, passable-material classification, ceilings, capacity refusals and
invalid coordinate handling. A higher stage count does not waive the old service
tunnel or the new high-road/lower-way pair.

The packaging script retains raw PPM/PGM files by default because an independent
build receipt may already bind them. It also produces a verified ZIP and per-file
SHA-256 values. Only use `--remove-raw` for a self-contained run whose caller does
not need those original paths. Source hashes and raw timings belong beside the
generated pictures.

A target compile is separate from hardware acceptance. Stage geometry, controller
routes, host timing and peripheral doubles cannot establish actual LCD motion,
resistive touch comfort, device heap/stack use or displayed frame rate.
