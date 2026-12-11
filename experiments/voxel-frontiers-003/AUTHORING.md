# Authoring Voxel Frontiers 004

The three games share a controller, fixed-step lifecycle and row output contract,
but retain distinct authoritative geometry. Add content to its own mode instead
of approximating every game with a heightfield.

## Spatial and input contracts

| Mode | Resident authority | Authored content | Required authoring witness |
| --- | --- | --- | --- |
| Aviator | 128×128 height and material field; Q16 position/altitude | Height recipes, ordered contour/survey/viewpoint/landing objectives and optional spires | Ordinary key and single-contact completion; footprint clearance; valid landing; reference pixels |
| Sideworld | One 512×96 packed four-bit occupancy arena; legacy stages retain their original active bounds | Terrain, actual empty galleries, ladders, water, switches, gates, relays and archives | Occupancy/render/collision agreement; main and optional route; touch rearm; checkpoint safety |
| Mesa | 32×32 terraced column field and bounded object state | Ramps, causeways, gates, relay circuits, archives and camp | Independent visible-top picking; keyboard and tap route; true height traversal |
| Roofed Atlas research | 32×32×12 four-bit occupancy; 160×120 indexed projection | Two elevations, bridge underside, swept ladders, shutter, instruments and archives | Independent ray oracle; collision; two ordinary-input orders; joined rows; journal validation |

Detailed mode guides are in aviator/AUTHORING.md, sideworld/AUTHORING.md and
isometric/README.md. Research representation and limits belong beside
research/volumetric. Keep all files under this isolated experiment. The
voxel-tangents-001 tree, original walker, Wanderer 004 and donor identities remain
immutable references.

## Common lifecycle

One Engine owns simulation and active mode storage. Tick authority runs at 60 Hz,
independent of presentation. Inputs are bounded and transition-fenced. A scene
load validates identity/capacity before replacing the mode. Frame preparation
and row workers finish synchronously; DMA strips have a single explicit borrower.
New code must not allocate during a tick, projection or row render.

The three default device images select one mode through TANGENT_ONLY. The optional
Roofed Atlas research environment links its own Session adapter and separate CAV3
Preferences namespace; it does not enlarge the three-game union. Host/browser
builds may select all modes, sharing one union arena. Browser RGBA conversion
storage is host-only. Do not introduce a device RGB565 framebuffer or another
large resident terrain cache without a measured and tested budget.

Quality labels have semantic force. Reference is the conservative comparison.
An exact optimization must agree on the same scene, seed, pose, interpolation
phase, output size and RGB565 pixels. A changed sampling path belongs in a
clearly stated quality mode. Preserve adversarial spans, guard words,
sequential/parallel joins and no-allocation checks.

## Progress and recovery

The 64-byte VEX2 payload has a version, explicit little-endian fields, bounded
mode/scene masks, settings, seeds, revision, reserved bytes and CRC32. Import
validates the complete record before mutation and is refused during an active
frame. The original stage resume contract remains entrance-based. The version-2 extension
at bytes 44–59 retains only Tideworks mechanisms, instruments, archives and a safe
checkpoint. Its version-1 compatibility export deliberately omits that extension.
All imports validate before mutation. The cave uses a separate CAV3 64-byte record.

Firmware's two-slot Preferences transport is bounded and per-mode. Tests use
the actual implementation with a peripheral double, including write/readback
failure, CRC rejection, fallback and mode mismatch. These are software evidence;
they are not physical flash or power-loss qualification.

## Adding a chapter

Author geometry first, then define objectives at reachable, visually legible
locations. Supply a route fixture that reads ordinary public navigation cues and
emits controller input. The fixture must not change position, terrain, objective
flags or checkpoint state. Include an alternate/optional route where that is
part of the stage design.

Run tools/build.py host and host --sanitize. Rebuild firmware with pinned
PlatformIO 6.1.18 and web with Emscripten 3.1.74. The browser suite drives the
compiled core through registered keyboard listeners and actual pointer routing.
Use real scaled pointer checks for new UI regions. Record full journeys with the
native source-bound generators; inspect mid-route views as well as openings.

Read the mode resource descriptor from each actual target ELF. Keep static
linker memory, mode/Engine storage, explicit DMA and task-stack payloads, and
unmeasured driver/allocator overhead separate. Do not infer target cycles or
display cadence from native benchmarks.

## Evidence and packaging

tools/build.py records production source inputs, exact Git commit/tree, compiler,
commands and output hashes. tools/build_media.py verifies the complete native
receipt before creating media. It separately verifies all phase, Sideworld and Mesa measurement producer receipts, including compiled benchmark sources and raw file hashes. Selected raw measurements are required in the browser archive; native comparator binaries remain in the native artifact. Generated media has a separate exact-source
receipt; it is not mislabeled as a committed original asset.

tools/package.py accepts only exact-candidate web/firmware/media receipts and
committed guide/notice bytes. tools/verify_packages.py independently extracts and
checks inventories, source trees, embedded WASM, ELF/application binding,
partitions, flash offsets and generated evidence. Package tests deliberately
damage each layer. Never relax a failed source or inventory check to make an
archive appear deliverable; correct the producer or stale input and rebuild.

