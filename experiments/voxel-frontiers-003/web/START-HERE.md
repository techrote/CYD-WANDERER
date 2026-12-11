# Frontier Lab — controls, routes and journals


## New in 004: Crown Return

The restored eastern pump opens a physical shutter on the high western return.
From the pump loft, follow the mint floor line across the upper gallery, pass the
rainwell balcony and descend the original camp ladder. The lower return remains
available and holds a separate optional archive. The 64-byte journals, exported
progress formats and CAV3 device namespace remain compatible with final 003.
Rendering and service changes do not establish physical performance acceptance.

**Voxel Frontiers 004 · Experimental / Draft / HOLD**

Extract the complete package. Double-click **000PLAY.bat** on Windows, or open
**index.html** on Linux. Firefox is a first-class target. Both the main evaluator
and the cave run compiled C++/WASM offline. No installation, server or asset
fetch is needed. The main page links directly to both new experiences; the field
recordings show actual implementation output.

## Tideworks Return — a hydraulic return expedition

Choose **Enter Tideworks** on the front page, or Sideworld stage 9. A/D or arrows
walk, Space operates a nearby valve or starts a ladder/jump, and W/S specifies
ladder direction. With one contact, hold LEFT/RIGHT in the footer; swipe upward
from that held region to jump. Releasing and tapping ACTION operates a mechanism
or a ladder. E/checkpoint recovery is a deliberate fallback, not part of either
qualified ordinary route.

The west valve on the upper cistern gallery sends water east. This opens both the
west lower sluice and its upper hydraulic shutter, and closes the east lower sluice. The wheelhouse valve at the
eastern lower station raises the high middle bridge. A second use reverses either
mechanism. The scene changes both its drawn water/lamps and its actual collision
geometry. A closure overlapping the player is refused.

A complete high-route journey proceeds as follows:

1. Walk right to the first ladder and climb to the cistern gallery. Inspect the
   archive and use the west flow valve; the west lower sluice opens.
2. Continue east across the gallery. The missing middle span drops to the lower
   service floor. Inspect the central instrument and the nearby archive.
3. Climb the next ladder, cross the upper wheelhouse and inspect the high instrument.
   Jump across ladder openings if crossing the gallery instead of descending.
4. Continue east, descend naturally beyond the gallery, raise the bridge at the
   wheelhouse valve and inspect the eastern instrument.
5. Return to the east ladder and climb. Cross the restored middle span, return
   to the cistern valve and restore the original westward flow.
6. Return left to the entrance camp. Three instruments, the restored bridge and
   original flow direction complete the expedition. Archives are optional.

A legitimate alternate return descends from the eastern gallery and traverses
the lower service route through the still-open west sluice, then climbs the
western ladder to restore the valve. Both routes collect all four archives in
the supplied demonstrations; neither requires recovery or a position setter.

The lower route crosses a stepped cistern depression and a raised apron. The
upper aqueduct is a genuine alternative over these occupied terrain forms.
The cistern gauge, central counterweight and eastern wheelhouse are landmarks;
valve/bridge state is also visible in the environment. The four-part restoration
counter comprises three instruments and the raised bridge; archives are separate.

## Tideworks persistence and compatibility

The same 64-byte VEX2 journal uses version 2 only when a 003 frontier record is
present. It preserves all old completion bits, settings and seeds, plus Tideworks
instruments, reversible mechanism state, archives and a validated safe checkpoint.
Reloading resumes at that checkpoint, not at an arbitrary midair position.
Changing games retains Tideworks progress. Restart explicitly clears this
expedition and requires confirmation after progress exists in the browser. The
on-canvas menu requires a second deliberate tap; Resume, another menu action or
focus loss cancels the pending restart without replacing the journal.

Completion remains a historical milestone when you continue exploring. You may
reverse either valve after the ending, save, reload and continue in that changed
landscape. The restored instruments, archive discoveries and completed-campaign
record remain intact; the initial ending still requires the restored bridge,
original flow and return to camp.
The ending panel appears at camp and tells you to move to continue exploring.
Leaving camp clears that panel; returning shows it again. Away from camp, the
objective reports free exploration or the nearby valve's current action.

Old 002 version-1 journals import directly. The first published 003 recipe is also
accepted. If that earlier recipe saved an eastern checkpoint while west flow was
closed, the new recipe resumes safely at the west valve, preserving all restoration
and archive flags. Newly written recipe-2 records reject that unreachable combination
instead of silently placing a player behind closed shutters. A completed 002 Sideworld campaign
continues into Tideworks. **Export progress** retains everything for 003;
**002 compatibility** deliberately removes the new record and ninth-stage bit,
mapping the active ninth stage to the last supported 002 stage. Keep the regular
003 export before using that compatibility copy. The original 002 browser storage
key is only read as a migration fallback and is never overwritten by 003.

