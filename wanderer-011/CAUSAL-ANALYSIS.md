# Native input investigation

## What the source proves

Both complete historical patches apply to donor `8a5cab55e814993361ba0aa3724746eacaa110a4`. Their reconstructed production input files match exactly:

| File | SHA-256 in both 008 and 010 |
|---|---|
| include/visions/course.h | e88305472e70292c80eabde149850162142e7a1afcef564d2fddc7e7fae77562 |
| include/visions/app.h | 5f86ababc3b8152593541e922a97480e98592e17819e9d65331d95d840224ca4 |
| src/app/app.cpp | f46243c158122d10264feb99dc305273e0c79afd64510e48685483585be373f1 |
| src/platform/esp32/board.h | e16beda06aa8fe66cca2bb7c53ce88fb876ad8568d7c7b8c695b798877fc7d20 |

With HUD closed, active travel consumes x/down only. Left/right hold changes actual motion heading, centre contact toggles direction, release leaves heading unchanged. No variable throttle exists. With HUD open, generic dragging changes the scene parameters and does not reach travel steering. Forest travel ignores generic pace while generic vertical input still changes presentation. The raw sensor mapping, LCD rotation and polling boundary are shared.

This establishes a plausible HUD-routing explanation and an absent feature. It does not establish the actual cause of the owner's 010 physical observation. Incorrect current image/scene, calibration/contact acquisition, HUD ownership and a retained cancelled gesture remain distinguishable hypotheses.

## Corrections reproduced in software

- Cancellation cleared App gesture flags but left course steering active. 011 clears the course and held keyboard state; deliberate release remains separate and retains cruise.
- After a menu transition triggered on a real release, the firmware unconditionally required another release sample. The next contact could be swallowed. The initial production fixture failed on the immediate camera-reset tap; 011 now acknowledges the already-dispatched release while preserving the release fence for external transitions.
- A browser secondary pointer could move the primary contact because listeners used one boolean. The evaluator now checks active pointer identity and primary ownership.
- Keyboard throttle taps released held steering, and releasing one opposing arrow stopped the other. Shared C++ held-key arbitration now owns those semantics in both Win32 and WASM.
- A stale arrow-key release could cancel a newer pointer gesture. Pointer acquisition now discards prior keyboard ownership, and unowned key releases are ignored. The Win32 and browser adapters also cancel captured contacts explicitly when a scene or menu changes.
- An early camera test incorrectly compared a state hash that also includes advancing simulation-frame state. The corrected oracle compares pose and geometry separately. This was a test assumption, not evidence of terrain mutation.

## Observability on an authorized board

`status` emits the existing pose/presentation/resource records and `wander_input`: rawX/Y/pressure, validity, mapped display coordinates, acquisition/invalid/contact counters, actual dispatch count, gesture owner, HUD state, mode, steering, signed throttle, speed, turn setting, requested motion and collision-applied motion. Record status during a held contact and after release. A stationary or wall-blocked player must not be classified as faster rendering.

The fixture substitutes only hardware/RTOS boundaries; the actual board mapper, queue, App, scene, worker and LCD strip ownership execute. Its synthetic clock and heap figures are not physical measurements. No physical touch acceptance has been run.

## Linked source identity regression

An early hosted firmware job compiled successfully but the package guard rejected its image. The build script computed the correct source fingerprint, yet the full donor commit and fingerprint were only referenced by the disabled serial-OTA branch. The normal linker therefore retained neither string. This was a missing reference in the production image, not a changed reconstruction hash.

The ordinary WANDERER `status` path now emits `wander_source` with the full donor commit, patched firmware input SHA-256, dirty flag and revision. The package still requires those exact identity strings inside the linked image, recomputes the source fingerprint, checks the complete patch identity and verifies all three compatible boot components. The corrected image passed the actual local linked-image checks. No package guard was relaxed.
