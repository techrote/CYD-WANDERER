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
classic ESP32 remain unmeasured. The useful deliverable is a complete native/WASM
volumetric game with honest geometry, controls, save and performance boundaries.
No compressed Aviator image representation, extra full-screen device buffer or
unqualified streaming rewrite is introduced.

Aviator's stripe comparison retains noisy and adverse tail timings alongside exact
pixel/state parity; see the dedicated experiment and raw ABBA/BAAB results. Median
host improvements do not erase adverse p99 or establish physical LCD FPS.
