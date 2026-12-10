# Physical owner evaluation — NOT-RUN

No current hardware access is assumed. Do not disturb the preserved COM13/008 reference. First establish device identity, current image, active partition and explicit authorization for the selected operation. COM numbers are historical hints only.

## Before changing firmware

Retain the owner's 010 observation as an unresolved issue. On an authorized comparison device, collect its exact image identity and a `status` record. During a left or right contact, observe whether raw coordinates, mapped coordinates, HUD state and course heading change. Serial-injected steering cannot settle physical touchscreen usability.

## Ordinary-contact matrix

| Action | Expected 011 result | Evidence to retain |
|---|---|---|
| Boot or select each of the three scenes | Stationary with no held turn | Revision, scene, pose, throttle |
| Hold landscape left, then right | Continuous opposing turn | Raw/mapped contact, owner=steering, heading |
| Complete 180° and 360° turns | Believable full turns in the rendered world | Video plus pose samples |
| Release a turn | Heading persists without recentering | Before/after heading and video |
| Bottom left / centre / right | Reverse / stationary / forward | Signed throttle and actual displacement |
| Minimum, middle and maximum nominal speeds | Distinct physical travel rates at matched pose | Requested/applied motion and elapsed time |
| VIEW drag then release, steer, move | Independent view, followed immediately by normal steering and throttle | Owner transitions and video |
| Drag across zones without lifting | Original owner remains active | Owner trace and resulting axes |
| MENU, settings, immediate next tap | Responsive settings, no swallowed next contact | Input count and video |
| BOOT opens menu while contact is held | Stop; old held contact cannot activate new controls until released | Held/release/recontact sequence |
| Head-on wall, then grazing wall in Amber Rift | Stop into wall, slide along it where geometry permits | Requested versus applied delta |
| Scene change and return | No inherited held steering or stale movement | Scene/pose/throttle records |
| Legacy mode | Third-width left/right turn, centre direction toggle, retained heading | Contact sequence and heading |
| Hide overlay then reopen MENU | STOP and MENU remain discoverable | Screenshot/video |
| Forest MENU: TREES REF / TREES FIX at a stopped pose | Same terrain and tree population; nearer terrain masks appropriate sprite pixels in FIX | Both images, exact pose and matched timing records |

Repeat at low, middle and high turn and sensitivity settings, and after a view adjustment. Test accidental or interrupted contacts. Evaluate motion at the owner's actual reading distance: no artificial bobbing or camera recentering is introduced, but optical smoothness and resistive-contact latency remain physical acceptance questions.

## Timing and visual comparison

Use the same scene, camera pose, density, tree population, renderer settings and travel speed. Compare 010 and 011 on the same authorized device if possible; preserve the 008 reference separately. Record completed-display intervals and sample count, not only a single FPS value. Separate movement, simulation, projection, rasterisation, display transfer and worker synchronization. A player blocked by terrain is not evidence of faster rendering.

Forest default must retain the elevated eye, original materials and dry depressions. TREES REF is the default; enable TREES FIX explicitly to compare terrain occlusion on the same stopped camera. Inspect trunks against nearer banks and vegetation while rotating. FIX has a measured host projection cost of about 5–6% in the controlled comparison; its physical cost remains unrun. Check memory minima and worker/loop stack high-water during extended traversal and scene cycling, including repeated Forest-to-Forest admission, which temporarily holds both old and new scene objects.

## Decision

Record PASS, FAIL or INCONCLUSIVE per case with exact application SHA-256. Keep all adverse observations. Do not merge, promote to Ready, replace 008/010 assets or publish a production release solely because the software fixtures or firmware compilation pass.
