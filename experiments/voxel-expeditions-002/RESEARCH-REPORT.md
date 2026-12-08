# Voxel Expeditions 002 — engineering and selection report

> Final software delivery: source `3a8515308dca8377aa9d3e894c9e65fe1e55ff52` is qualified by all 14 successor jobs and the preserved001 regression workflow. [DELIVERY.md](DELIVERY.md) is the authoritative final archive, current-host measurement and acceptance record. Historical measurements below remain attributed to their own sources and hosts; this evidence follow-up does not relabel their artifacts.

**Experimental / Draft / HOLD.** This report explains the implemented games,
representation decisions, measured research and remaining gates. Exact accepted
archive/source identities belong to [DELIVERY.md](DELIVERY.md). Results below
name their measured checkpoint; later changes must earn a fresh run.

## Scope and preserved authority

The successor builds on the actual 001 product, not the archived shore walker.
Its parent evidence commit is bbc8293f35d3035cc28ba1631884af53911c07aa
(tree 68c6e747cd3d9a570f9655adc0526e970a73049c). The old delivered binaries remain
bound to f6bffcf0a5f635e6dd6e3819a9bf587491f6a629
(tree eda7ee378e5e1bebbce38fc41a8dac0df15f140d). Source and archives are distinct
custody claims.

A fresh [lineage job](https://github.com/techrote/CYD-WANDERER/actions/runs/48175865742/job/147865586103)
at 8aa1e16ad5b86ed4f3f6ab8eedfe1a8a188a7eb2 checked all 19 protected baseline
files, all 299 predecessor files and their modes/bytes, original 004 compilation
against the pinned unchanged VISI0NS donor, current main/PR #1/PR #2 references,
and the original archive download. It preserved the 27 PR #1 files in a custody tar.
The contemporaneous refs remained main c6e517f8, PR #1 32f692c7, PR #2 bbc8293f.
No donor remote was written and no old candidate was rebuilt and relabeled.

The original 001 archive was independently downloaded as 21,984,892 bytes with
SHA256 36a4d19c2451d43b0931d10d0e0d094b647137adb38e5d10c5e6b5e93dc2f3d9.
Its browser ZIP remains 5,987,531 bytes, SHA256
a47d18f068ea409272cc2f93e3df74722985981c67628d4af3d940038dd47004;
firmware ZIP 16,180,575 bytes, SHA256
32c8c213c59e1cbb2f74350e14b79981f8214c3e530812d4d88d80fa5a7a8f0c.
The preserved001 strict verifier independently accepted both original inner ZIPs.
The audit does not treat historical COM measurements as successor evidence.

Exactly three specialists own flight, Sideworld and Mesa/platform research.
The parent owns contracts, integration, visual critique, independent comparison,
qualification and publication. The [recovery record](RECOVERY.md) explains the
local executor outage and newly identified durable recovery commits. Builds and
actual execution continued in Actions; that is separate from a local runtime claim.

## Games and spatial authority

### Aviator: terrain-relative expedition flight

The five new courses are authored 128×128 heightfields, each with a different
physical recipe: volcanic cut and refuge, separated islands/channels, high
mineral escarpment, solid industrial terraces and towers, and a large summit
massif. Each has five ordered challenges: a low contour, a high survey, another
contour, a stable inspection viewpoint and a real landing. Two optional mineral
spires per course extend free exploration after the required route.

The arcade craft has actual Q16 horizontal position, altitude, heading, selected
speed, forward and vertical velocity. New-course acceleration is gentler than
braking, and a sub-turn remainder removes the old integer yaw dead band at tiny
inputs. Hover and cruise are explicit control states. W/S or a vertical drag
commands thrust; this is not a lift/energy aircraft simulation. There is no
forced roll or bob. The new target line exposes altitude/range or contour
clearance and hold progress without hiding the compass.

Clearance uses a conservative 3×3 footprint. Each horizontal tick is at most 0.2
cells; intervening and destination footprints are checked before committing the
step. Boundaries stop cruise safely. Landings require the pad footprint, horizontal
speed below 0.5, low vertical speed, clearance at most 3.25, hover, 45 stable ticks
and an intentional action. A nearby fast pass cannot complete the stage.
Inspection requires the actual 3D volume, suitable heading and 90 settled ticks.
The compass changes to the inspection heading only inside that same volume.

Contour completion checks entry, clearance 5–13, lateral corridor, forward
extent, time and actual traveled distance. It is not a renamed proximity ring.
Distance and hold counters saturate. A 70,000-tick ordinary-key circling witness
at 8aa1e16 held the craft within 1.526438 cells of the contour entry; the hold
counter reached 65,535 without wrapping and traveled-distance evidence remained
bounded. It then completed the rest of the campaign and landed with zero contacts.
[Flight sources and detailed controls](aviator/README.md) retain the actual
conditions, fixtures and authoring limits.

A newly loaded course selects gentle cruise from zero speed; the first Space
press stops it. Pause/focus cancellation revokes cruise and requires deliberate
reacquisition. The single contact can steer and climb, then release for throttle,
hover or LAND. The retained keyboard/pointer pilots drive these actual
controller boundaries rather than editing position or objective flags.

### Sideworld: a long occupancy adventure

The successor spends memory on useful space: one 512×96 four-bit material arena,
24,576 bytes. The five new stages have 448–512-cell horizontal extent and 96-cell
vertical extent. This gives long traversal, real empty galleries, ceilings,
ladder shafts, upper decks, lower service routes, loops and backtracking.
The old 192×64 stages retain their original active bounds and frame identities.
There is no second resident stage buffer.

The adventure restores the Lantern Engine network across Glass Strata, Fungal
Aqueduct, Counterweight Works, Aurora Causeway and the final Lantern Engine
Vault. Across them are 11 required relays, five lever circuits and 16 optional
archives. Required counters include relays plus required circuit switches.
Archives are optional. The upper Aurora route is separately witnessed beside
its lower causeway route; the old Foundry service tunnel is retained.

Ladders and shallow water are explicit passable material classes, rather than
rendered holes backed by solid nonzero occupancy. Gates change the same grid
read by collision and rendering. A nearby unrestored lever consumes the
contextual action; otherwise it jumps or begins a climb. The ladder latch,
reversal, top dismount and cooldown are bounded. Checkpoints use reachable safe
support and preserve current-stage restored mechanisms on recovery.

Movement retains fixed-step acceleration, braking, coyote time, jump buffering,
small steps and substepped AABB collision. Touch uses one held direction and a
swipe with rearm hysteresis. A downwards ladder gesture begins in the world
above the footer, so the contact can move down without leaving the valid image.
No compulsory multitouch, moving platforms, general fluid simulation or
unbounded world mutation is introduced.

The new stage camera was raised after native visual critique: feet are framed
around 176 px instead of 140 px, revealing more overhead geometry. Legacy framing
is unchanged. Foreground geometry and background parallax use fractional camera
presentation. Decorative depth layers never affect collision. Calm is default.
The new top line exposes ladder/lever/route instructions directly on the device,
and the footer reads ACT/JUMP.

The first authored pass remained sparse in some mid-route captures. The tested
114f3f39 revision adds actual mineral canopies, fungal ceilings, shaft retaining
walls and inspection voids, causeway underside arches, and the final vault's
mezzanine lintels and suspended crystal crown. Gate openings preserve adjoining
ceilings and floors. All eleven route variants still complete, with 229,222
new-stage assertions. The parent inspected actual mid-route RGB565 captures,
including the mineral canopy, fungal gallery, Counterweight shaft and final crown.
[Stage routes and authoring](sideworld/README.md) describe landmarks and optional
paths without requiring the test pilot's coordinates.

### Mesa and the roofed cave

Relay Mesa retains its 32×32 terraced-column model and adds Copper Delta, Crown
Observatory and Signal Foundry. Each has four relays, return to camp, real ramp
and causeway choices, elevation constraints, gates and two archive sites.
The rover's height follows terrain. Keyboard steering is screen-relative; touch
picks a visible top from the actual displayed projection. Tap travel is direct,
not an invisible pathfinder around cliffs. The independent owner-map witness
checks depth ordering and rejects terrain hidden behind foreground surfaces.

Mesa gains a 120-byte row-range cache. It retains a full reference face walk and
checks pixels and counters independently. The original area remains a
regression route, not a new camera preset. [Mesa documentation](isometric/README.md)
describes circuit ordering and ordinary recovery.

The optional cave tangent uses a true 20×20×8 four-bit volume: 1,600 bytes.
Its 160×120 indexed projection uses 19,200 bytes and is expanded through row
output for native 320×240 review. A bounded DDA traverses actual occupied cells.
Roofs, pillars, overhangs and a turned route occlude properly; actor collision
uses the same volume. The ordinary InputRouter journey takes 2,307 fixed ticks
through 16 waypoints, collects two beacons and returns with zero contacts.

The cave is **GO for retained native research**, with mode storage 21,368 bytes.
Actual roof/turn/pillar captures and a 386-frame 10 Hz recording support that narrow
decision. It is visually a small blocky prototype. A target object compile is
arithmetic feasibility evidence, not a fourth linked firmware image, integrated
browser mode, general destructible voxel engine or physical qualification.

## Representation and resource selections

| Decision | Selected implementation | Rejected/deferred scope |
| --- | --- | --- |
| Larger flight expedition | Authored bounded sectors with explicit transfers | No seamless window/neighbor streaming claim; no second 24 KB terrain arena |
| Long Sideworld | One fixed packed arena with bounded active dimensions | No large RGB565 cache or unbounded asset decode |
| Flight view attitude | Bounded real perspective pitch transform; calm/no forced roll | Dense direct-ray replacement not admitted on unequal work/cost evidence |
| Flight image storage | 76,800-byte indexed projection | Smaller run/raw-column candidate failed adverse capacity |
| Sideworld Balanced | Rolling exact coverage samples | No equal-quality claim for Fast nearest sampling |
| Mesa Balanced | 120-byte row-face range cache | No universal tail improvement or automatic pathfinding claim |
| Device packaging | Three independent single-mode images | No unqualified combined firmware or mandatory fourth game |
| Persistent progress | 64-byte versioned journal, entrance resume, two verified NVS slots | No exact mid-flight/mid-jump resume or physical power-loss guarantee |

The active game has one simulation owner. Scene selection and progress import
are refused during a frame. Projection jobs join before row use; row jobs join
before strip submission and buffer reuse. The device retains two 5,120-byte DMA
strips and one mode arena. Tick/projection/row allocation witnesses report zero
hot-path allocations. The host/browser may own large frame buffers for display,
image comparison or encoding; those allocations are explicitly excluded from
firmware budgets.

At the measured 8aa1e16 target, actual linked resource descriptors gave:

| Image | Mode bytes | Engine bytes | Engine+DMA bytes | Engine+DMA+declared task stacks |
| --- | ---: | ---: | ---: | ---: |
| Aviator | 108,624| 108,992| 119,232| 131,520|
| Sideworld | 27,604| 27,916| 38,156| 50,444|
| Mesa | 10,512| 10,824| 21,064| 33,352|

The flight Engine includes 56 bytes for the new objective instrument line.
Static DRAM sections were 25,316 bytes per image and are reported separately;
the 384-byte touch queue is already in that static accounting. Worker and loop
stack declarations are 4,096 and 8,192 bytes. Allocator metadata, display/framework
objects, system tasks, free/minimum heap and measured stack high-water are not
deduced from these payload sums.

The target remains classic ESP32-2432S028R, 4 MB flash, no PSRAM, 240 MHz CPU,
40 MHz LCD SPI and the stock pinout/partition lane. A 153,600-byte full-frame
RGB565 payload alone needs 30.72 ms on 40 MHz SPI, about 32.55 payload-only frames/s.
Commands, DMA setup/waits, touch, rendering and other overhead lower achievable
displayed cadence. Fixed 60 Hz simulation remains independent.

## Measured rendering research

### Exact Sideworld rolling coverage

The retained kernel reuses adjacent bilinear coverage samples across a row.
It removes repeated occupancy/color work without introducing another resident
image or changing reference pixels. The comparison compiles baseline and
candidate separately from the same source, uses the same scene/pose/quality,
pins CPU affinity, warms both and rotates process order in ABBA groups.
Each scene has 256 measured samples per variant, with raw tails retained.
Eight warmup frames precede each process's retained measurements. The broader
twenty-scene laboratory also retains warmup and scene-reset records and reports
timer overhead. These are declared warm-process host measurements, not claims
of a flushed CPU-cache cold-start experiment.

At cdc8403 on Intel Xeon 6975P-C, g++ 13.3, baseline/candidate median render times
in microseconds were 2139.97/1198.75,2791.55/1769.72,2706.33/1772.33,
2224.32/1343.75 and 2759.95/1813.69. These are 34–44% median reductions at equal
pixels and 27,604-byte mode storage. At 8aa1e16, with new framing on AMD EPYC 9V45,
the within-run ratios were 1.722, 1.515, 1.558, 1.658 and 1.538.
Absolute times across those different CPUs are not a controlled comparison.
Final-world numbers belong to the final source receipt.
[The detailed comparison](sideworld/RENDERING-COMPARISON.md) retains order and tails.

The 8aa1e16 slow-camera trace has 300 actual 60 Hz samples at 1.2 cells/s.
Camera movement is 0.159973–0.422546 screen pixels per tick; each frame changes
189–903 pixels and no complete consecutive frame repeats. The six-frame contact
sheet and raw camera trace show actual motion, not an artificial scrolling image.
This establishes software interpolation behavior, not physical LCD feel.

### Mesa row cache

A separate before/after compilation compares 12 exact poses over four scenes
with 3,072 raw records. The 120-byte cache trades a little preparation work for
less row scanning. At 8aa1e16 on the measured host, median total ratios range
1.042–1.180. Three of 12 p99 totals worsen; the largest retained adverse example
is 712.144→855.681 microseconds. We keep the result because the typical work
reduction is exact and bounded, while reporting the tails instead of inventing
an explanation or a universal performance guarantee.
[Platform comparison](research/platform-review.md) links the full measured data.

### Aviator stepping, camera and storage

Reference retains the wide ray product. Balanced uses a proved signed 32-bit
product: maximum admitted ray magnitude 73,728 times depth 24,576 is
1,811,939,328, below INT32_MAX. Actual matched Reference/Balanced frames agree;
Fast changes depth sampling and quality explicitly. The corrected reciprocal
remains a research comparator rather than a presumed production speedup.

The 8aa1e16 flight study retained 3,456 phase records, 1,216 exact
Reference/Balanced frames and 1,197 frames changed by Fast. Median
Reference/Balanced totals are near parity on the measured x86 host, with some
Balanced cohorts slower. No broad host or Xtensa speedup is asserted.

Actual Xtensa compilation shows direct divide as a 16-byte helper with a quos
instruction, while the corrected reciprocal helper is 129 bytes with loads,
wide multiply pieces and corrections. Listing entries include padding/directives;
they are not executed cycle counts. The target assembly is useful feasibility
evidence but does not replace measurement on an authorized board.

The independent dense-ray study uses the real heightfield and ordinary
hover/climb/descent poses, 24 poses including pitch extremes. It classifies
1,688,648 stable pixels after a stated 1.5-unit geometry margin and 2-pixel
silhouette exclusion; 29 terrain and 273 sky disagreements remain.
The dense path does 185,698,018 samples. Its recorded 34–61 ms kernel time versus
roughly 0.34–0.51 ms reference prepare/rows/hash is explicitly different work,
not a like-for-like optimization benchmark. We retain the tested pitch transform.

The compressed-source experiment attempts 64 runs per column and 32 raw-column
fallback slots in 49,296 bytes, versus the production 76,800-byte indexed image.
Of 480 actual views, 462 fit; 18 refuse capacity. Maximum observed runs is 84
and raw columns needed is 62. It exactly decodes 35,481,600 accepted source pixels,
but 235 refused columns are retained evidence against production adoption.
On that measured host, indexed reads take 0.078775 ms median versus 0.360971 ms for
compact reads, plus 0.049362 ms encode. The observed full witness peak is 157,920
bytes because it keeps the actual production mode and candidate together.
**NO-GO**: capacity and ownership are not proved safe and decode adds work.

At 8aa1e16 the real 720-frame slow-turn probe has no zero-yaw step and no repeated
consecutive frame. Yaw steps are 0.000287533–0.000383496 radians. The 720-frame
idle probe has no pixel changes. Long identical runs at the end of complete
films are the intentionally stationary landing hold/tail, not omitted motion.
Each recording retains controller events, per-frame pose/clearance/pixel hashes,
changed-pixel counts and declared cadence.

## Final-world comparison checkpoint

The [114f3f39 native and media run](https://github.com/techrote/CYD-WANDERER/actions/runs/48179900408)
measured the composed Sideworld stages and revised Basalt terrain. This is a
named implementation checkpoint; the delivery receipt identifies the final
accepted source and archives. All fourteen jobs passed, including four fresh
extracted Linux/Windows browser runs. Their final comparison found 95 exact
frame/state cases and 13 exact native/browser opening captures.

Basalt's uniform height-76 perimeter was replaced only in the new course's
outer two-cell rim by stepped terrain in the 24–42 authored range. Its interior,
objective geometry and safe movement bounds remain fixed. A cool lane against
rust-colored faces improves material separation. Tests reconstruct the old
Basalt world, freeze the other seven world/frame identities, and exercise
ordinary high-speed approaches, boundary contacts and hover recovery.
The new SECTOR LIMIT / TERRAIN CONTACT cue lasts a bounded 90 ticks.

### Sideworld: current composed worlds

Same-source baseline and rolling kernels were separately compiled on Intel Xeon
6975P-C with g++ 13.3, pinned to CPU 0. Each row uses 256 samples per variant
under the retained ABBA process ordering. All pixels agree and mode storage
remains 27,604 bytes.

| Stage | Baseline median µs | Rolling median µs | Baseline p99 µs | Rolling p99 µs |
| --- | ---: | ---: | ---: | ---: |
| Glass Strata | 2,166.43 | 1,241.25 | 2,213.46 | 1,287.45 |
| Fungal Aqueduct | 2,764.46 | 1,746.13 | 2,828.15 | 1,835.76 |
| Counterweight Works | 2,682.06 | 1,703.30 | 2,747.47 | 1,757.59 |
| Aurora Causeway | 2,213.58 | 1,312.88 | 2,249.62 | 1,360.33 |
| Lantern Engine Vault | 2,727.00 | 1,742.39 | 2,884.06 | 1,802.49 |

These are approximately 36–43% median reductions in that matched host run.
The 300-sample slow-walk sequence retains camera deltas of
0.159973–0.422546 native pixels/tick and changes 288–1,736 pixels per frame
under the new composition, with no identical consecutive complete frames.
This rejects whole-frame freezes in the measured sequence. It does not prove
every layer moves uniformly or establish physical LCD comfort.

### Mesa and flight: current limits

The current Mesa comparison retains 3,072 raw records across twelve exact poses.
Median before/after ratios range 1.092–1.171. One p99 total worsens:
scene 2, pose 2 changes from 1,091.353 to 1,114.262 µs. The earlier adverse
8aa1e16 tails remain in the record; a later favorable run does not erase them.

Aviator retains 3,456 phase records, 1,216 exact Reference/Balanced frames and
1,197 explicitly changed Fast frames. Reference/Balanced remain near parity,
including slightly slower Balanced cohorts. The new geometry's dense-ray
comparison tests 1,687,601 stable pixels and 185,995,036 samples; the same
29 terrain and 273 sky classification disagreements remain. The compact-source
experiment still refuses 18 of 480 frames. Its current median indexed read is
0.078780 ms versus 0.376907 ms compact read plus 0.050616 ms encode. Neither
research path is promoted into the device.

All five complete flight key journeys and the representative single-contact
journey are captured at actual 30 fps from the 60 Hz C++ simulation.
They finish with zero contacts. The five required key routes take
2,703 / 3,939 / 4,023 / 3,964 / 3,589 fixed ticks: about 45–67 seconds each for
the informed automated pilot, including the recorder's two-second completed
landing hold and distinct from a person's exploration time.
Slow-turn, pitch and stationary probes retain 60 fps. Sideworld's retained
114f3f39 route excerpts are 7.533 and 9.533 seconds at 30 fps; they are not
complete journey movies. The final delivery identifies added full recordings
separately. Per-frame hashes and raw input traces accompany encoded previews.

## Qualification and delivery discipline

At 8aa1e16 the native Engine passes 25,003 checks; original Sideworld 83,294;
new Sideworld 227,838; Mesa expedition 1,975,947; progress 1,811;
Preferences-backed progress 33 plus transport 38; actual target adapter 74;
Sideworld touch 16,220; and cave 25,556. Flight core, complete key/pointer courses,
optional spires, malformed inputs, long contour saturation and conservative
boundary/collision paths have separate receipts. The actual ASan/UBSan/
float-cast lane also passes. The successful 114f3f39 Linux lane did not disable LeakSanitizer. Historical
limitations in the failed local runtime remain historical rather than being
attributed to this completed CI execution.

A new [actual thread lane](https://github.com/techrote/CYD-WANDERER/actions/runs/48177651418/job/147871854255)
at 4e01c8f7b9f122315881421e789b7967ebac064b runs one persistent native worker
with real simultaneous callbacks. Native and GCC ThreadSanitizer both execute
5,113 checks, 20 scenes, 180 frame pairs and 228 joined jobs, with identical
state, pixels and counters and no warning. This is actual thread evidence,
separate from peripheral doubles and physical FreeRTOS/DMA scheduling.

The real browser suite runs file URLs with offline contexts and embedded WASM.
At 8aa1e16 both Chromium and Firefox complete the original eight routes, all
new keyboard variants, all five landing pointer routes, the 11 new Sideworld
pointer variants and three new Mesa pointer routes. It exercises scaled LAND
input, menu/focus release fencing, progress import/export and rejection,
keyboard recording, real pointer recording with displayed-view phase, and the
interactive matched renderer comparison. Runtime HTTP, console and page errors
are gates. A long idle recording now receives a separate 216,000-tick boundary
and exact replay check.

Media production validates all three actual benchmark producers before copying
outputs: exact commit/tree, complete source hashes, source stability, raw output
bytes and hashes. A twelve-case disposable-copy test rejects stale or modified
measurements. The independent package reader binds nested producer receipts and
requires every selected raw measurement, report, log and patch. Deliberately
omitted native binaries and reconstructed comparator sources remain in the
native artifact.

Packaging is a separate operation from compilation. The producer requires
exact commit/tree/input/output receipts for web, firmware and generated media.
An independent reader freshly extracts both ZIPs, rejects unsafe/duplicate
members, checks complete manifests, Git ancestry/source inventories, donor
notices, embedded WASM, every generated media output, ELF/application
relationships, image checksums, partition constraints and explicit flash offsets.
Adversarial package, no-device flash guard and finalization drift checks remain
in CI. Windows extraction found a path-name bug and packaged replay execution
found a metadata-coordinate bug; both are recorded in [FAILURES.md](evidence/FAILURES.md),
with strict checks retained after correction.

Fresh Linux/Windows Chromium/Firefox runs must use the downloaded archive,
not the build staging folder. All 40 packaged replays must complete through
actual controllers. Cross-runtime decoded 320×240 pixels and deterministic state
are compared separately from compressed PNG byte identity. The accepted
delivery records exact ZIP names, bytes, SHA256, source/tree, artifact transfer
and exact-head CI. It cannot inherit a historical green run.

All physical acceptance remains **NOT RUN**. No serial port was opened, no
board reset or flash was performed, and historical port names establish neither
identity nor permission. [The practical evaluation guide](distribution/PHYSICAL-EVALUATION.md)
covers actual touch, motion feel, sustained displayed FPS, LCD appearance,
free/minimum heap, largest block, stack high-water, DMA/worker/input timing,
transitions, recovery, journal persistence and each game's usability.
