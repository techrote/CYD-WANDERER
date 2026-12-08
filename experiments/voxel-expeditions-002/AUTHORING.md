# Authoring and extending the expeditions

The three games share a controller, fixed-step lifecycle and row output contract,
but retain distinct authoritative geometry. Add content to its own mode instead
of approximating every game with a heightfield.

## Spatial and input contracts

| Mode | Resident authority | Authored content | Required authoring witness |
| --- | --- | --- | --- |
| Aviator | 128×128 height and material field; Q16 position/altitude | Height recipes, ordered contour/survey/viewpoint/landing objectives and optional spires | Ordinary key and single-contact completion; footprint clearance; valid landing; reference pixels |
| Sideworld | One 512×96 packed four-bit occupancy arena; legacy stages retain their original active bounds | Terrain, actual empty galleries, ladders, water, switches, gates, relays and archives | Occupancy/render/collision agreement; main and optional route; touch rearm; checkpoint safety |
| Mesa | 32×32 terraced column field and bounded object state | Ramps, causeways, gates, relay circuits, archives and camp | Independent visible-top picking; keyboard and tap route; true height traversal |
| Cave research | 20×20×8 four-bit occupancy; 160×120 indexed projection | Roofed chamber, turn, pillars, loop and two beacons | Independent occupancy/ray oracle; ordinary-input traversal, collision and recovery |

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

The device defaults to one mode per image through TANGENT_ONLY. Host/browser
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
frame. Persistent resume means stage entrance; in-stage checkpoint semantics
remain owned by the mode. Optional discoveries are current-visit state.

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
