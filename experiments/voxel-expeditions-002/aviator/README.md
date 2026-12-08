# Voxel Aviator — Voxel Expeditions 002

**Eight playable heightfield courses. Experimental / Draft / HOLD.**

The three original survey courses remain at indices 0–2. Five new authored
sectors form a longer expedition with low contour flight, high surveys,
viewpoint inspection and real landing. Their maps, altitude changes and routes
are distinct. They share the original bounded 128×128 height/material arena;
there is no second resident map, implicit coordinate wrap or purported seamless
streaming.

The game remains an arcade survey craft with independent vertical thrust.
It does not claim aerodynamic lift, gliding, hollow buildings or caves.
Actual frame captures come from the C++ renderer. The offline evaluator uses the
same core; browser presentation is not another implementation of flight.

## Courses and route character

| Index | Course | Physical route and authored challenge |
| ---: | --- | --- |
| 0 | Amber Rift Airways | Original winding fault and five free-order survey volumes |
| 1 | Crystal Tidelands | Original separate islands and altitude-varying surveys |
| 2 | Foundry Skyline | Original solid industrial terraces, sheds and chimneys |
| 3 | Basalt Crown | Introductory clockwise caldera expedition: two low ravines, high eastern survey, western caldera inspection and West Camp landing |
| 4 | Lantern Archipelago | Crossing route through the islands: northeast departure, long southeast survey leg, westbound southern sea trace, northeast overlook and western quay |
| 5 | Aurora Escarpment | Diagonal climb to a high southeast survey, return to a westward cut, northeast citadel inspection and landing on the actual height-30 northern terrace |
| 6 | Cinder Transit Works | Long eastbound supply cut, climb along the southern stacks, westbound return trench, central inspection and eastward approach to Service Camp |
| 7 | Summit of Quiet | South-to-north low pass, climb to the high summit survey, descent to an east-ridge trace, high northwest inspection and landing on the actual height-78 summit refuge |

A sector transfer is explicit through the shared menu/campaign interface. It
loads the next authored map into the same arena. It is not presented as flying
seamlessly through an unloaded neighbor. Finished sectors remain available for
free flight and optional discoveries.

The required new-sector route has five stages, with these substantive families:

- **Contour trace:** enter the marked beginning, remain within a five-cell
  corridor and maintain five to thirteen cells of conservative terrain
  clearance. Continue for at least 120 fixed ticks, accumulate a travel budget
  of at least 80% of the segment length by integrating forward speed, and reach
  at least 92% of the actual projected extent. The budget is speed/60 per tick;
  it is not an exact Euclidean displacement measurement. Backtracking or circling
  can add to it but cannot replace the endpoint requirement. Leaving the clearance
  band or corridor restarts the trace. The budget saturates at one segment length
  and the hold timer saturates at 65,535 ticks; extended circling cannot wrap either
  counter. Time spent hovering elsewhere cannot substitute for the flight.
- **High survey:** cross a genuine three-dimensional survey volume. Its
  altitude is authored relative to the actual map, including the summit climb.
- **Viewpoint inspection:** reach the five-cell inspection sphere, hover below
  0.5 cells/s horizontally and vertically, and face the indicated landmark
  within approximately 25 degrees for 90 consecutive ticks.
- **Landing:** approach a visible level pad, stop within its three-cell landing
  disc, reduce terrain clearance to at most 3.25 cells, and remain below
  0.5 cells/s horizontal speed with absolute vertical speed at most 0.5 cells/s
  in persistent hover for 45 ticks.
  Confirm with LAND/E. A fast fly-through or proximity at altitude cannot
  complete it.

New-course instruments show the required contour clearance or target altitude,
range where relevant, and inspection/landing hold progress. The objective strip
sits below the compass; it does not cover the direction cue. After taking off
from a completed pad, the large completion banner clears for free flight.

The craft eye is three cells above its ground contact datum. Thus a stable
touchdown normally reports clearance 3, not clearance 0.

## Ordinary controls and calm flight

A/D turns, W/S climbs or descends, Space toggles persistent cruise, Shift holds
a temporary brake, and +/- changes selected speed. New sectors support selected
speeds down to one cell/s. C recenters the view; it does not move the craft.
There is no roll, bob or camera shake by default.

Each scene starts with cruise selected and zero initial speed, then accelerates
gently along its departure heading. Space switches that cruise to hover; it is
not required to start the flight. After a pause or focus cancellation, the craft
resumes in hover, and a normal cruise toggle starts forward movement again.

With one touchscreen contact:

1. Drag the world left/right to turn and up/down to climb or descend.
2. Tap CRUISE to switch between cruise and persistent hover.
3. Use the existing SLOWER and FASTER footer regions to adjust speed.
4. Tap the small LAND region on the right of the world to establish hover or
   confirm a stable landing. It occupies native coordinates
   x=264…319, y=176…202. The evaluator scales and letterboxes those coordinates.
5. After establishing hover, use the same contact for descent. No second touch
   or simultaneous footer press is needed.
