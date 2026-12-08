# CYD Expedition Lab — start here

**Voxel Tangents 001 · Experimental / Draft / HOLD**

This folder contains three playable experiments built from the actual shared
C++17 simulation and render cores. They explore different game architectures
for the classic ESP32-2432S028R CYD. The browser version uses embedded WebAssembly;
it is not a JavaScript imitation of the firmware.

## Open and play

Extract the entire ZIP to a normal folder. On Windows, double-click
**000PLAY.bat**; on other systems open **index.html** in a current browser.
Keep the files together. The evaluator runs from a local file without a server,
CDN, account, installation or runtime network connection. The launcher opens
only the local page. It does not build or flash firmware.

Click the game tabs to change architecture. Choose a district/stage, then click
the game image or use its touch controls. Each game remembers its selected
scene, seed, renderer and presentation settings. Changing game or scene starts
a fresh expedition. Restart restores the selected scene and seed. Escape or
the in-canvas MENU opens the pause menu; R restarts and H shows controls.

Focus loss pauses the simulation and cancels active movement, held keys and
retained tap destinations. Reacquire controls after resuming. Flight remains in
safe hover after a pause: use CRUISE or Space to start forward travel again.
All games use a fixed 60 Hz simulation with bounded catch-up; long stalls cannot
create an unlimited update backlog. A dropped-tick counter is visible.

## Voxel Aviator

Fly through five survey rings in any order. The mint ring and small mint bearing
arrow suggest the next destination; amber rings are other unvisited objectives.
Surveyed light volumes disappear. The rings are non-solid survey volumes; the
landscape is the actual collision terrain. Completion is relaxed and untimed.

| Course | What to explore |
| --- | --- |
| Amber Rift Airways | A winding mineral canyon, side ravine, terraces and spires. |
| Crystal Tidelands | Open water between crystalline islands and changing summit heights. |
| Foundry Skyline | Industrial terraces, chimneys and passages between solid columns. |

| Action | Keyboard | One pointer / resistive touch |
| --- | --- | --- |
| Turn heading | A/D or left/right | Hold the world and drag sideways. |
| Climb / descend | W/S or up/down | Drag up/down from the contact point. |
| Change cruise speed | + / − | Hold FASTER / SLOWER. |
| Toggle persistent cruise / hover | Space | Tap CRUISE. |
| Brake while held | Shift | Hold HOVER. |
| Recenter pitch | C | Release the steering pad to settle the view. |

Altitude is real world position, independent of the ground. Climb above a ridge,
turn into a pass or descend into a valley. The craft has arcade vertical thrust,
not an aerodynamic stall/lift model. Camera yaw follows flight heading; there is
no separate sideways free-look. Pitch is a bounded perspective rotation tied to
climb control. There is no forced roll or bob. The on-screen HDG/ALT/SPD/CLR strip
reports actual heading in degrees, altitude, forward speed and footprint
clearance in world units. Heading zero points along world +Z and 90 toward +X.

A terrain contact stops cruise conservatively before penetration. Climb or turn
while hovering, then press Space/CRUISE to resume. MENU offers restart or another
course. Flight worlds are bounded heightfields: there are no caves, arbitrary
overhangs or bridge undersides. The sun, clouds, reticle and bearing arrow are
noninteractive presentation. After all rings are surveyed you can keep flying
within the world bounds or restart.

## Voxel Sideworld

Walk a survey robot through three solid/empty terrain cross-sections. Restore
three relay capsules by reaching them, then pass the opened exit gate and reach
the exit mast. Solid cells, visible caves, walls, ceilings, bridges and platforms
all use the same occupancy data as collision. Decorative distant layers have
no collision.

| Stage | Route |
| --- | --- |
| Prism Cut | A forgiving mineral-cliff introduction with a real underpass and gap. |
| Mycelial Vault | Descend into a deep vaulted chamber, then climb terraces out. |
| Relay Foundry | Traverse gantries and a workshop; a missed upper-route jump leads into a playable lower service tunnel. |

| Action | Keyboard | One pointer / resistive touch |
| --- | --- | --- |
| Walk | A/D or left/right | Hold LEFT/RIGHT, or the left/right side of the world. |
| Jump while walking | Space | Keep the contact held and swipe upward by about 18 game pixels. |
| Rearm the next swipe-jump | Release and press Space again | Return close to the original contact height, then swipe upward again. |
| Jump from rest | Space | Tap JUMP. |
| Recover at checkpoint | E | Tap RECOVER. |

