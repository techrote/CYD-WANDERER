# Authoring Voxel Aviator sectors

This guide describes the implemented 002 representation and its qualification
obligations. It does not authorize edits to 001, the archived walker/VISI0NS
lineage or the read-only donor repositories.

## Spatial and lifetime contract

One selected Aviator owns one 128×128 array of unsigned height bytes and one
128×128 array of four-bit materials, plus one 320×240 indexed projection image.
Every heightfield cell is solid below its stored height. Floors, mesas, islands,
pylons, pads and buildings are therefore actual geometry. Hollow roofs, caves,
overhangs and traversable bridge undersides are outside this representation.

World generation occurs during a deliberate scene reset/transfer, before the
new scene is presented. No generation or allocation runs in tick, prepare or row
delivery. The source owns every array at fixed capacity. Projection work joins
before overlays or row presentation; the mode never borrows a DMA strip.

The simulation uses Q16 positions, altitude and velocities at 60 Hz. Heading
uses 65,536 units per turn and carries a fractional per-tick remainder in the new
sectors. Terrain clearance uses the conservative one-third-cell footprint.
Renderer, survey detection, clearance and optional geometry read the same field.

## Where the authored data lives

The Aviator source keeps the following small constants:

| Data | Role |
| --- | --- |
| Sectors | Five fixed sector plans: departure, five objectives and viewpoint landmark |
| DiscoverySites | Two optional physical signal-spire locations for each new sector |
| MaterialColors, FogColors, SkyTop, SkyHorizon | Course palettes and atmospheric color tables |
| SceneCount and OriginalSceneCount | Eight total scenes, with the three original indices protected |
| buildExpeditionWorld | Real geometry for each new sector and controlled route cuts |
| sceneName and sceneBrief | Visible titles and concise operator direction |

Reset selects cruise with zero initial speed. The new craft accelerates along
the authored departure heading immediately when fixed updates begin. Do not
write an operator instruction to press Space to start: Space initially switches
to hover. Scene entry and pause-resume are different contracts; cancellation
resumes in hover.

A sector plan contains a start x/z and five Gate records. Each record has x/z,
an altitude offset initially relative to its local terrain, marker radius,
challenge kind, optional contour-entry x/z and an inspection heading. Generation
converts the altitude offset to an absolute altitude, computes the contour length
once and computes viewpoint direction from the authored landmark.

The implemented new-stage sequence is contour, survey, contour, viewpoint,
landing. Route geometry and altitude are deliberately varied within that
sequence. Keep the landing last unless the completion/state contract is
explicitly extended and tested.

## Geometry design rules

Keep authored coordinates inside the conservative world limits, x/z 4…123,
with extra room for turns, a one-third-cell craft footprint and safe recovery.
Basalt alone uses a low stepped outer rim after an actual survey-view review
found that its former flat height-76 curtain hid all skyline relief. That rim
changes only cells x<3, x>124, z<3 or z>124, uses two-cell height steps in 24..42,
and remains in the same authoritative height/material field. Its regression
reconstructs the former rim in a read-only hash calculation, proving every
interior cell is unchanged, and independently freezes the other seven worlds.
Do not copy a uniform tall border into a new course without viewing it from
its actual objective altitudes.

The rendered perimeter and world-boundary stop are deliberate sector limits;
there is no coordinate wrap.

Keep terrain heights at or below 96. The craft's admitted altitude ceiling is
112, so a high survey must still leave room for the actual footprint and its
required sphere/clearance. For the current summit, the high survey is altitude
98 and the final refuge is terrain height 78, with touchdown eye altitude 81.

Do not flatten every route through its dramatic landmark. In Summit of Quiet,
only the two low contour legs are cut; the central massif remains tall and the
survey requires a real climb. The other sectors use the same authoritative
route-cut helper for recognizable ravines, sea channels or supply trenches.
Always inspect the resulting heightfield and render it from the actual route.

A landing pad has an actual level 13×13 footprint. Its marked central region
and the three-cell landing disc sit well inside that level terrain. A decorative
cross over uneven terrain is insufficient. The world-generation code and
ordinary approach witness must agree about its actual height.

Optional spires occupy three by three terrain cells. Their center is six cells
above their immediate foot. The pale cap and golden foot provide a visible
reason to explore. Keep these structures off the required path and verify
both that the main route still completes and that a pilot can reach each
optional survey sphere with ordinary controls.

## Challenge contracts

### Contour

The first entry is an actual four-cell horizontal disc around the authored
entry x/z, with a clearance between five and thirteen cells. Once entered, the
craft must remain inside a corridor with lateral half-width five cells and
longitudinal allowance four cells beyond each endpoint. This is a rectangular
admission test, not a rounded capsule. Dropping below the minimum clearance,
climbing above its maximum, or leaving the corridor restarts the attempt.