6. At an inspection, hold position and turn toward the compass cue until the
   progress advances. The compass continues to point into the real inspection
   sphere until the craft enters it, then changes to the landmark heading.

A rejected landing action leaves the craft where normal dynamics put it and
shows the landing conditions. The action never snaps to a pad. Gentle descent
onto the actual pad is supported; an excessive descent or terrain contact uses
the normal safe stop/recovery behavior. Climb or use the normal action/cruise
controls to leave a completed pad.

New courses separate acceleration and braking. Heading carries its fractional
turn remainder, preventing the old integer yaw-rate division from discarding
very slow steering. Position and presentation retain fixed-step interpolation.
Pause/focus cancellation revokes persistent cruise and resumes in stationary
hover. Frame preparation and row delivery never advance flight.

## Optional survey spires

Each new sector has two optional signal spires represented by real height and
material cells. Their golden feet and pale caps are visible geometry, not an
otherwise invisible trigger. A survey volume is centered thirteen cells above
the actual spire top. They may be visited during the route or after landing and
taking off again.

| Sector | First spire (x,z) | Second spire (x,z) |
| --- | --- | --- |
| Basalt Crown | 42,67 | 83,17 |
| Lantern Archipelago | 16,57 | 76,15 |
| Aurora Escarpment | 24,61 | 72,16 |
| Cinder Transit Works | 64,73 | 116,52 |
| Summit of Quiet | 22,50 | 90,107 |

These are optional per-visit discoveries. The shared campaign save retains
completed sector progress; this module does not claim persistent arbitrary
aircraft position, partly completed traces or optional-spire state after a scene
reload. A fresh scene reset starts its local challenges again.

## Renderer and resource decisions

The resident terrain remains 16,384 height bytes plus 8,192 packed material
bytes. The indexed image remains 76,800 bytes. The recovered native mode object
is 108,624 bytes, only 60 bytes above the predecessor. Read-only diagnostic
methods and authored constants do not add another map or image arena. Target
ELF/resource receipts, framework allocations, worker and loop stacks and two
5,120-byte DMA strips remain separate accounting categories.

Reference retains wide intermediate ray products. Balanced uses the equivalent
signed 32-bit products after bounding the admitted source lens and depth:
the maximum conservative product is 73,728×24,576 = 1,811,939,328, below INT32_MAX.
Both use scalar signed division. A real Xtensa disassembly found a direct
signed divide instruction; the older corrected-reciprocal helper needs a table
load, wide multiply/correction work and a larger instruction body. This is
instruction-shape evidence, not measured target cycles.

The reciprocal function remains a numerical research comparator. Neither
hosted reciprocal results nor a shorter function listing establishes physical
speed. The matched phase harness reports actual Reference/Balanced pixels,
counters and timing in rotating execution order. Fast retains explicitly
coarser depth sampling and can change pixels.

New terrain shading highlights real rises rather than adding a bright lip to
every sample of a flat floor. This reduces avoidable floor striping. Original
courses keep their old shading. New navigational brackets/diamonds/landing
glyphs are capped at 42 source pixels to keep near scenery readable. Their
centers represent actual world targets; unlike the original survey rings,
their displayed size is deliberately a bounded navigation symbol.

Pitch remains a true bounded perspective rotation through the indexed source
image, with an adaptive source lens and verified inverse mapping. It is not a
decorative horizon offset. The source keeps the original ±14-degree limit.
The independent camera study compares ordinary level/up/down poses with dense
pinhole rays through the same terrain field. It retains all measured
classification differences and identifies its different sampling workload.

### Rejected compact-column arena

The bounded storage study uses 64 color runs per column plus 32 raw-column
fallback slots. Its candidate storage is 49,296 bytes versus the indexed image's
76,800 bytes. Before the optional-spire follow-up, a real 480-frame study accepted
462 frames and refused 235 columns across 18 frames: the maximum was 84 runs
in a column and 62 raw columns in one frame. Accepted frames verified
35,481,600 source pixels exactly.

The same run measured median compact read-plus-hash cost of approximately
0.454 ms versus 0.088 ms for indexed reads, and approximately 0.048 ms additional
encoding. These are hosted observations from that run, not target FPS or a
same-frame end-to-end speedup. The prototype's simultaneous observed mode plus
research storage was 157,920 bytes; it did not actually remove the production
image while being measured.

That implementation is **NO-GO for production**: it can exhaust its capacity,
and random row decode adds computation and would require a safe rendering
fallback/ownership design. The real indexed image remains. Fresh CI regenerates
the study after each source change instead of recycling those earlier numbers.

## Reproduce controller, camera and performance evidence

The normal host/sanitizer build covers the preserved original witness and the
new route witnesses. Individual flight-only commands from the experiment root
are:

    g++ -std=c++17 -O2 -DTANGENT_ONLY=0 -I. -Ivendor/visions/include \
      common/engine.cpp aviator/aviator.cpp aviator/test_expedition.cpp \
      -o test-flight-keys

    g++ -std=c++17 -O2 -DTANGENT_ONLY=0 -I. -Ivendor/visions/include \
      common/engine.cpp aviator/aviator.cpp aviator/test_touch_expedition.cpp \
      -o test-flight-touch

    mkdir -p build/flight-traces
    ./test-flight-keys build/flight-traces
    ./test-flight-touch build/flight-traces

