# Controls: 008, 010 and the 011 candidate

Use **011 CRUISE** for independent steering, adjustable speed and view control. The selectable **008 LEGACY** setting preserves the older thirds-and-direction interaction inside the 011 engine. It is a control reference, not an emulation of the historical 008 camera or firmware.

## Reference identities and intended roles

| Candidate | Movement control | Camera and presentation | Acceptance status |
|---|---|---|---|
| Immutable 008 | Fixed nominal stride, left/right thirds, centre forward/reverse toggle, retained heading | Historical eye and forest presentation | Owner physically confirmed turning, heading hold, wall stops and grazing slides on the preserved reference |
| Immutable 010 | Same reconstructed input pipeline as 008; no continuously adjustable throttle | Elevated eye, reduced nominal forest stride, true 14° pitch, correct camera-relative billboards and dry terrain depressions | Owner reported vertical control but unavailable turning/speed; physical cause remains unresolved |
| 011 CRUISE | Proportional turn, signed throttle, stationary observation, independently owned VIEW and explicit settings | Retained 010 forest foundation; adjustable 8–15° pitch; optional terrain occlusion correction | Software and linked firmware evidence only; physical acceptance NOT-RUN |
| 011 008 LEGACY mode | Third-width turn and centre direction toggle, plus explicit STOP/MENU and nominal speed configuration | Same 011 renderer and current scene; not the 008 camera | Useful interaction comparison; physical acceptance NOT-RUN |

The archive keeps the original known-good 008 preservation ZIP and separately labels 010 as a camera reference. Their application hashes and rollback instructions are in BUILD-AND-FLASH.md. Selecting a mode in 011 never changes those immutable binaries or tags.

## Begin in stationary observation

Each 011 scene begins stopped. Touch the right half of the bottom throttle strip to move forward, the left half to reverse, or its centre to stop. A point near the centre gives a slower speed than a point near either end. Lift after choosing speed, then hold the left or right landscape to steer. Heading and the chosen throttle persist after ordinary release.

Use top-left STOP whenever you want to observe without moving. You can turn while stationary. Open MENU to configure or change scene; opening it stops movement. Return to the world and deliberately choose a throttle again. A scene change, cancelled pointer capture or lost focus also stops motion without recentering heading.

The top heading is expressed in degrees around a full 360° turn. The signed number beside 011 is the selected throttle multiplied by the nominal-speed percentage; it is a requested setting, not a physical speedometer. Collisions can reduce actual displacement to zero while the displayed request remains positive or negative.

## View and contact ownership

In CRUISE mode, begin a new contact in the narrow right VIEW strip. In Forest this changes actual downward perspective pitch from 8° to 15°; it does not change eye height or player position. Amber Rift and Low Squall use horizon framing instead of a perspective-pitch claim. RESET VIEW restores the exact retained 14° forest setting.

One contact owns one control until release. If a VIEW gesture crosses the landscape, it continues adjusting VIEW and cannot become a turn. Lift, then begin a fresh landscape contact to steer. The same rule keeps a bottom-strip throttle gesture from becoming a turn accidentally.

**In 008 LEGACY mode, the entire area below the top controls becomes the historical three-zone interaction.** Left and right thirds steer; a fresh centre contact alternates forward and reverse. The modern bottom throttle and right VIEW zones are unavailable in this mode. STOP and MENU remain available. Return to 011 CRUISE to use independent pitch or a continuously adjustable throttle. Scene entry remains stationary; the first centre contact chooses forward movement.

## Settings and useful starting points

| Setting | Meaning | Starting point |
|---|---|---|
| Nominal speed, 25–200% | Multiplies the retained per-scene stride; the bottom throttle supplies an independent signed fraction | 100%; lower for deliberate inspection |
| Turn speed, 16–194°/s | Nominal maximum at 60 simulation ticks/s and 100% sensitivity | 65°/s |
| Sensitivity, 50–200% | Scales proportional steering before clamping; lower values also reduce attainable turn rate | 100% |
| RESET VIEW | Restores the retained camera framing; Forest uses true 14° downward pitch | Use after exploring the view range |
| TREES REF / FIX | Forest-only reference or terrain-correct billboard clipping at the same camera | REF by default; compare FIX while stopped |
| UI ON / OFF | Hides the lower and side guide marks; STOP and MENU remain visible | ON while learning the controls |

At 100% nominal speed and full throttle, Forest requests 12/256 cell per simulation tick: 2.8125 cells per nominal second at 60 ticks/s. At 200% it requests the older 008 stride of 24/256 cell per tick. These are simulation quantities, not measured physical travel rates. Actual completed steps, collision and display intervals must be recorded separately on hardware.

Settings are session-local and survive ordinary scene choices within that session. This candidate adds no NVS persistence. Scene entry resets its camera to the qualified route's starting view.

## Keyboard and native Windows

Hold Left or Right to steer; Up selects full forward cruise, Down full reverse, and Space stops. Both opposing turn keys held together are neutral. Releasing one restores the remaining held key, and selecting a throttle does not release a held turn. H opens or closes MENU; 1, 2 and 3 select Amber Rift, Forest and Low Squall.

The browser and Windows native window use the same C++ held-key logic. A new pointer contact takes ownership from keyboard steering, and a later stale key release cannot cancel that pointer. The Windows package launches Forest with 000PLAY.bat; its real Win32 focus, capture, keyboard and HUD witness is separate from the preserved gallery-window test.

## See the implementation in motion

Open [the actual gameplay gallery](evidence/media/index.html) for the 35.2-second offline Firefox recording and unscaled 320×240 captures. Its event timeline and source receipt are adjacent. The recording shows ordinary pointer and keyboard controls, independent pitch, release behaviour, settings, and all three retained landscapes. Its recorder cadence is not an ESP32 performance measurement.

Use PHYSICAL-EVALUATION.md for the remaining owner acceptance matrix. A passing synthetic acquisition fixture or browser session cannot settle the owner's physical 010 observation.