The browser ZIP contains 000PLAY.bat, embedded WASM, controls, guide, replay
library and actual recordings. Firmware has separate mode directories with
bootloader, partitions, boot_app0, application, ELF/map, resources and explicit
verified-port tooling. Physical operation is excluded from this mission.

## Tideworks recipes and reversible validation

`sideworld/frontier_world.hpp` owns geometry and linked state. `floorAt` defines
physical cistern/apron changes. `apply` changes both west shutter openings, the east sluice, shallow-water
cells and the actual high bridge; never overwrite a ladder with water. The upper
clearance band is a deliberate route invariant, not a renderer mask. Every
checkpoint must be body-clear and supported in all four switch configurations.
The new test visits both returns through direct physics and the production
keyboard/single-contact dispatcher, verifies exact authority and rejects recovery.

Only close a mechanism if the resulting geometry leaves the entire player body
clear; otherwise restore the previous state and geometry. A complete restoration
requires mask 7 for instruments and switch mask 2 (bridge on, original flow).
Optional archive flags must never become mandatory gates. Keep all old scene
indices, geometry and completion predicates unchanged.

After that ending, the completion flag is a historical milestone. Reversible
hydraulics remain usable during continued exploration. A saved completed flag
requires all instruments and the outer Tideworks campaign-completed bit, but does
not require the mechanisms to stay forever in their ending configuration. Test
post-ending reversals and save/reload through ordinary controls as well as the
first completion.

## Roofed Atlas geometry and ordinary route cards

`cavern/cavern.cpp` owns four-bit 3D cells, body clearance/support, ladder sweeps,
DDA traversal and material ink. `cavern/fixtures.hpp` emits ordinary binary control
inputs from public status; it never writes position or progress. The west first
ladder and bridge need a genuine supporting slab at y=4. Enlarging the chamber
below must not erase it. Upper and lower paths occupy different y intervals at
the same x/z coordinates; preserve that geometry in independent oracles.

Keep the maximum DDA bound 96, finite-input checks and bounded world dimensions.
The current projection is 160×120 indexed pixels, expanded by row output to
320×240; it is not a full 320×240 ray count. Palette/face lighting and distance fog
are explicit. No hot-path allocation, unjoined worker or extra target image buffer
is introduced. `Session` owns production input routing, fixed-step time, frame
ownership and focus recovery. Its browser JavaScript supplies DOM acquisition and
presentation, not a substitute simulation.

`Cavern::prepare` and `Session::beginFrame` accept an optional acquisition-only
service callback and context. It runs exactly once after each four internal
rows, including the final row group. Session sets its frame fence before the
first ray; input dispatch, time advancement, pause, reset and journal import
remain rejected until presentation has joined and `endFrame` releases ownership.
The default null callback and serviced path must match every pixel and work
counter at the same pose. The 61,440-cell-work bound between callbacks is not a
hardware timing guarantee. Queue acquisition may happen there; dispatch and
durable journal writes belong after the completed presentation.

Ladder cancellation uses the existing signed direction byte: active states are
±1 and suspended states are ±2. Only active states advance height. Menu pause,
focus loss and invalid acquisition preserve suspended direction, and a fresh
neutral action resumes it only at the same ladder. Explicit vertical input with
Action overrides it. Repeated cancellation is idempotent; endpoints, checkpoint
recovery, reset and valid journal import clear it. The 64-byte journal never stores
an arbitrary mid-ladder position or this temporary intent. Keep the production
single-contact interruption and lifecycle matrix in `cavern/test_ladder_resume.cpp`.
Held Brake owns an overlapping Action tick. Active intent becomes suspended;
repeated Brake does not multiply it again. Pending intent blocks translation but
permits yaw and pitch, and only a fresh Action edge can resume or change direction.
The STOP/keyboard cases also check release with stale vertical/Action keys held.

Tideworks uses `frontier::atCamp` only for the scene8 ending announcement and its
current-location text. Its broader presentation bounds never alter the original
completion trigger, journal, occupied world or earlier scene overlays. Keep the
ordinary departure/return and exact continuation-caption pixel checks in
`sideworld/test_ending_presentation.cpp`.

`cavern/record_frontiers.cpp` records complete journeys using the production key
router. Its cave look-arounds are actual held turn/pitch keys with the brake held.
They alter real simulation time and are labelled separately from the shortest
qualification routes. The illustrated upper-first film also spends 120 ordinary
braked turn/look ticks orienting toward the camp doorway before its final inspect
action; the shortest route and production game behavior are unchanged. Frame hashes and control traces accompany encoded video.


## Hydraulic shutter recoverability

The diversion must matter physically: both lower and upper west openings share the
flow state, so the previous upper bypass is closed. The ordinary withheld-action
witness reaches the valve, declines diversion, tries walking/jumping through the
upper shutter, returns to operate the valve and then crosses. Action away from the
valve cannot close a shutter remotely.

The frontier record keeps its 16-byte extent; byte3 is recipe identity. Recipe1
(first published 003) remains readable. Its closed-west/eastern-checkpoint case
resumes at the west valve with all mechanism, instrument and archive flags intact.
Recipe2 rejects that impossible checkpoint combination and checks that an instrument
checkpoint has its matching instrument flag. A 24-case save-state matrix completes
every accepted/migrated case through production keyboard input, while separately
rejecting the eight impossible recipe2 cases. No position setter participates in
the post-load continuation.