## The Roofed Atlas — real volume and two elevations

Open **Explore The Roofed Atlas** from the front page. This is a separate playable
native/WASM research game. A separately packaged CYD research image is also
available for explicit owner evaluation; its physical timing, heap margin and
touchscreen acceptance remain unrun.
Its world contains a low field camp, a vaulted mineral nave, a roofed high bridge,
a lower eastern pump chamber, a loft, and a western return tunnel.

| Action | Keyboard | One contact |
| --- | --- | --- |
| Turn, retaining heading on release | A/D or left/right | Hold inside world and drag horizontally |
| Forward / reverse | W/S or up/down | Drag upward / downward from contact origin |
| Stop horizontal travel | Shift, or release the travel keys | STOP footer, or release the world contact |
| Suspend an automatic ladder | Shift | Hold STOP footer |
| Look up / down | + / − | LOOK UP / LOOK DOWN footer |
| Use instrument or ladder | Space | INSPECT footer |
| Select ladder direction deliberately | W+Space up, S+Space down | At an endpoint, INSPECT selects the other floor |
| Resume an interrupted ladder | Fresh Space; W/S+Space may override | Fresh RESUME UP / RESUME DOWN contact retains the interrupted direction |
| Level view | C | MENU → LEVEL VIEW |
| Return to last instrument | E | MENU → RETURN CHECKPOINT |
| Cruise speed | Browser slider, 0.6–3.0 cells/second | MENU → CRUISE SPEED cycles settings |
| Pause and controls | Escape; controls button | MENU → CONTROLS |

Horizontal steering remains available after a pitch adjustment. A ladder carries
the body continuously through a swept column; the player can turn and look while
climbing. Releasing the original INSPECT contact or Space does not stop that
automatic transition. STOP/Shift, menu pause, focus loss or invalid touch acquisition stop movement and
retain the interrupted ladder direction. Returning focus or closing the menu
never restarts climbing. Release stale input, then use a fresh INSPECT contact
or Space to continue; the footer shows RESUME UP or RESUME DOWN. W/S+Space can
deliberately choose the other direction. Arrival at an endpoint, checkpoint
recovery, reset or journal import clears the temporary climbing intent.
STOP takes priority when INSPECT is pressed in the same tick. Releasing STOP,
or continuing to hold an earlier INSPECT, cannot resume the ladder. Turning and
looking remain available while suspended; travel stays fixed at the ladder.
Stationary inspection does not recenter the view. The real volume blocks the
body and rays at roofs, bridge undersides, supports and walls.

For an upper-first journey, cross camp to the western ladder, climb and follow
the high bridge into the nave. Inspect the amber high regulator. Its restoration
opens the western lower shutter. Take the eastern bridge ladder down and inspect
the lower mineral instrument. Follow the east tunnel to the pump, inspect it,
and optionally climb the third ladder into the archive loft. Return through the
long western lower gallery, collect the optional archive, follow the now-open
shutter tunnel to the mint camp tile and inspect to conclude.

A lower-first route follows camp's east doorway and low tunnel beneath the bridge
to the mineral instrument before climbing the eastern ladder to the regulator.
Both restoration orders work. The two optional archives add context but do not
gate completion. Completion leaves the volume open for exploration.

The cave's independent 64-byte CAV3 journal retains instruments, archives, speed
and a safe instrument checkpoint. Export/import is separate from the three-game
journal. Invalid data is rejected without changing the live game. In the browser,
an invalid stored journal is preserved and blocks automatic overwrite until valid import
or deliberate restart. Browser restart asks for confirmation after progress;
the in-image menu requires a second deliberate tap. A cancelled restart retains
the previous journal exactly.

## Retained campaigns and controls

The following established guides remain applicable to the original three modes.
Their earlier campaign completion rules are preserved. In 003, Sideworld's new
Tideworks checkpoint persistence is the exception to the old entrance-only resume
contract described below.

## First flight

Start Voxel Aviator's **Basalt Crown**. A newly loaded course departs in gentle
cruise. Press Space or tap CRUISE to hover while you read the route; press again
to resume. A/D turn; W/S climb and descend. With one touch, hold inside the world and drag
sideways to turn or vertically to climb/descend. Release and tap CRUISE to hover.
The craft retains real position and altitude when stopped.