The ordinary keyboard witness uses the actual Engine key router. Its bounded
pilot includes a release tick before pressing a button again. The pointer
witness captures only one contact and alternates ordinary drag, release and tap
events. Both compare the actual Engine's pose and objective state against a
shadow driven solely by the exact ordinary input delivered through the router.
The shadow supplies read-only navigation cues; it cannot repair or teleport
the actual game.

Key CSV files are sector-3-keys.csv through sector-7-keys.csv, with
columns tick,x,y,throttle,held,pressed. The axes are -1, 0 or +1.
Pointer CSV files are sector-3-pointer.csv through sector-7-pointer.csv, with
columns tick,order,down,x,y,advance_us. Pointer rows with down 0/1 call the real
pointer entry point; down -1 advances the fixed clock by the recorded
microseconds. These traces replay through the browser controller boundary.
Initialize a selected scene with all keys released and one valid released pointer
sample before replaying: this matches the native witness and preserves the
normal scene-change release fence.

Generate the complete scoped native evidence, real films and atlas with:

    python aviator/run_expedition_evidence.py \
      --output build/aviator-expedition-evidence --emit-previews

Use a fresh empty output directory. The runner needs a C++17 compiler and
ffmpeg/libx264; PNG conversion and atlas assembly use Python's standard library.
It runs the optional-spire controller witness, a prolonged real-controller
contour-counter witness, the compact-column study, the independent camera study
and the matched eight-scene phase experiment. It records
five full keyboard journeys, a full single-contact journey, and sixty-frame/s
slow-yaw, pitch and idle probes directly from Engine RGB565 rows. Journey videos
are rendered every two fixed ticks at thirty frames/s from the sixty-Hz
simulation, with actual intermediate frames rather than frame duplication. Neither recording
cadence measures device refresh or elapsed human play.

Every film has a companion controls CSV and a .frames.csv trace. The frame trace
records actual position, altitude, heading, pitch, speed, clearance, yaw delta,
horizontal displacement, RGB565 frame hash and changed-pixel count. The summary
also reports repeated-frame runs. The one-pixel slow-turn probe checks that the
fixed-step heading keeps advancing; expected pixel quantization is measured,
not described as subpixel display output. The comparison buffer is a 153,600-byte
host-only recording allocation, never part of firmware.

The twenty-view atlas preserves native 320×240 pixels for each sector's opening,
high-survey pose, close contour exit and completed landing. Tight exit views
remain in the evidence even when nearby terrain fills most of the screen.
The remote preview log includes both broad survey and tight exit views.

The receipt binds Git head/tree, input hashes before and after execution,
compiler/host information, command results, output inventories and SHA-256s.
Write failures, encoder failures, incomplete routes and source drift fail the
runner. A movie is an illustration of the implementation; exact numerical and
pixel checks remain in the associated native witnesses. AVIATOR_EVIDENCE_SUMMARY
prints a compact source-bound receipt for the storage/camera/phase studies,
optional and prolonged routes, and movie metadata. Probe control-vector traces
are labelled separately from the complete keyboard/pointer replay witnesses.

## Evidence scope and disposition

The qualified 001 source and its exact archives stay separately preserved.
Their witnesses are not relabeled as this successor. After recovery from the
shared executor outage, new Actions builds re-executed the recovered source and
the keyboard-release correction; the final delivery must identify its own
exact source and receipts again after subsequent geometry additions.

The initial five course layouts were structurally too similar. Review prompted
the crossing archipelago route, diagonal high-mesa route, industrial out-and-back
and high summit-refuge sequence now in source. The first close markers were
also too large; they were bounded without hiding the world target. Both findings
are retained as development decisions rather than claims that the first visual
draft was final.

Source-bound review then identified a specific Basalt defect: its uniform
height-76 exterior wall filled the high-survey view as a nearly featureless
purple curtain. The new Basalt rim uses real two-cell terraces between heights
24 and 42, with cooler basalt lanes, warmer rock faces and clearer fog separation.
Only exterior cells outside the conservative craft footprint domain change;
the route interior remains identical. The other seven maps and opening mode
frames are frozen by hashes. The ordinary-input boundary tests still enforce
the explicit 4..123 sector coordinate limit. This is an authored bounded sector,
not a seamless flight window. The adverse frame and measured comparisons are
preserved in [the 8aa1e16 research checkpoint](evidence/8aa1e16-research-review.md).

Native mode size, hosted timing, WASM execution and peripheral doubles do not
establish physical free/minimum heap, displayed FPS, LCD color, touch feel,
worker high-water or DMA/input timing. Those physical gates remain NOT RUN until
the owner separately authorizes and performs board evaluation. No serial port,
board reset or flash operation is part of this work.

The source remains Experimental / Draft / HOLD. No merge, baseline promotion
or physical acceptance is implied. Original donor identities and notices remain
in NOTICE.md and the preserved shared vendor source manifest.
