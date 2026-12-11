# Short physical check — NOT-RUN

Prepared for a separately authorized owner/Windows session. No script here opens, resets, flashes, erases or changes NVS. Preserve the known-good 008 reference. Historical COM13/COM14 names do not identify current devices.

## First useful control check

Confirm device identity, selected application checksum and matching partition layout. Obtain one `status` record: `wander_source.revision` must be 12 and the full source fingerprint must match the package receipt. Choose Forest, MENU closed, CRUISE mode.

1. Hold landscape left, then right; both should turn. Lift; heading should remain.
2. Bottom right, then left should produce forward and reverse; bottom centre should stop.
3. Top-left STOP must remain stopped.
4. VIEW should look up/down; lift, then steer immediately.
5. Change nominal speed in MENU, return, use the same throttle and compare travel. Finish with STOP.

Report which actions worked or failed. This first useful test does not require a long scientific campaign. If all work, try CITY and a calm low-speed forest traversal.

## Distinguish failures with existing telemetry

Capture `status` while holding the failing contact and once after release.

| Observation | Interpretation to check |
|---|---|
| Wrong revision/source | Selected firmware identity |
| No valid raw contact or rising invalid count | Acquisition, contact or pressure |
| Valid raw contact, wrong mapped coordinates | Mapping, calibration or rotation |
| Correct mapped contact, HUD open or unexpected owner | Gesture/HUD ownership |
| Acquisition advances, dispatch stalls | Queue, input service or transition fence |
| Requested movement exists, applied movement is zero | Collision or obstruction; turn into open space |
| Pose/heading changes but image appears still | Display cadence or scene interpretation |
| Motion persists after STOP/cancellation | Preserve trace as a control defect |

`wander_input` has raw/mapped coordinates, validity, counts, owner, mode, signed throttle, steering and requested/applied displacement. `wander_pose` records camera/heading. `wander_perf`, display intervals and resource records separate rendering, presentation and memory. Preserve stack/heap minima if an extended run resets or degrades.

The optional fine-turn comparison is in CONTROL-REFINEMENT.md. TREES REF remains default; compare FIX only from a stopped matched pose. Host projection costs do not establish physical latency or FPS.

Record PASS, FAIL or INCONCLUSIVE with exact image identity. No merge, Ready promotion, production release or replacement of historical assets follows automatically.