Follow the mint navigation cue and the objective line inside the image. The
flight line reports target altitude, contour clearance/range, or inspection and
landing hold time; the compass remains separately visible above it.
New flights combine a contour leg, a high survey volume, a second contour leg,
a sustained inspection viewpoint and a final landing. A contour leg needs travel along its actual
corridor with acceptable clearance; merely touching the end is insufficient.
The inspection needs a stable view for 90 simulation ticks. At the final site,
hover, descend gently and settle. **LAND / E** confirms only after the craft is
inside the landing footprint with clearance at most 3.25 world units, horizontal
speed below 0.5 and sufficiently low vertical speed, held steadily for 45 ticks.
A proximity pass does not count as a landing.

| Action | Keyboard | One contact |
| --- | --- | --- |
| Heading | A/D or left/right | Drag sideways from the initial world contact |
| Climb / descend | W/S or up/down | Drag upward / downward |
| Cruise / hover | Space | Tap CRUISE |
| Brake while held | Shift | Hold HOVER |
| Throttle setting | + / − | Hold FASTER / SLOWER |
| Landing confirmation | E | Tap LAND |
| Settle view | C | Release steering to let pitch settle |

The HUD reports heading, altitude, speed and conservative footprint clearance.
Heading zero points along +Z; 90 degrees points along +X. The survey craft has
vertical thrust. It has no claimed aerodynamic lift, stall or glide model.
Pitch rotates the real view within ±14 degrees. There is no forced banking or bob.

| New course | Physical route and character |
| --- | --- |
| Basalt Crown | A deep volcanic cut, stepped ridges and a refuge approach |
| Lantern Archipelago | Island channels, open water and separated landing terrain |
| Aurora Escarpment | Tall mineral walls and an elevated inspection |
| Cinder Transit Works | Industrial terraces, solid towers and a lower transit cut |
| Summit of Quiet | A large stepped massif, high survey and substantial altitude changes before refuge landing |

Each new course also has two optional discoverable mineral spires. Their visit
count belongs to the current visit. It is separate from required campaign progress.
The original Amber Rift Airways, Crystal Tidelands and Foundry Skyline retain
their five free-order survey volumes.

A terrain contact stops cruise conservatively. Climb or turn while hovering,
then deliberately resume. Pause or focus loss returns flight to safe hover.
Completion leaves free flight available. These are bounded 128×128 heightfields;
they cannot contain a traversable hollow roof or bridge underside.

## Sideworld exploration

Continue expedition starts **Glass Strata**. Walk with A/D or the LEFT/RIGHT
footer. Space jumps or operates a nearby unrestored lever; the new footer reads
ACT/JUMP. Shift gives precision walking. On touch, keep one directional contact held and swipe up
about 18 game pixels to jump. Return close to the original contact height to rearm
before the next swipe. Holding high does not repeatedly retrigger jumps.

Ladders are explicitly passable climbing material. At a ladder, hold the climb
input to ascend; W/S also gives vertical intent. An upward directional touch
gesture can maintain climbing with the same contact. Use the dedicated jump
control from rest. **E / RECOVER** returns to a safe checkpoint while preserving
the current stage's recovered relays and mechanisms. Restart starts the stage
again.

| New stage | What changes the route |
| --- | --- |
| Glass Strata | A long mineral cut, upper switch gallery and backtracking archive |
| Fungal Aqueduct | Real vaulted ceilings, a tall ladder and passable shallow water |
| Counterweight Works | A tall shaft, upper machinery deck and alternate ladder |
| Aurora Causeway | Broken upper crossings with a complete lower service route |
| Lantern Engine Vault | Two gated mezzanine loops and a final relay chamber |

The new maps are 448–512 cells wide and 96 cells high. They contain 11 required
relays, five lever circuits and 16 optional archives across the campaign. Read
the nearby mechanism cues; gates change the same occupancy used by rendering and
collision. Water and ladders are tested passable classes. Decorative backgrounds
never affect collision. The top objective line provides nearby ladder, relay and lever cues. The game
does not implement moving platforms or general fluid simulation.

The original Prism Cut, Mycelial Vault and Relay Foundry remain available.
Foundry's complete lower service tunnel is still a supported ordinary route.
Small steps, coyote time, buffered jumps and substepped collision soften timing
without removing real walls, roofs or empty gaps. Calm presentation suppresses
independent background drift. New stages retain fractional camera and material
coverage during slow movement.

## Relay Mesa

Restore four relays, explore the optional archive sites, then return to camp and
survey to finish. The original area remains available beside **Copper Delta**,
**Crown Observatory** and **Signal Foundry**.

Use WASD/arrows for screen-relative steering. Space surveys; Shift stops;
E returns to camp; C centers the camera. With touch, tap a visible terrain top
to set a direct destination, tap SURVEY at a relay, STOP to cancel or CAMP to
recover. A drag does not become a tap destination.

