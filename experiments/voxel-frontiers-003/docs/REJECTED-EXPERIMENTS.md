# Adverse findings and corrected development defects

## The camp ceiling and bridge support

An art pass raised the lower camp ceiling from y=3 to y=4. That inadvertently
removed supporting cells under the west upper room. The genuine support oracle
stopped the ordinary upper-first route at step 3, position approximately
(9.23471, feet 5, 7.76166), with `FAIL every authored route leg makes bounded
progress`. The correction explicitly restores the occupied y=4 slab under the
upper room, then carves only the ladder opening. Both full routes and the ray,
body and row tests were rerun. This was a geometry defect caught before delivery,
not a performance result or a reason to weaken support collision.

## Ladder entry overwritten by water

The first linked-water implementation filled the eastern shallow-water row
through x=382..384, replacing the bottom of a climbable ladder with water. An
ordinary return route failed to reacquire the ladder. The water application now
excludes the three ladder cells, and all four mechanism states explicitly verify
that entry remains climbable.

## Repeated menu reset and journal loss

The first cave menu exposed two identical restart actions. It now offers a distinct
return-to-checkpoint operation and one deliberate two-tap restart. Browser restart
requires confirmation after progress. Ordinary DOM tests dismiss that confirmation
and verify the exact prior serialized journal remains unchanged.

## Target-build custody interruption

An exploratory target build overlapped relocation of the development checkout to
resolve workspace capacity. One Aviator link reported missing Print methods;
a Mesa build correctly rejected its receipt because source tooling changed during
the run. These interrupted outputs are not deliverables. Final target qualification
must rebuild at a stable committed tree and retain actual successful link receipts.

## Rejected architecture scope

The cave is not promoted to a fourth production image merely because its hosted
arena fits 28 KiB. Its float DDA cost, physical touch feel and displayed cadence on
classic ESP32 remain unmeasured. The initial useful deliverable was a complete native/WASM volumetric game. A
separately labelled optional research image was then justified by an actual
pinned target link, resource inspection, bounded acquisition service and joined
adapter/Preferences witnesses. Those software results still do not promote the
mode to production or establish physical geometry, controls or performance acceptance.
No compressed Aviator image representation, extra full-screen device buffer or
unqualified streaming rewrite is introduced.

Aviator's stripe comparison retains noisy and adverse tail timings alongside exact
pixel/state parity; see the dedicated experiment and raw ABBA/BAAB results. Median
host improvements do not erase adverse p99 or establish physical LCD FPS.


## A diversion valve that could be ignored

The first published Tideworks recipe let the upper west gallery bypass the closed
lower sluice. That meant the route could finish without using diversion at all.
The refined recipe links the high hydraulic shutter to the same flow state as the
lower opening. Existing high and low qualified routes divert before crossing and
restore flow after returning, so their ordinary-control paths remain valid. Old
recipe checkpoints behind the newly closed shutter are migrated to the reachable
west valve with all progress intact; new unreachable records are rejected.

## State cues outside the native view

Inspection of the actual packaged gallery showed the cistern gauge at world y53–75
was below the upper-valve view y22–52, while the wheel centre y57 was above the lower
station's view y58–88. The refined composition adds a flow-driven upper gauge at
y33, places the wheel at y69, and gives the high bridge actual overhead truss and
abutment occupancy. Matched route views and unchanged ordinary route semantics are
used to judge this refinement; its added graphical work is not called a speedup.

## A decorative roof intercepted the ordinary descent

An exploratory wheelhouse roof began at x438, across the player's descent from
the upper gallery. The ordinary route landed on it at approximately (450.447,60)
and could not reach the floor valve. Moving the roof edge to x446 restored a path,
but its hanging support still cost eight collision ticks. Shortening only that
support above the descending body's swept top restored the existing 8,565/9,673
route lengths. The final roof, wheel and right support remain real occupancy;
all 24 saved-state continuations and both native/single-contact routes pass.

## Bounded work is not a measured input interval

The cave's DDA loop was finite but its full 19,200-ray preparation had no service
point. An optional callback now runs after each four completed internal rows,
while Session retains frame ownership. This caps the interval at 61,440 DDA cell
advances, not a claimed number of milliseconds. Native mutation and exact-pixel
witnesses check the callback contract. Target scheduling, touch acquisition and
queue telemetry still need actual device measurements before acceptance.

## A completed expedition could produce an unreadable journal