Completion also needs 120 ticks, a speed-integrated travel budget of at least
80% of the segment length and actual projection to at least 92% of the segment.
The budget accumulates forward speed/60 per tick and saturates at one segment
length. It is not exact Euclidean displacement and does not require monotonic
progress: backtracking or circling can add to the budget, while the independent
projected-position requirement still forces arrival near the endpoint.

The marker changes from the entrance to the segment's end after arming. Keep
both ends visually readable and leave enough room for the required turn. Long
industrial traces and the northbound/southbound mountain traces should be
tested in both normal and calm rendering.

### Viewpoint

The pilot must be within a five-cell sphere, below 0.5 cells/s horizontal and
vertical speed and within approximately 25 degrees of the landmark heading.
Ninety consecutive qualifying ticks complete the inspection. A fly-through
does not count.

Choose a real visible landmark worth viewing. Do not point the inspection
toward an arbitrary blank boundary. Check the image while actually facing the
landmark from the inspection position, with both Reference and Balanced.

### Landing

The craft must hover inside the three-cell pad disc, at clearance no greater
than 3.25, with horizontal speed below 0.5 cells/s and absolute vertical speed
at most 0.5 cells/s. After 45 stable
ticks, LAND/E confirms it. Terrain contact, braking and the confirmation are
separate operations. A rejected confirmation may establish hover but cannot
move the craft or award the objective.

The on-screen LAND action and cruise toggle let a single contact establish
hover and then move to a descent drag. Preserve that sequence. A new mechanic
must not require one finger on a footer brake while another steers.

## Qualification workflow

Use a new scene index; preserve the original three indices, maps and reference
outputs. Update all table extents together. A SceneCount change without matching
world plans, palettes and names is an error. The shared campaign's bounded
completion mask must also admit the new count.

Run the standard host and sanitizer lanes, then the real key and single-contact
witnesses. Both pilots must drive Engine key/pointer boundaries. It is not
acceptable to pass a route by assigning pose, collected bits or a checkpoint.
The read-only guidance methods may inform a pilot, but the actual visible
markers and operator instructions still need independent review.

The following source-driven witnesses serve different purposes:

| Witness | What it checks |
| --- | --- |
| test_aviator | All courses, deterministic replay, footprint invariant, spans/guards, numerical division, allocation interception and original reference parity |
| test_expedition | Every new required route through actual Engine keys, release rearm, stable landing and takeoff |
| test_touch_expedition | Every new route with one captured pointer, ordinary releases, cruise and LAND taps |
| test_discoveries | Actual campaigns followed by both optional spires through Engine keys |
| test_parallel | Persistent second native thread, joined lifetime and exact state/counter/pixel parity across all eight scenes |
| inspect_storage | Bounded compact-column alternative, explicit capacity refusals and decode cost |
| inspect_camera | Independent dense pinhole rays at real level/up/down poses; retained geometry disagreements |
| bench_expedition | Matched phase timing, rotating order and exact Reference/Balanced output |
| record_expedition | Actual Engine RGB565 movies/stills with normal controller inputs, slow yaw, pitch and idle |

The evidence runner builds these scoped research/capture tools and produces
lossless PNGs, movies, raw CSVs and exact-source receipts. Keep its output
directory empty at the start so prior-source artifacts cannot be silently mixed
into a new receipt.

Review actual route footage, not only opening frames. Confirm the new sector
has recognizable landmarks, meaningful altitude changes, a legible return or
landing approach and calm low-speed motion. A shorter optimal automated route
does not establish elapsed human play time. Record fixed ticks and simulation
rate explicitly.

## Performance and memory changes

Reference must remain a useful comparator. If an optimization claims exactness,
compare all pixels, counters and authoritative state under matched scene/input,
including pitch extremes, low altitude and new-sector objects. A change in
sample spacing or navigation-symbol size is a quality/design change and needs
its own description.

The current narrow ray products are justified by the admitted minimum source
focal length and maximum depth. Revisit that proof before widening the view,
increasing the horizon distance or adding banking. Do not silently extend a
range past its signed 32-bit product bound.

The compact-column arena is retained as a NO-GO study. It has measurable
storage savings in the isolated representation but real capacity failures and
higher row-decode cost. Never fall back by allocating a second full image in
the hot path or by reusing a buffer while a worker/DMA borrower still owns it.

Run the pinned classic ESP32 builds after any meaningful core change and inspect
actual ELF/map/app receipts. Hosted milliseconds, source-level array sums and
assembly inspection do not prove runtime heap, physical display throughput,
DMA behavior, touch usability or board acceptance. No authoring or qualification
command here opens a serial port or authorizes a physical operation.
