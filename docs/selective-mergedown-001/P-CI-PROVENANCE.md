# Selective mergedown — authenticated donor and CI intake

**Disposition: Draft/HOLD. Physical operations: NONE. Every new binary: PHYSICAL NOT RUN.**

This is the parent evidence branch for [mission #11](https://github.com/techrote/CYD-WANDERER/issues/11). It records source custody and explicit qualification joins; it does not promote a firmware target. Main is pinned at `c6e517f8e944f3591f6745862ce76149a28e50f5`, tree `cfc56b7b7d3bf795530629806908d99768811f01`. All seven donor PR heads matched the supplied frozen ledger at intake.

## Frozen sources and rollback boundaries

| PR | Source | Tree | Lane |
| --- | --- | --- | --- |
| [#1 Course steering](https://github.com/techrote/CYD-WANDERER/pull/1) | `32f692c7a0603531149393045bf985794d2f3ec7` | `f2018302eec4bcdc331430c48b094fc3df78bf0a` | Native |
| [#2 Tangents](https://github.com/techrote/CYD-WANDERER/pull/2) | `bbc8293f35d3035cc28ba1631884af53911c07aa` | `68c6e747cd3d9a570f9655adc0526e970a73049c` | Research archive |
| [#3 Expeditions](https://github.com/techrote/CYD-WANDERER/pull/3) | `af09c3a8910d68a6d1b41f305efc4a26929e0617` | `d3ed14ff477f0be286843497f51d7cc2d2c1c797` | Frontiers ancestry |
| [#4 Frontiers 003](https://github.com/techrote/CYD-WANDERER/pull/4) | `e4c1ebc0b7634cd96e2f226e806f2dc767860263` | `c1f546898f2745ec9e615a10b43dba925af2cd94` | Frontiers |
| [#5 Native 011](https://github.com/techrote/CYD-WANDERER/pull/5) | `0ad0603e0c5511a6be1c26ff9bdf12efefd953a0` | `3812af4c2b02fc90ccd16269fd5fe8f43c77534c` | Native |
| [#6 Frontiers 004](https://github.com/techrote/CYD-WANDERER/pull/6) | `d830740d24ecd5405d8491469dba0b25e634b03a` | `53878ffbd48dfea922ca06c543ccde8edd56f0fb` | Roofed stack base |
| [#7 Native 012](https://github.com/techrote/CYD-WANDERER/pull/7) | `38d90e7ac1bfb149c77f94e0fc65c147fb64da58` | `324b217bfb0af8ada7effcba2d9a454e6ddd99a0` | Native |

Native #1 → #5 → #7 and Frontiers #3 → #4 → #6 remain distinct. A green descendant is not permission to copy its complete ancestry. The original main files and archived patches are protected; no source deletion or firmware promotion is part of this evidence branch.

## CI scope and exact checkout joins

| Donor/evidence | Run/event | Actual checkout or verified product | Scope |
| --- | --- | --- | --- |
| Tangents #2 | [48148789450](https://github.com/techrote/CYD-WANDERER/actions/runs/48148789450), pull_request | `203f116fae33480e9ea0cf71af4c61e6a31e6c35` | Six successful Tangents jobs. Synthetic merge tree equals frozen #2 tree `68c6e747cd3d9a570f9655adc0526e970a73049c`. |
| Supplied #3 run | [48190032661](https://github.com/techrote/CYD-WANDERER/actions/runs/48190032661), pull_request | `6e99c87bc95a9929d8a2f225f2eac9dcc3c26c66` | Six successful **inherited Tangents** jobs. Synthetic merge tree equals frozen #3 tree `d3ed14ff477f0be286843497f51d7cc2d2c1c797`; this does not change the workflow's scope. |
| Actual #3 exact-head Expeditions | [48190026277](https://github.com/techrote/CYD-WANDERER/actions/runs/48190026277), push | `af09c3a8910d68a6d1b41f305efc4a26929e0617` | Fourteen successful Expeditions jobs, including four extracted browser combinations. Found and authenticated during intake. |
| Historical Expeditions package | [48186818200](https://github.com/techrote/CYD-WANDERER/actions/runs/48186818200), push | `3a8515308dca8377aa9d3e894c9e65fe1e55ff52`, tree `adc38218988eaed51472ffba251e2d080874919b` | Fourteen successful jobs. Preserve these historical archives with their original source, independently of af09. |
| Frontiers #4 | [48649995658](https://github.com/techrote/CYD-WANDERER/actions/runs/48649995658), push | Frozen `e4c1ebc0...` | Fifteen successful jobs. |
| Native #5 | [48637338494](https://github.com/techrote/CYD-WANDERER/actions/runs/48637338494), pull_request | Explicit checkout `0ad0603e0c5511a6be1c26ff9bdf12efefd953a0` confirmed in firmware job log | Nine successful jobs; event metadata alone is not used as checkout proof. |
| Frontiers #6 | [48692383645](https://github.com/techrote/CYD-WANDERER/actions/runs/48692383645), push | Frozen `d830740d...`, tree `53878ffbd48dfea922ca06c543ccde8edd56f0fb` | Fifteen successful jobs. |
| #6 independent delivery review | [48694124148](https://github.com/techrote/CYD-WANDERER/actions/runs/48694124148), push | Review workflow `5aab9350596d428e59e5413771addf5aa327779c` explicitly verifies product `d830740d...` and its archives | One successful job. Eight warm-only views and eight normal-page WASM views exact. Controlled accelerated DOM replay, not real-time RAF. Reviewer explicitly did **not** recompile firmware/WASM. |
| Native #7 | [48683779544](https://github.com/techrote/CYD-WANDERER/actions/runs/48683779544), push | Frozen `38d90e7a...`, tree `324b217bfb0af8ada7effcba2d9a454e6ddd99a0` | Ten successful jobs. Conditional OS/media steps are recorded in raw job metadata rather than treated as extra passes. |
| #7 focused TSan | [48686165156](https://github.com/techrote/CYD-WANDERER/actions/runs/48686165156), push | Review workflow `9801b75e1e5d53dcfd950e88262f81910718785f` explicitly checks out frozen `38d90e7a...` | Moving-scenes and display-worker TSan witnesses started and passed. This is focused thread evidence, not a full physical acceptance. |

Raw API metadata and selected checkout/result log excerpts are preserved alongside this note. Successful job totals do not mean every conditional step ran. None of these CI results establishes physical touch, SPI DMA timing, flash-cache contention, board heap high-water or route-wide LCD FPS.

## Historical Roofed anchors

- Roofed 008 application source: `738985df0dd2dbcb73e22ba2d0d1985ff9c7f600`, tree `29cac65e708a6e7ce023f02482317ab1066135f0`. [COM9 report](https://github.com/techrote/CYD-WANDERER/blob/dc71bc0a3dc4fbe94d600492d7f5dcf3bd7bfc8a/experiments/voxel-frontiers-003/docs/roofed-atlas-perf/COM9-SURFACE-008.md) is a historical fixed-pose anchor: approximately 12.47 FPS at40MHz, projection approximately64ms, exposed DMA wait approximately1.2ms. It is not route-wide acceptance of a newly built candidate.
- Roofed 009 application source: `7c60facb13d1e231f5d9c6dae0314ba02574874e`, tree `674923b134238fd92a7559b88b1d6932c645901c`. [COM9 accent evidence](https://github.com/techrote/CYD-WANDERER/blob/8e860525651792c26ad19507954519c7d17e31ed/experiments/voxel-frontiers-003/docs/roofed-atlas-perf/COM9-ACCENT-009.md) authenticates a flash/readback and limited owner sighting, not matched-pose FPS or full visual acceptance.
- #6→008 includes lighting, surface detail and BOOT/HUD/input ownership changes in addition to performance work. Whole-history cherry-picking is rejected for the performance-only branch. Its extraction must preserve #6's output and behaviour; historical008 and optional009 remain distinct references.
- Roofed010 profiler,011 wall texture and012 coherent spans are separate research. Their numbering is unrelated to Native012. The normal performance target must exclude profiler logging.

## Intake execution interruption

The clean local checkout, initial source review, archive readbacks and several host witnesses completed before the executor went offline. The parent and three specialists continued through GitHub connector reads, isolated topic commits and exact-head CI. Any pre-outage local test is reported separately from the fresh published-commit CI; incomplete commands are not promoted to passes. No physical device or sibling repository was accessed by this mission.
