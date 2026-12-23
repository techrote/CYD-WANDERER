# Renderer evidence and selective merge order

Status: evidence reconciliation only, Draft/HOLD. This note records independent lines of work. It does not change source selection or physical acceptance, ship firmware, or combine research targets.

## Roof Atlas: three distinct receipts

The [Roof Atlas evidence index](ROOF-ATLAS-EVIDENCE.md) now recovers the two
COM14 Fullscreen 001 receipts at source `5ff82123`, tree `a71aef97`.
That source is already an ancestor of qualified `5ba41293`; recording evidence
requires no firmware integration. Keep this run separate from the earlier
`aa8b0459` fixed 240×200 host witness and the following COM13 record.
PRs #13/#14/#19/#21 and this #23 remain distinct drafts, not prerequisites
for indexing those historical receipts.

## COM13: fullscreen Auto 3 Settle, orientation 005

- [Exact source e132eca](https://github.com/techrote/CYD-WANDERER/commit/e132eca60475f6a5d2753f8ce89dd5cc904637eb), reachable on `dot/roofed-atlas-orientation-qualified`; [exact app archive 8385f37](https://github.com/techrote/CYD-WANDERER/commit/8385f372675137c57eba0aea6ea203a8225eb288). App-only write: 498,656 bytes, SHA-256 `1d0cebf88222c5083c512fe9be74fedfd218ce2fae3c504cdcf9b906c7bce5ee`; protected regions unchanged; COM14 untouched.
- [Physical COM13 record, raw logs and readback](https://github.com/techrote/CYD-WANDERER/blob/5ba412931ae112f9c02be95492fcb7d65042b98b/experiments/roofed-portrait-240x200/orientation-005/COM13.md). Same-board, 80 MHz LCD, portrait–landscape–landscape–portrait, four passes of 70 frames. 276 timing rows after first-frame exclusions; all 70 pose hashes and ray counts matched; no synthetic-route input drops, native aborts or collisions.
- Portrait versus landscape presents/s: native **3.55 / 3.52**, half **9.21 / 10.64**, third **17.52 / 18.92**, mixed **6.41 / 6.66**. Counts per tier are 76,800 / 19,200 / 8,560 rays; 76,800 panel pixels presented per frame. The one-frame half-res bridge preceded native after both turns. Field of view and traversal work can differ at matched poses. These are firmware presents, not optical refresh or physical-touch latency; the test does not measure the originally observed hitch perceptually.

## PR lanes

| PR | Frozen candidate and base | Qualification and disposition |
|---|---|---|
| [#12](https://github.com/techrote/CYD-WANDERER/pull/12) | `e29ca0a39ea1d4b3c88426c0cdcdf47e19c23c3b` → main | Both source-and-compatibility runs passed; [exact-head](https://github.com/techrote/CYD-WANDERER/actions/runs/48900175208), [PR](https://github.com/techrote/CYD-WANDERER/actions/runs/48900181236). First narrow admission candidate. It adds custody/save/input tests, no firmware behavior. No physical test claim. |
| [#13](https://github.com/techrote/CYD-WANDERER/pull/13) | `bf9dc27dabb87164baa7c28006404723b76c4449` → frozen [#6](https://github.com/techrote/CYD-WANDERER/pull/6) `d830740d24ecd5405d8491469dba0b25e634b03a` | [4/4 host/build](https://github.com/techrote/CYD-WANDERER/actions/runs/48901851572); independent 299 frames exact with default flags. Joined projection and strip overlap are separately opt-in; keep 40 MHz/default output/no save/control changes. Do not use COM13 005 as a substitute for this source's own physical A/B. |
| [#18](https://github.com/techrote/CYD-WANDERER/pull/18), [#21](https://github.com/techrote/CYD-WANDERER/pull/21) | `1203d486942acb042391a7ff7b08b4cff2f1bb4e`, `4e9f6e9292978684fa59b8384706699faefec4f3`; separate research bases | Scalar DDA and later exact per-ray setup/cost-attribution are separate. Host gains and compile-time matches are not ESP32 FPS. #21 inherits bounded-wait and CAV3/CRY1 holds. Not part of the fullscreen demo or #13. |

Next: reconfirm #12 head and CI before any Ready/merge decision. Preserve the exact 005 app as an experimental comparator. Keep source-qualified productivity changes independent from Roofed Atlas and research firmware. See [VISI0NS hardware context](https://github.com/techrote/CYD-VISI0NS/tree/480e4229c9ca088a7350574baa01aea9fd1d46f7/experiments/lcd-clock-trial/evidence) for distinct 80 MHz workloads. ESPluster's acceleration/streaming is an independent programme, not a substitute for live traversal evidence.

## Admission update: #12 merged

Owner authorized the narrow infrastructure merge. [Merge 4ad7f14](https://github.com/techrote/CYD-WANDERER/commit/4ad7f143d2a0d8ccd8ba0a5401c0fab232466d9c) was verified on main. Parents are the pinned main and reviewed e29ca0a; its tree is `b2da2c2444372bb82ea3fa55884a5b70b0a4a4a5`, identical to the qualified PR head. All ten PR paths were additions limited to Actions, selective-mergedown test tools and evidence docs. The workflow token is read-only and qualification checked the actual head. No firmware, #13, experimental build or board changed.
