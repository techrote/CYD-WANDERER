# Voxel Sideworld — Lantern Engine Expedition

**Experimental / Draft / HOLD.** The successor preserves Prism Cut, Mycelial Vault,
Relay Foundry and its complete lower service-tunnel route, then adds five longer
authored stages. Restore the abandoned Lantern Engine network by exploring the
mineral pass, underground aqueduct, machine shafts and suspended causeways.

This is a real side-on occupancy game. Empty caves, occupied ceilings, platforms,
ladders, water, gates and collision all read the same packed material grid.
Selected exact native frames and the source-bound motion findings are in
[VISUAL-REVIEW.md](VISUAL-REVIEW.md); matched rendering timings are in
[RENDERING-COMPARISON.md](RENDERING-COMPARISON.md). The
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
| 3 | Glass Strata | 480 × 96 cells; low glowing mineral canopies, sheltered cuts, a high switch gallery, archive backtracking and terraced needle formations |
| 4 | Fungal Aqueduct | 512 × 96 cells; a visibly roofed spore gallery, hanging fungal vaults over shallow wading chambers, and a drain lever |
| 5 | Counterweight Works | 448 × 96 cells; a real walled 48-cell shaft, upper machine bus with empty inspection windows, ladder openings, lower service route and an upper lever |
| 6 | Aurora Causeway | 512 × 96 cells; complete high-road and lower-route journeys, connected underside arches, two ladder returns and archives below the broken spans |
| 7 | Lantern Engine Vault | 512 × 96 cells; two roofed mezzanines, circuit doors beneath real lintels, upper exploration detours and the suspended mineral crown above the final core |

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

The evidence has **11 labelled route variants and 10 distinct new control
sequences**. Aurora's mandatory lower-way route already visits all three
archives, so its `scene-6-exploration` file repeats that same lower-way sequence.
The separate `scene-6-high-road` file is the distinct four-jump alternative.
The other four exploration variants add real backtracking and collect their
stages' full archive sets. Labels and replay-file counts do not add world size
or imply additional distinct routes.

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
GIFs and occupancy/route diagrams. The complete media lane requires ffmpeg and
ffprobe: it encodes native motion and independently counts the decoded movie
frames. It does not manufacture scene content. A host-only recorder additionally
replays each complete Glass Strata and final Vault key trace through
`Engine.key` and `Engine.advance`, including the integrated title, objective
line and footer.

The full new witness verifies each route through direct binary Input, the actual
InputRouter key boundary, and an actual single-contact footer/swipe boundary.
The resulting authoritative state must agree every tick. Its route cards read
public Status only and cannot write positions, geometry or progress. They are
authored-route-assisted qualification, not a claim about unaided discoverability
by a new player.

Generated output includes:

- Complete key and pointer event CSVs for 11 labelled variants: five mandatory
  routes, four distinct archive-backtracking variants, an explicitly repeated
  Aurora lower-way exploration label, and the alternative Aurora high road.
- Exact Reference/Balanced comparisons, arbitrary split spans and guard checks.
- Capacity refusals, passable-material checks, safe checkpoints, real ladder
  ceilings, bounded high-speed sweeps, invalid inputs and long traversal.
- Zero hot-path allocations and actual joined native-thread row equality.
- Two short native climb/approach excerpts and a five-second precision-walk
  sequence, captured at 30 fps from the fixed 60 Hz simulation. The excerpts
  retain the names `scene-3-motion.mp4` and `scene-7-motion.mp4`; they do not cover
  the complete journeys.
- Complete fresh-stage `scene-3-journey.mp4` and `scene-7-journey.mp4` recordings,
  each with a source/trace-bound JSON receipt and decoded frame-count check.
  These cover the complete selected stages, not a single combined campaign run.
- A thirty-frame native atlas, occupied-map/ordinary-route diagram and selected
  exact PNGs retained in Git independently of Actions artifact retention.
- Raw ABBA phase timings, source hashes, raw-frame hashes and archive inventory.

### Complete journey recording contract

The full-journey recorder consumes the qualified `scene-N-keys.csv` rows once,
in order, through the shared keyboard controller. Every simulated tick must
match the trace's authoritative position and objective state. The recorder
selects the stage normally, enables Balanced rendering and guidance, disables
calm for the optional parallax presentation, and never changes player position,
geometry, checkpoint or progress directly. The routes remain authored-route
assisted; their successful playback is not evidence of unaided discovery.

Frames include the initial state, every second fixed tick, and the completion
state when the last tick is odd. For `N` simulated ticks, the movie therefore
contains `1 + ceil(N / 2)` frames at 30 fps. The JSON keeps simulated duration
(`N / 60`) separate from encoded duration (frame count divided by 30). Initial
and final boundary samples add 1/30 second for even `N`, or 0.05 second for odd
`N`; no extra game time is simulated to pad the movie.

