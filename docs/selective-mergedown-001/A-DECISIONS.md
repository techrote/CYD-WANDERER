# Selective mergedown 001: lineage and compatibility guard

**Draft/HOLD. PHYSICAL NOT RUN.** This main-based topic adds read-only source custody checks and separately compiled compatibility witnesses. It does not transplant firmware, change a renderer, combine images or promote a donor.

## Why this is the narrow common change

Pinned main is `c6e517f8e944f3591f6745862ce76149a28e50f5`, tree `cfc56b7b7d3bf795530629806908d99768811f01`. Its root firmware is an archived standalone prototype. The native walker is delivered as a complete patch applied to an external historical VISI0NS donor; Frontiers contains a separate self-contained portfolio and Roofed source scope. There is no common runtime on main to which both can safely be redirected by a small merge.

The common deliverable is therefore a source and compatibility gate. Every runtime remains in its own original lineage. Native fractional steering, native forest projection, and Roofed shading/projection remain target-specific. Their successful donor tests do not authorize importing their full ancestry.

## Exact source and dependency matrix

The machine-readable [pins](../../tools/selective_mergedown/pins.json) record all thirteen source/tree pairs, including main, seven PR heads and five Roofed/research references. All seven PR heads matched the user's frozen heads at intake. The recorded PR bases are metadata, not a claim that each PR's entire ancestry is eligible.

| Consumer | Source form and dependencies | Decision |
| --- | --- | --- |
| Archived main prototype | Root `src/`, root PlatformIO target `cyd`; no native patch or Frontiers runtime | Preserve unchanged |
| Native #1 → #5 → #7 | `wanderer-005..012` complete patch archives; qualified 012 patch applies directly to historical donor `8a5cab55e814993361ba0aa3724746eacaa110a4` | Isolate; no sibling checkout in this mission |
| Tangents #2 | `experiments/voxel-tangents-001`; three independent firmware environments | Preserve separate archive |
| Expeditions #3 → Frontiers #4 → #6 | Separate `experiments/voxel-expeditions-002` and `experiments/voxel-frontiers-003` scopes | Preserve predecessors; qualify only explicit successor changes |
| Roofed 008 | App source `738985df0dd2dbcb73e22ba2d0d1985ff9c7f600`; optional `cyd-cavern-research` environment in Frontiers scope | Isolate performance extraction on #6 |
| Roofed 009 | `7c60facb13d1e231f5d9c6dae0314ba02574874e`; warm/cool changes | Separate opt-in visual follow-up |
| Roofed 010/011/012 | Profiler, strata texture, coherent-span prototype respectively | Research only; not native 012 |

The complete #6→008 diff changes input ownership, BOOT/HUD semantics, lighting/surface modes, projection, board-clock control, tests and bench evidence. It is not an independent exact-output-only patch. In particular, `cleanWorld` removes HUD hit regions and gives the whole viewport to a captured world gesture; BOOT changes from pause to a clean-HUD action. Those semantics must be disclosed or excluded from a performance extraction.

## Custody result and rollbacks

[Connector source readback](A-SOURCE-READBACK.json) independently checks thirteen complete, untruncated Git tree responses and twenty-four preservation boundaries. All boundaries passed. The fifteen protected main runtime, build, test and historical patch files remain identical in every listed donor. Tangents and Expeditions archives remain identical in their successors through Roofed008/009. The native008 archive survives native011/012, and native011 survives native012.

This source-custody result is not a compiler or hardware result. The read-only local audit reproduces it from Git objects and records merge bases. Following independent review, it additionally checks pinned main against the current integration HEAD, rejects extra files in protected scopes, and protects both original physical commissioning records. The current gate has seventeen protected files and twenty-five boundaries. The tool refuses an existing report path.

Rollback identities were captured before changing source. For this topic, rollback is pinned main above. For a Roofed candidate, restore the complete matched #6 package bound to `d830740d24ecd5405d8491469dba0b25e634b03a` or the separately authenticated 008 package as directed by that topic's manifest. Native008 remains the physical turning reference; neither its complete patch nor COM13 preservation archive is rewritten. Flash operations remain outside this mission.

## Reproduction and meaning of tests

From a checkout containing the frozen Git objects:

