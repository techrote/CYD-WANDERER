# Selective mergedown 001 — future physical checks

**Prepared 12 December 2026 UTC. PHYSICAL NOT RUN for every new binary.** No physical operation is authorized or performed by this cloud mission. Preserve the standing register's local board/lease/operation requirements and exact accepted rollback. Historical COM labels are not current board identity.

## Issue #9: selected performance candidate

Candidate [PR #13](https://github.com/techrote/CYD-WANDERER/pull/13), source `bf9dc27dabb87164baa7c28006404723b76c4449`, app 422,032 bytes, SHA256 `23b2076ed3ba966dc211c6e2706ce78e8fc444693eeb6f050d7ad05d864aef81`. [Candidate archive](https://github.com/techrote/CYD-WANDERER/actions/runs/48901851572/artifacts/16582963253).

Software comparison baseline: frozen #6 `d830740d24ecd5405d8491469dba0b25e634b03a`, new app 419,648 bytes, SHA256 `eb969c34db412f92aa2152214d0adb0ccce24ad6a46506e369379c897e1e2fd2`. [Baseline archive](https://github.com/techrote/CYD-WANDERER/actions/runs/48901851572/artifacts/16584098399). This rebuild does not replace the actual pre-test physical rollback.

- Confirm current board/revision, 4 MB layout, app0 1,310,720 bytes at 0x10000, image/config hashes and restorable accepted pre-test bytes. Preserve progress and existing partition/NVS; do not mix component sets.
- At 40 MHz and matched seeds/poses, compare frozen #6 and all four candidate combinations: `v0/b0`, `v1/b0`, `v0/b1`, `v1/b1`. Both switches boot off on the candidate; #6 has neither. Pair one change at a time.
- Include camp, close blue wall, grazing angle, long view, ladder/connector, room restoration and sustained moving turns. Capture completed LCD frames/wall time, p50/p95/p99 from sufficient intervals, simulation rate/discarded ticks, touch drops, worst service gap and input age where measurable. No constant status polling; label diagnostic-image measurements separately.
- Check one-contact capture, centre drag across boundaries, release/fresh press, STOP, MENU/INSPECT/ladder interrupts, held input and modal return without stale movement. Verify old import/current roundtrip and no-reset transfers where applicable. Candidate retains #6 BOOT pause semantics; full008/009 have a different clean-HUD action.
- Acceptance: 12 FPS target / 10 FPS ambitious-route floor on predeclared windows, unchanged look/orientation cues, no reset/save corruption/new hitch/unintended movement, preserved steering feel, and recorded heap/stack headroom. Missing measurements remain unmeasured, not passes. Native's ordinary floor remains 20 FPS.
- Roll back to exact accepted pre-test bytes/configuration on corruption, unintended motion, reset, new hitch, source mismatch or failed acceptance window. Below-floor true-3D work remains labelled research. Publish sanitized evidence and keep #9 open.

## Issue #10: full008/009 visual lane and separate controls research

Full008 source `738985df0dd2dbcb73e22ba2d0d1985ff9c7f600`, new app SHA256 `9a3eae7e062ff09e733201920845c4e385c5850cf830158c61dcd946e94a55c7`; [archive](https://github.com/techrote/CYD-WANDERER/actions/runs/48901851572/artifacts/16584476886). Full009 source `7c60facb13d1e231f5d9c6dae0314ba02574874e`, new app SHA256 `f5ef490536765e9c03e799937e4a09cd6146ec65c5399678b98b4a5939b866b2`; [archive](https://github.com/techrote/CYD-WANDERER/actions/runs/48902677596/artifacts/16584364833).

- These new rebuilds differ from the old physically flashed bytes. Compare only matched exact images/configurations; preserve the currently accepted physical rollback first.
- Use identical 40 MHz pose/route and HUD states. Compare full008,009 accent off,009 accent on and restored off. Require unchanged controls/glyphs/ladder cues, visible orientation, no new hitch, completed-frame measures and owner visual approval. A lamp sighting or unmatched camera window is insufficient.
- Edge-look remains a separate proposal and is not implemented here. If separately commissioned, require captured edge pitch with no heading/throttle change; centre drag crossing the edge without handoff; release and immediate fresh steering; STOP; ladder interrupt/resume; and MENU entry/exit, against the praised existing controls.
- Prefer the 640-byte u-table as the next memory-conscious projection experiment. First produce and qualify a separate linked image; current #16 artifacts are host/target-object evidence, not flashable firmware. No profiler in normal firmware and no 80 MHz default.
- On visual/input/save/cadence regression, restore exact pre-test bytes and retain the failure. Keep true-3D research active even below the 10 FPS ambitious floor; do not promote it as accepted hardware.