RGB565 rows from the actual Engine, including its HUD, become RGB24 rows in a
bounded pipe to ffmpeg. Two row arrays hold 640 and 960 bytes; no full movie or
full-journey PPM set accumulates. The recorder refuses more than 15,000 ticks or
7,501 frames. The Python producer binds the source commit/tree, actual compiled
and transitive inputs, native executable, qualified input trace and MP4 hashes.
It checks the stream byte count and uses ffprobe to verify 320 × 240, both
30/1 frame rates, decoded frame count and encoded duration. These are host movie
properties, not physical display timing.

The compiled helper stays in the host build directory as a declared intermediate.
`journey-receipts/` preserves its compile log, both recorder and encoder logs,
raw native results and a SHA-256 manifest. Source and trace identity are checked
before and after recording; existing movie evidence is not silently overwritten.
The strict compile, full replay and decoded-movie checks pass at source
`3a8515308dca8377aa9d3e894c9e65fe1e55ff52` in
[media job 147905739211](https://github.com/techrote/CYD-WANDERER/actions/runs/48186818200/job/147905739211).
Glass Strata records 3,768 ticks and 1,885 frames: 62.8 simulated seconds and
62.833333 encoded seconds. The final Vault records 4,615 ticks and 2,309 frames:
76.916667 simulated seconds and 76.966667 encoded seconds. Both finish 3/3
required objectives. Their capture/encode runtimes were 5.88 and 8.34 seconds,
separate from both game time and movie duration.

The source-bound [journey review](evidence/journey-review-3a85153.json) records
the exact MP4 byte counts, hashes and final states. Independent downloaded-package
qualification is a separate gate reported with the root delivery receipts; a
successful producer is not a substitute for that check. The earlier source
114f3f motion evidence describes only the short excerpts.

The first recorder attempt at source `32687be0` failed strict compilation because
GNU libc attributes on a `decltype(&std::fclose)` deleter triggered
`-Werror=ignored-attributes`. A local noexcept deleter functor repaired that
host-only lifetime wrapper while retaining `-Werror`. No full film was produced
by the failed attempt. Its [failure record](evidence/journey-recorder-32687be0-failure.json)
and compile log remain separate from the successful `3a85153` results.

Pointer CSVs contain `tick,kind,down,x,y,valid`. Apply every `pointer` row in
order and advance the game once at the following `advance` row. Coordinates
are native 320 × 240; browser tests must map them through the displayed canvas
rectangle. Advancing once per pointer event would change the replay.

## Qualification and remaining gates

The initial local successor ran 225,126 checks, including all eleven routes and
exact keyboard/touch parity, before its execution environment became unavailable.
The cumulative recovered source adds complete ladder bounds and feedback timing
to its new-scene state hash, and repairs a capture-harness calm-setting mismatch.
The exact composition source `114f3f39f93d109f872b8f114f9944398e1503ed`
subsequently passes 229,222 successor checks in both native and sanitizer lanes,
alongside 83,294 preserved Sideworld checks. Its 11 labelled new keyboard and
single-contact variants also complete in real Chromium and Firefox. Historical
local counts are not substituted for this result; the linked review binds its
claims and selected PNGs to the actual source and Actions jobs.

Source `3a8515308dca8377aa9d3e894c9e65fe1e55ff52` repeats the same native counts
and all route families in direct Chromium/Firefox builds and extracted packages
on Linux and Windows. Complete new keyboard routes use registered DOM keyboard
listeners. Complete pointer routes invoke the actual compiled C++ single-contact
InputRouter from the browser; separate real scaled mouse tests exercise canvas
mapping, footer walking, swipe-jump and rearm. The preserved old browser traces
remain ordinary post-routing C++ Input replays. The
[browser boundary review](evidence/browser-review-3a85153.json) records those
different scopes, the four-platform replay results and the 10-distinct-sequence
count.

Every reached checkpoint and manual recovery after each route are validated in
the native witness. Browser journal tests retain campaign completion, reject a
corrupt CRC without mutation, and import valid progress at a stage entrance.
Within-stage switch/archive checkpoints are deliberately not persistent saves.
Human play duration and unaided discovery remain unmeasured; the 62.8- and
76.9-second full films are compact, route-assisted stage completions.

The first full local capture attempt correctly failed because only one compared
model switched to parallax/camera look-ahead. The recovered witness configures
all three models identically. Its slow-camera gate allows the continuous
look-ahead easing during initial precision-walk acceleration, while retaining
subpixel position and changed-pixel traces and a frozen-frame check.

Physical LCD appearance, touch ergonomics, sustained displayed FPS, heap/stack
high water, DMA timing and personal motion comfort remain **NOT RUN** unless
separately supported by authorized physical evaluation. No serial port, board
reset or flash operation is performed by these witnesses.