Independent review of source `30e5e2ff0087b68e9b1b1d540323aeb16b867350` completed
the ordinary upper-return route at tick 8,565, then physically revisited the west
valve through the production keyboard dispatcher. Reversing flow at tick 9,938
produced switch mask 3, instrument mask 7, completed flag 1 and campaign mask 256.
Both journal decoding and Engine import rejected that real saved state because
the validator incorrectly required a historical ending to retain the original
flow forever. The world and its reversible controls had remained playable.

The initial ending still requires all three instruments, restored flow and bridge,
and a return to camp. The saved completed flag now means that historical milestone:
all instruments and the outer Tideworks completed-campaign bit must agree, while
later hydraulic states remain reversible. Both original return-route witnesses
continue through four ordinary valve reversals and eight save/reload continuations
each. They verify actual shutter traversal and retained completed-game access.
No save bytes, scene indices or earlier campaign completion semantics change.

## A neutral ladder action reversed an interrupted ascent

The actual Session pointer path at source
`1d18c2dacc319286108e0b2f8dfc405b62cc3e68` climbed the western ladder, opened MENU
at feet 3.71999741, selected RESUME and issued a fresh neutral INSPECT. Height
then fell to 3.69333076: cancellation had discarded the original ascent, and
the floor-based default selected descent above the midpoint. The ordinary-input
witness failed on that direction assertion before the runtime correction.
The exact failing witness, runtime input hashes and raw height result are retained
under `evidence/ladder-interruption-1d18/`; they describe the preserved baseline,
not the corrected successor.

The existing signed direction byte now distinguishes active movement from a
suspended direction that requires a fresh action. Closing the menu, focus return
or a valid release alone cannot restart movement. Neutral INSPECT remembers the
interrupted direction; W/S+Space deliberately overrides it. Native footer cues
show RESUME UP or RESUME DOWN. The three-ladder matrix covers both directions,
both midpoint sides, menu/focus/invalid-contact interruption, neutral and explicit
resume, terminal arrival, recovery, confirmed reset and import. Persistent mode
and Session storage remain 25,932 and 26,016 bytes; device touch acceptance is unrun.
The focused native and ASan/UBSan/float-cast-overflow runs each passed 72 interruption
cases plus 36 lifecycle cases, 1,834 checks and 196,740 ordinary Session ticks.
The existing cave suite separately retained 48,194 passing checks and the original
5,155/5,963-tick complete journeys.

## STOP did not interrupt an automatic ladder

The actual STOP-footer path at `41e1ae192c167c1255819a721468c2f4efc87cc8`
advanced the western ascent from feet 3.71999741 to 4.25333023 during a 20-tick
hold. Brake previously affected only horizontal travel. The retained failing
matrix and authenticated runtime inputs are under `evidence/usability-41e1/`.

STOP/Shift now takes priority over a same-tick INSPECT and uses the existing
suspended direction byte. Release alone never resumes. The first partial fix
correctly stopped vertical travel but allowed a stale W/S key to slide the body
within the ladder's support radius; the expanded ordinary-input test exposed a
subsequent obstructed resume. Pending intent now holds translation stationary
while retaining independent yaw and pitch. No field or save byte was added.
The expanded matrix covers 102 STOP cases, 72 other interruption cases and 36
lifecycle cases: 3,214 checks over 375,838 ordinary Session ticks.

## An ending panel obscured continued Tideworks exploration

At the same retained source, the real 8,565-tick route completed normally, then
200 ordinary rightward ticks moved to x=33.7532. The generic ending panel still
covered 244×52 pixels of the landscape and the objective still claimed camp.
The failing witness and actual off-camp capture are retained beside the STOP
failure. The new scene8 panel is limited to camp and says MOVE TO CONTINUE
EXPLORING; leaving clears it, returning re-shows it. Off-camp objective text
reports the historical completion or the nearby reversible valve action.
The initial completion trigger and journal are unchanged. Both original routes
and keyboard/single-contact departure/return passed 6,882 pixel and input checks
over 22,748 ordinary ticks. The predecessor overlays retain their original logic.
An independent retained-source comparison also completed every one of the 20
predecessor scenes. Opening, completed, paused and help frames matched byte for
byte in all three quality settings: 240 full frames and 18,432,000 RGB565 pixels.
Its honestly labelled development receipt and driver are retained under
`evidence/ending-preservation-41e1/`.
