# Relay Mesa expeditions

**Experimental / Draft / HOLD.** Four authored terraced rover journeys share one
32×32 column arena. The original Relay Mesa remains scene 0; its geometry,
route and reference image behavior are protected independently in
the preserved experiments/voxel-tangents-001 directory. Three new districts develop actual traversal and relay
mechanisms rather than changing only a palette.

| Area | Navigation and goal |
| --- | --- |
| Relay Mesa | Original four-relay route, two western causeways, terrace ramps and return pad. |
| Copper Delta | Three real islands, deep impassable cuts, northern/southern loop choices and a ramp to the high eastern island. |
| Crown Observatory | Nested solid terraces. Both lower relays open the inner ramp; climb to the crown and return by the authored ramps. |
| Signal Foundry | Four separated industrial districts. Relay power lowers three solid causeway barriers in sequence; the southern district has an optional raised archive. |

Every area requires four relays and a deliberate return-pad survey. Each new
area also has two optional violet archive crystals. Survey near a crystal to
record it. Optional archives are in-stage discoveries; the shared versioned
save keeps completed stages and settings, not a partially explored arena or
the rover's live position. Resuming a selected stage starts it safely at camp.

## Ordinary controls and visibility

WASD/arrows drive relative to the screen, Space surveys, Shift stops, E returns
to the most recently restored relay, and the camera-recenter command moves
only the camera. A short world tap selects an actually visible terrain top and
drives directly toward it. It has no hidden pathfinder. A blocked straight line
stops; select the marked ramp or causeway. Footer STOP, SURVEY, CAMP and CENTER
all work with one contact. Pausing/focus cancellation discards the persistent
destination and velocity.

A tall foreground column may genuinely hide a road cell. Tapping a visible
road top farther along the same route can traverse behind it; the picker never
selects a hidden top through an occluding side. The full single-contact witness
uses exactly that path, with map-assisted public geometry/telemetry to choose
safe visible targets. This proves input/collision behavior, not unaided human
discoverability or physical touch acceptance.

The raised amber barriers are solid columns. Opening a barrier lowers it to its
causeway floor. A locked barrier cannot be climbed or occupied, and openings
occur away from the activating relay and checkpoint. This is a bounded gate
mechanism; there is no moving-platform carry or unsupported disappearing floor.

## Representation, renderer and resources

The authoritative world contains 1,024 height bytes and 1,024 material bytes.
Columns are solid from sea level to their tops. Ramps, cliffs, water cuts and
gate changes use those same arrays for movement, rendering and picking. This
representation cannot describe roofs, hollow bridges, stacked interiors or
caves; none are claimed.

The rover has a 0.42-cell footprint, bounded acceleration, at most one-height
climbing, two collision substeps per fixed 60 Hz tick, and no jumping. Rendering
interpolates the fixed-step rover and camera. Calm mode has no banking, bob or
look-ahead; ordinary mode adds only small velocity look-ahead.

There is no device framebuffer. The projected-column cache is 8,192 bytes.
The new conservative index ranges for 30 eight-row strips cost 120 bytes and
avoid scanning cached tiles which cannot affect those rows. They include
terrain sides and the full marker/rover upper extent. Reference recomputes
columns for each row; Balanced and Fast share the exact cache/range renderer.
Fast remains an explicitly identical Mesa alias. Native mode sizeof is 10,512
bytes; the final target ELF descriptor is the authority for the firmware ABI.

## Qualification and reproducibility

From the experiment root:

    g++ -std=c++17 -O2 -fno-fast-math -ffp-contract=off isometric/isometric.cpp isometric/test_expedition.cpp -o mesa-expeditions
    mkdir -p build/mesa-evidence
    ./mesa-expeditions build/mesa-evidence
    python isometric/run_cache_benchmark.py

The first witness covers all four ordinary analog routes, all four complete
binary-key routes through the real InputRouter, and all four complete
single-contact visible-top routes through that same router. It verifies every
gate opening, both optional archives, recovery, deterministic replay, exact
Reference/Balanced frames, and an independently implemented polygon painter
against every interactive picking pixel at the opening and each relay state.
The unchanged original test additionally retains partial spans/guard words,
hostile input, repeated resets and allocation interception.

Keyboard CSVs are generated in the output directory as
mesa-0-keyboard.csv through mesa-3-keyboard.csv. Values are actual binary
directions and key-derived button edges, not pose setters. The original core
route uses 2,027 ticks; the new analog routes use 3,162 / 4,350 / 2,583 ticks.
Map-assisted keyboard routes use 2,034 / 3,138 / 4,333 / 2,557 ticks. These are
fixed simulation ticks, not an elapsed interactive-duration measurement.
The archive field is a bitmask: 3 means both optional archives were found.

The independent cache benchmark rebuilds a comparator by removing only the
retained 120-byte range patch, interleaves process order ABBA/BAAB, warms each
of 12 matched poses, records preparation and complete raster separately, and
checks every actual frame hash outside the timers. It records median/p95/p99,
source hashes, compiler/CPU, raw samples and the reversible patch. All timings
are host computation; they exclude LCD/DMA and do not establish device FPS.

## Actual motion recordings

capture_expedition.cpp replays the binary key CSV through InputRouter again,
verifies every resulting state, and emits actual RGB565-derived RGB24 rows.
Example after building the native witness:

    g++ -std=c++17 -O2 -fno-fast-math -ffp-contract=off isometric/isometric.cpp isometric/capture_expedition.cpp -o mesa-capture
    ./mesa-capture 1 build/mesa-evidence/mesa-1-keyboard.csv build/mesa-evidence/mesa-1-frames.jsonl | ffmpeg -f rawvideo -pixel_format rgb24 -video_size 320x240 -framerate 10 -i - -c:v libx264 -pix_fmt yuv420p mesa-delta.mp4

One frame is sampled every six 60 Hz ticks. The movie is a viewing artifact;
the trace records native RGB565 hashes. Physical displayed cadence, slow-motion
comfort, LCD orientation/appearance and touch feel remain NOT RUN.

## Retained adverse findings

A one-cell-at-a-time tap pilot correctly failed where a foreground pillar hid
its next cell. The completed pilot selects a farther actually visible safe
target; hidden-surface rejection remains unchanged. During development the
shared scratch disk filled and truncated the final source tail during an
optional optimization write. The complete tail was restored from the recorded
implementation and strict compilation plus all routes/picking checks passed.
A subsequent executor outage required recovery from immutable 001 source and
recorded edits through Git objects. Final source and packages therefore require
fresh CI; inaccessible temporary benchmark files are not final delivery evidence.

No board, serial port, reset, flashing or physical timing operation is performed
by these tools. The common adapter's separate two-strip DMA/worker ownership
tests and ELF/map receipts remain independent obligations.