```sh
python3 tools/selective_mergedown/audit.py --output /tmp/cyd-audit/source.json
python3 tools/selective_mergedown/compatibility.py --cxx g++-13 --output /tmp/cyd-compatibility
```

Both output locations must be new. The runner extracts only source text from exact Git objects into an isolated directory, records each source hash, builds each core independently with C++17, `-O2 -fno-fast-math -ffp-contract=off`, and records actual compiler version, commands and executable SHA-256.

The old campaign journal is produced by actual Expeditions002 gameplay, including a completed Sideworld route and separately selected mode settings. It is imported by each newer core. The old Roofed journal is produced by the actual Frontiers003 route to a restored instrument; later Roofed readers import those bytes. The independent Python side checks the 64-byte format and standard CRC32, exact persisted fields, and the campaign's intentional single revision increment. Each executable also checks a fresh roundtrip and rejects every one-byte corruption without mutating current progress.

For Frontiers-capable sources, the witness additionally enters scene8 through the public API, obtains an actual VEX2 version2 / FR recipe2 save and imports it without changing persisted fields. A separately labelled historical-format recipe1 fixture places checkpoint2 east of closed west shutters; the production importer must preserve its relay and migrate it to reachable checkpoint1. This serialized migration fixture is not described as a completed gameplay traversal. Native012 has no corresponding durable campaign format and is not a consumer of this test.

Single-contact ownership is checked for all three portfolio modes across MENU/world boundaries, cancellation, held-key repetition, mode changes and modal roundtrips. Production Session/Engine checks cover paused simulation, frame mutation fences and in-process scene transfers where applicable. Roofed008/009 additionally exercise the public BOOT/HUD behavior when that API exists. These tests are host-native witnesses; they do not model real touch, SPI DMA, flash cache, scheduler contention or physical NVS power loss. They report no CYD FPS.

The workflow checks out the actual PR head explicitly and stores source commit/tree and event in its artifact. It uses Ubuntu24.04 and GCC13; the exact compiler build is in the receipt. Its only network source is this repository. It does not fetch VISI0NS or another sibling repository.

## Qualification status and remaining holds

The initial local executor went offline before compilation. The recoverable connector checkpoint `4cd29fb1ec76f0123f9c57d5adc8fc561aa0417a`, tree `c65934630ef4c868b2e2fba3773f1f3d401eecfd`, subsequently passed [exact-head push run 48899071418](https://github.com/techrote/CYD-WANDERER/actions/runs/48899071418). Its actual GCC13.3.0 native executions pass all nine source/core combinations, totaling 5,186 witness assertions. This covers historical source compatibility, not a new Roofed extraction candidate.

Artifact [16581347815](https://github.com/techrote/CYD-WANDERER/actions/runs/48899071418/artifacts/16581347815) is 2,087,306 bytes, SHA-256 `c63cd4077e85abbe11d614aa5502fc20c088dc4341b4bcfed154c107bf17e5f1`. After the executor returned, its complete downloaded identity, ZIP CRC, exact clean source context, all 594 archived source files against Git objects, nine binaries and journal outputs were rechecked. [Independent readback](A-READBACK-4cd29fb.json) records that result. `tools/selective_mergedown/readback.py` reproduces the artifact-to-Git join. The later current-HEAD source guard is a review correction and is qualified separately at its own exact workflow head.

Native-specific source reconstruction and linked isolation remain separate gates. This guard does not claim native runtime input or rendering has been re-executed. Native012's complete evaluation package contains its actual compiled ELF and patch, but not the full original donor source. The [native isolation HOLD](A-NATIVE-ISOLATION-HOLD.md) explains the linked extra-renderer evidence and the bounded follow-up needed.

No new firmware is built by this topic. Any new binaries from the companion Roofed topic require **PHYSICAL NOT RUN**, exact app/partition receipts, on-board input/BOOT/modal checks, completed-display cadence, heap/stack minima and route-specific acceptance. See standing issues [#9](https://github.com/techrote/CYD-WANDERER/issues/9) and [#10](https://github.com/techrote/CYD-WANDERER/issues/10).

Review this main-based guard first once its exact-head workflow passes. Runtime common extraction remains deferred. No main merge, donor closure, release promotion, flash or physical operation is requested.