The world and directional footer both support repeated jumps with one contact.
The captured direction stays fixed during the gesture. Returning within six
pixels of the initial contact rearms a jump; holding the finger high does not
repeat jump edges. Small ground steps are climbed automatically, and short
jump-buffer/coyote windows make timing forgiving. Checkpoints preserve restored
relays. The lower Foundry route is real traversable negative space, with a solid
ceiling and an exit ramp; recovery or teleportation is not required to finish it.

Calm presentation removes independently moving distant parallax. The ordinary
profile uses a smooth following camera and coherent interpolated layers.
Each terrain cell is one world unit and eight game-image pixels.

## Relay Mesa

Drive an isometric survey rover over a bounded terraced landscape. Restore four
relays, then return to the launch pad and survey there to finish. Broad ramps
connect the different heights. Cliffs and the tidal cut block direct shortcuts;
two solid causeways provide crossings.

| Action | Keyboard | One pointer / resistive touch |
| --- | --- | --- |
| Drive relative to the screen | WASD or arrows | Tap a visible ground top to drive directly toward it. |
| Survey a nearby relay / finish at launch | Space | Tap SURVEY or a nearby visible relay. |
| Stop and cancel a destination | Shift | Hold STOP. |
| Return to latest camp / relay | E | Tap CAMP. |
| Center the camera | C | Tap CENTER. |

Tap movement is direct steering, not automatic route finding. If a cliff blocks
the route, choose a ramp. A drag does not become a destination tap. Foreground
terrain can genuinely occlude the rover and remote ground; hidden tops are not
selectable through solid sides. The world is a column heightfield, not a general
3D occupancy volume. Relay poles are survey markers rather than solid obstacles.

## Renderer and measurement controls

Reference and Balanced retain the same scene, raster size and geometry. Their
actual pixels are compared in the qualification suite. Aviator uses scalar
projection versus corrected reciprocal arithmetic; Sideworld uses direct cell
sampling versus cached spans; Relay Mesa uses per-row projection versus a bounded
projected-column cache.

Fast is explicitly mode-specific. Aviator doubles distance sampling steps.
Sideworld omits some decorative detail. Relay Mesa currently aliases Balanced.
Fast results must not be presented as equal-quality speedups. All modes remain
320×240 RGB565 at the shared render boundary.

The browser reports CPU render-plus-canvas-upload time and animation-callback
cadence. These are not physical display measurements. Manual captures do not
increase the RAF cadence metric. The mode-storage value excludes the browser's
WebAssembly heap, RGBA presentation image and UI. The browser intentionally has
host-only conversion storage; that code is excluded from the CYD builds.

Capture PNG saves a frame rendered by the actual C++ core. The included traces,
lossless captures, contact sheets and gameplay videos come from that same code.
Video cadence is a chosen recording cadence, not board FPS. Build receipts bind
source inputs and output hashes; native, browser and firmware evidence state
their own scopes and limitations.

## Firmware and physical evaluation

Separate firmware packages are provided for each mode so the small board does
not need all architectures resident together. They target the classic CYD with
ILI9341, 4 MB flash, no PSRAM, 240 MHz CPU and 40 MHz LCD SPI. They retain bounded
stock-lineage presentation with two 5,120-byte DMA strips. Aviator uses a
76,800-byte indexed source image; no mode allocates a full 153,600-byte device
RGB565 framebuffer.

Firmware packages contain their own instructions, pinned build receipts,
bootloader/partition/application images, explicit offsets, ELF/map, checksums
and a deliberate verified-port flash script. **This browser package performs no
hardware operation.** No board has been accessed or flashed in this campaign.
COM9/COM13/COM14 are historical names and are not current device identities or
permission to use a port. Physical LCD orientation/colour, touchscreen
calibration/release behavior, display cadence, heap, worker stack, input gaps and
repeat-transition acceptance remain owner evaluation tasks.

These are isolated research prototypes. The archived walker, original VISI0NS,
Wanderer 004/005/006 evidence and finished CYD-WANDER are preserved. Draft/HOLD
means the findings do not authorize a merge, baseline promotion or transfer into
those products.