Tap travel does not automatically find a route around cliffs. Choose ramps and
causeways. Restored networks open real gates in the new areas. Foreground sides
can occlude remote terrain, and invisible tops cannot be selected through them.
The rover's height follows the traversable column surface; this remains an
oblique column world rather than arbitrary 3D occupancy.

## Pause, restart and progress

Escape or the image's MENU opens the shared menu. The board's BOOT button has
that role in firmware. R restarts and H opens controls. Focus loss pauses and
cancels active inputs. Release and reacquire controls after transitions.

The journal records completed chapters, selected scenes/seeds and presentation
settings. Browser progress uses a bounded, versioned 64-byte C++ payload with
CRC validation. Use **Export progress** to retain a portable JSON copy and
**Import progress** to restore it. Imported or reloaded progress starts the chosen
stage at its entrance; it does not claim a mid-jump or mid-flight resume.
Within a running stage, recovery checkpoints remain available.

An invalid saved payload is reported and retained for inspection; it is not
silently replaced. Start/continue an expedition or import a valid record to
resume saving. Browser storage availability depends on the browser's local-file
policy, so export is the reliable portable copy.

Firmware uses two alternating bounded records per mode and verifies writes
before treating them as saved. Software tests cover corruption, fallback and
mode isolation. Actual flash/NVS power-loss behavior has not been physically
qualified.

## Replays, captures and field recordings

**Capture PNG** saves the actual 320×240 C++ image. **Record route** restarts the
current stage and records ordinary keyboard/pointer input. Stop & export writes
a JSON trace. **Load replay** replays that input through the same controller.
Recordings have a 50,000-event and 216,000-tick bound. Pointer traces also retain
the displayed interpolation phase because Mesa picking depends on visible
geometry at the tap.

The packaged **Native films & replays** page links the complete route movies,
lossless atlases, slow-motion/stationary probes, raw evidence and at least
42 ready-to-load controller traces. Their accelerated automated qualification
time is distinct from normal 60 Hz replay duration and human play time.
MP4/GIF are compressed viewing copies. PNG, frame hashes, native raw captures
and source receipts retain the exact evidence.

The retained 002 roofed-cave movie shows the original small native occupancy
prototype; that historical movie has no corresponding fourth device image.
The new **Roofed Atlas** recordings show the separate, fully traversable 003
game and its two complete ordinary-control routes. That game now also has the
separately compiled **CYD-ROOFED-ATLAS-004-RESEARCH.zip** firmware candidate.
Its target build and software witnesses are qualified independently; physical
timing, touch feel, heap margin and owner acceptance remain unrun. Neither cave
implementation claims general voxel terrain destruction.

## Comparative renderer laboratory

Choose Reference, Balanced or Fast. **Compare renderers** samples the same
frozen scene and output with controlled ABBA/BAAB order, and exports raw phase
measurements. Reference/Balanced are required to agree in actual RGB565 pixels.
Fast explicitly changes quality in Aviator and Sideworld; Mesa Fast currently
aliases Balanced. Do not interpret reduced-quality work as an equal-quality
speedup.

Live telemetry separates preparation, rows plus browser conversion, simulation,
work counters and mode storage. Browser timing and RAF cadence are host
measurements. Mode bytes exclude host-only WebAssembly/RGBA/UI storage. CPU,
compiler, sample count, warmup and raw timing data accompany native comparisons.
Do not infer classic ESP32 throughput from a desktop reciprocal benchmark.

## Later physical evaluation

The three firmware candidates are separate images for classic ESP32-2432S028R:
4 MB flash, no PSRAM, 240 MHz CPU and 40 MHz LCD SPI, using two 5,120-byte DMA
strips. There is no full on-device RGB565 framebuffer. Aviator retains its
76,800-byte indexed image after an adversarial compressed-storage experiment
refused capacity; the smaller unqualified representation was not substituted.

All physical acceptance remains **NOT RUN**: LCD appearance, real touch
calibration and feel, sustained displayed cadence, runtime free/minimum heap,
largest allocation block, worker stack high-water, DMA/input timing, transitions
and power-loss recovery. See the firmware package's PHYSICAL-EVALUATION.md and
FLASH-GUIDE.md for a later owner-directed evaluation. Historical COM names do not
identify a current device. This evaluator performs no hardware operation.

The 153,600-byte full-frame payload alone takes 30.72 ms at 40 MHz SPI, about
32.55 payload-only frames/s before overhead. The fixed 60 Hz simulation is not a
60 FPS physical-display claim.
