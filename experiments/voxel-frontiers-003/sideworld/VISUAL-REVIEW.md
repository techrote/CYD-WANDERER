# Sideworld visual and motion review — source 114f3f

**Experimental / Draft / HOLD.** The composed successor geometry is retained after native, sanitizer, ordinary-control and image review. The selected images below are exact 320 by 240 mode-renderer captures from source `114f3f39f93d109f872b8f114f9944398e1503ed`, seed `0x12345678`. They contain actual occupied geometry, rendered by the shared C++ core; they are not concept art or alternate browser logic.

Evidence: [native job](https://github.com/techrote/CYD-WANDERER/actions/runs/48179900408/job/147879735178), [sanitizer job](https://github.com/techrote/CYD-WANDERER/actions/runs/48179900408/job/147879735248), [media job](https://github.com/techrote/CYD-WANDERER/actions/runs/48179900408/job/147880981354), and [the exact-source run](https://github.com/techrote/CYD-WANDERER/actions/runs/48179900408). The selected-frame manifest records source identity, byte counts and SHA-256 values. Preview bytes were independently hashed before uploading unchanged PNG blobs to Git.

## What the review changed

The earlier `cdc8403` and `8aa1e16` captures were retained as adverse evidence. The original framing left a large area of solid ground beneath the robot and hid many overhead structures. Moving only the new stages' camera target to 22 cells above the feet exposed more of the worlds. The shared Engine also gained a short contextual instruction line and ACT/JUMP label for new stages, while preserving old scenes' pixel identity.

The next image review still found long stretches of plain floor and sparse foreground. The 114f3f composition pass adds eighteen floor-following mineral, fungal and machine canopies; a lower fungal gallery ceiling; real machine-shaft retaining walls and inspection windows; causeway underside arches; and vault mezzanine roofs, lintels, hanging columns and a mineral crown. These are all cells in the same occupancy used by collision. Required platform, ladder, relay and lever positions remain intact. Gates now stop below their lintels and above the actual floor.

## Selected exact native frames

### Glass Strata: real sheltered mineral cut

![Actual native mineral canopy](evidence/review-114f3f/scene-3-landmark-0.png)

The low solid canopy, bright mineral lip and stepped floor create a clear underpass. The robot and restored beacon remain separated from the foreground. The walking corridor and conservative four-cell jump clearance are checked against occupancy. The scene has a visible route rather than an empty floor beneath distant scenery.

### Counterweight Works: occupied walls around a traversable shaft

![Actual native Counterweight shaft](evidence/review-114f3f/scene-5-shaft.png)

The ladder now passes between real retaining walls. The opening through the upper deck remains continuous, and the lower service path passes beneath the walls through actual clear cells. A separate upper-bus capture shows the required beacon, lever, second ladder opening and a genuine empty inspection window in the overhead structure.

### Lantern Engine Vault: the final core and exit

![Actual native Lantern Core crown](evidence/review-114f3f/scene-7-landmark-2.png)

The occupied mineral crown gives the final beacon a visual focus. The exit mast is visible to its right, and the required path stays clear below the crown. Earlier vault captures show the two roofed mezzanines and hanging columns. Door tests confirm that activating a circuit removes only its gate cells, leaving both lintel and floor intact.

These three PNGs intentionally archive the mode renderer without the shared HUD. Integrated native openings were separately inspected for the title, context text, ACT/JUMP label and robot/footer clearance. The complete thirty-frame atlas, all route landmarks and motion files remain in the media package.

## Navigation review

The review followed the actual route captures and the human guide, rather than treating a successful coordinate-assisted pilot as proof of discoverability.

| Stage | Readable route evidence | Remaining user check |
| --- | --- | --- |
| Glass Strata | Beacon under the canopy; later ladder reaches a gallery with its lever to the right and optional archive to the left. | First-time players must notice the return gesture before a repeated touch jump across the ladder aperture. |
| Fungal Aqueduct | A continuous ceiling frames the high gallery; ladder rails reach the deck, high relay is visible to the right, and shallow water is distinguishable from the floor. | Verify physical LCD contrast for water and the small optional archive. |
| Counterweight Works | Shaft walls frame the ladder; upper beacon and lever stand apart from the machine bus; the second ladder opening is visible. | Confirm that the latched climb and horizontal dismount are comfortable with the real resistive touchscreen. |
| Aurora Causeway | The lower route passes under a recognizable arch and its return ladder remains visible and continuous. Both high-road and lower-way routes complete. | An unaided player may choose recovery before learning that a missed span has a complete lower route. |
| Lantern Engine Vault | Roofed galleries and context text identify the two circuit tasks; final crown, core beacon and exit have a clear visual relationship. | Required levers must remain readable at the owner's viewing distance; no new-human usability session is claimed. |

All 11 labelled route variants complete through actual InputRouter keyboard
and single-contact boundaries, with identical authoritative state each native
tick and no recovery during the journeys. These represent **10 distinct control
sequences**: Aurora's exploration label repeats the complete mandatory lower
way, which already collects all three archives; its high road is the distinct
alternative. The other four exploration variants add genuine backtracking.

Both real Chromium and Firefox complete the keyboard variants through registered
DOM keyboard listeners and the pointer variants through the actual compiled
C++ single-contact InputRouter. The complete pointer traces do not dispatch every
event through DOM pointer listeners. Separate real scaled mouse/footer/swipe
tests check browser coordinate mapping and gesture rearm. See
[Chromium](https://github.com/techrote/CYD-WANDERER/actions/runs/48179900408/job/147880981370)
and [Firefox](https://github.com/techrote/CYD-WANDERER/actions/runs/48179900408/job/147880981390).
These prove the stated controller reachability; they do not establish unaided
discovery by a first-time player.

## Motion qualification and its limits

The precision-walk experiment runs 300 fixed 60 Hz steps at 1.2 cells per second with optional parallax/look-ahead enabled. The camera advances between **0.159973 and 0.422546 native pixels per step**; the larger initial values are look-ahead easing. Between **288 and 1,736** pixels change in each compared RGB565 frame, with **zero identical consecutive whole frames**. The interpolation and stationary-noise checks also pass.

This rejects whole-frame freeze plateaus in this particular sequence. It does not prove uniform movement in every individual background layer, subjective comfort, physical LCD response or a particular displayed frame rate. The review inspected actual frame sequences/contact sheets and source traces; physical motion feel remains NOT RUN.

| Native movie | Capture rate | Frames | Encoded duration | Source sequence |
| --- | ---: | ---: | ---: | --- |
| `scene-3-motion.mp4` | 30 fps | 226 | 7.533 s | Normal route, simulation ticks 1451–1901, sampled every two ticks |
| `scene-7-motion.mp4` | 30 fps | 286 | 9.533 s | Normal route, simulation ticks 1141–1711, sampled every two ticks |
| `slow-motion.mp4` | 30 fps | 150 | 5.000 s | 300-step precision-walk sequence, sampled every two ticks |

Frame counts follow the successful deterministic capture-loop ranges; the complete package receipt records the movie inputs and outputs. Encoded duration is frame count divided by capture rate. The original route previews sampled 12 fps, which could make a smooth climb appear stepped. The 114f3f recordings use 30 fps. GIFs use one global palette per complete sequence with dithering disabled, so palette changes do not invent frame-to-frame flicker. GIF and MP4 are lossy deliveries; PNG and raw PPM pixels remain the exact visual evidence.

## Complete-stage journey addition

The `scene-3-motion.mp4` and `scene-7-motion.mp4` entries above are **short
excerpts**, not complete-stage films. Their 7.533- and 9.533-second durations must
not be used as stage completion times. They remain useful close views of the
climb and approach portions.

The successor media producer adds separate `scene-3-journey.mp4` and
`scene-7-journey.mp4` files. Each begins with a fresh ordinary scenario selection
and replays the entire qualified binary-key CSV through the actual shared
`Engine.key` and `Engine.advance` boundary. Every tick must match the native
trace's pose and progress; the final frame must show completion. Integrated
Engine HUD rendering is included. No setter restores or advances game state.

The corresponding `scene-N-journey.json` records source and trace hashes,
simulation ticks, final state, actual decoded 320 × 240 frame count, 30/1 frame
rates, MP4 size/hash and measured encoded duration. With `N` fixed 60 Hz ticks,
coverage is the initial frame, every even tick, and the final odd tick if needed:
`1 + ceil(N / 2)` frames. Encoded duration is therefore slightly longer than
the simulated interval by its boundary samples; the two durations are reported
separately. Encoder/runtime duration is another separate measurement.

The helper streams bounded native rows directly to ffmpeg, with no stored
full-journey frame set. Raw JSON, compile/encoder/recorder logs and their manifest
are preserved in `journey-receipts/`; the compiled helper is an explicitly
unshipped host build intermediate. Source inventories include only its real
compiled/transitive inputs and the two producer scripts. Existing evidence is
refused rather than silently replaced.

The fresh [media job 147905739211](https://github.com/techrote/CYD-WANDERER/actions/runs/48186818200/job/147905739211)
passes at source `3a8515308dca8377aa9d3e894c9e65fe1e55ff52`, tree
`adc38218988eaed51472ffba251e2d080874919b`. This includes the strict native
compile, all-row Engine/CSV agreement, completion checks and actual ffprobe
decode/count. The film results are:

| Complete selected-stage movie | Fixed ticks | Frames at 30 fps | Simulated seconds | Encoded seconds | Bytes |
| --- | ---: | ---: | ---: | ---: | ---: |
| `scene-3-journey.mp4` | 3,768 | 1,885 | 62.800000 | 62.833333 | 1,452,570 |
| `scene-7-journey.mp4` | 4,615 | 2,309 | 76.916667 | 76.966667 | 1,652,215 |

Glass Strata finishes at `(470.062103271,66,-66)` and the final Vault at
`(502.119903564,70,-70)`, each with 3/3 required objectives. Both decoded movies
have 320 × 240 dimensions and nominal/average rates of 30/1. Capture plus encoding
took 5.88 and 8.34 host seconds; neither figure is simulated play duration.

| Movie | SHA-256 |
| --- | --- |
| `scene-3-journey.mp4` | `97cc9cc72be9cd911beba31852b3c74ed0990dca13c582b9f5ed7af2cd300e90` |
| `scene-7-journey.mp4` | `2017b9326d4c31dc6bc1aa734ca24e299e7cb865f3b7fbcf216194cbe655afcf` |

The [durable result review](evidence/journey-review-3a85153.json) also preserves
trace hashes and exact final states from the emitted job results. The full
normalized receipts and raw logs remain in the media package. The independent
downloaded-package gate is reported separately in the root delivery evidence;
these producer results do not replace it.

The prior source `32687be0` attempt failed before recording because a GNU libc
function attribute on the FILE-deleter template type was rejected by
`-Werror`. Source `3a85153` replaces that type with a noexcept functor and retains the
strict flags. The [failed build record](evidence/journey-recorder-32687be0-failure.json)
and raw compile log remain available.

The successful `114f3f` run remains the authority for the earlier excerpt table and
selected PNGs. Source `3a85153` leaves that game geometry and rendering intact and
requalifies the 300-step slow-camera sequence with the same extrema and zero
identical consecutive whole frames. The composition assessment above is based
on actual selected native frames and short frame sequences; complete-film
coverage is established by the per-tick state and decoded-frame checks. No
physical motion-feel or first-time human playtest is inferred.

## Browser boundary and pacing review at 3a85153

The final full-film source repeats the three old Sideworld stages and Foundry
service tunnel in direct Chromium/Firefox and all four freshly extracted
Linux/Windows browser packages. Each also completes the 11 labelled new keyboard
and 11 pointer variants, including both distinct Aurora routes. All forty
packaged replay files across the three modes complete through the bounded replay
controller. Forty is a file count; it is not a count of unique routes.

| Extracted package runtime | Exact-source job |
| --- | --- |
| Linux Chromium | [147907797171](https://github.com/techrote/CYD-WANDERER/actions/runs/48186818200/job/147907797171) |
| Linux Firefox | [147907797150](https://github.com/techrote/CYD-WANDERER/actions/runs/48186818200/job/147907797150) |
| Windows Chromium | [147907797146](https://github.com/techrote/CYD-WANDERER/actions/runs/48186818200/job/147907797146) |
| Windows Firefox | [147907797161](https://github.com/techrote/CYD-WANDERER/actions/runs/48186818200/job/147907797161) |

The old browser routes use the preserved ordinary post-routing C++ Input traces.
The new keyboard routes use DOM KeyboardEvents; complete pointer routes use the
compiled InputRouter, with browser pointer mapping and rearm checked separately.
Actual scaled mouse tests pass jump, held-contact walking/swipe/rearm, menu and
focus cancellation. Campaign completion and replay selection preserve the
journal; valid export/import resumes at the entrance and corrupted CRC payloads
leave retained progress unchanged.

The [cross-runtime comparison](https://github.com/techrote/CYD-WANDERER/actions/runs/48186818200/job/147910811608)
finds 95 decoded RGB frames identical across the four browser runtimes and
13 native/browser openings identical. This compares decoded pixels and
deterministic state, not compressed PNG file bytes or physical timing.

Checkpoint checks belong to the native witness: every reached checkpoint must
be supported and unoccupied; ordinary Alternate recovery after every route
must preserve circuit/archive bits and return a grounded non-overlapping body.
The browser suite does not separately exercise a complete new-stage recovery
journey. Full films are zero-recovery stage completions. The
[boundary review receipt](evidence/browser-review-3a85153.json) keeps these
claims distinct.

The mandatory films last 62.8 and 76.916667 simulated seconds. Main route cards
combine long horizontal walking with one or two ladder galleries and circuit
actions; four exploration cards add archive backtracking, while Aurora supplies
the separate high road. The retained game is a compact, relaxed expedition.
A first-time player's navigation time, repeated-swipe comfort and physical LCD
legibility have not been measured. The guide and actual native landmark frames
support navigation, but an authored pilot is not an unaided human playtest.

No additional source blocker was found. The corrections from this review are
the pointer-boundary wording and explicit Aurora alias; neither changes
gameplay or the qualified source.
 
## Independent correctness and disposition

The exact-source native and sanitizer lanes each pass **229,222 successor checks**, alongside **83,294 preserved Sideworld checks**. Added tests cover occupied roofs and empty passages, water passability, shaft continuity, genuine inspection windows, unchanged fall corridors, conservative jumping space, supported recovery points and gate/lintel/floor boundaries. Every ordinary landmark additionally receives an exact Reference/Balanced pixel comparison, including arbitrary spans and guard words.

The mode remains **27,604 bytes**, with the same single 24,576-byte packed world arena. No framebuffer, scene cache or new hot-path allocation was introduced. The geometry and framing are GO for continued software evaluation. The overall experiment remains Draft/HOLD, and all physical touch, LCD, DMA, heap/stack high-water and owner-feel gates remain NOT RUN.
