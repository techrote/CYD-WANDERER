# Roofed 008 selective extraction — Draft/HOLD

## Selected base and scope

The only base is Frontiers #6 at `d830740d24ecd5405d8491469dba0b25e634b03a`, tree `53878ffbd48dfea922ca06c543ccde8edd56f0fb`. The branch carries only the joined four-row projection and strip-overlap mechanics derived from the retained Roofed 008 lineage. Both options boot off and are independently enabled with serial `v` and `b`. The existing default palette, voxel geometry, progression, input mapping, BOOT pause behavior, HUD, save namespace, 40 MHz clock and ordinary firmware targets remain the frozen #6 definitions.

The #6 to historical008 diff includes 34 files, 2,396 additions and 30 deletions, including distinct shading, controls, diagnostic clock probes, documentation and historical binary data. Green historical008 evidence is not blanket admission of that ancestry. There is no profiler, 80 MHz switch, surface art or warm/cool option in this selective image.

| Decision | Exact source | Reason and consumers |
| --- | --- | --- |
| reuse selectively | `225fa82` joined row design, `9d39029` strip design, frozen final source `738985df0dd2dbcb73e22ba2d0d1985ff9c7f600` | Roofed `Cavern`, `Session`, real board adapter; source rewrite keeps original `rayColor` and four-row acquisition cadence. |
| isolate | Historical008 `738985df0dd2dbcb73e22ba2d0d1985ff9c7f600`, tree `29cac65e708a6e7ce023f02482317ab1066135f0` | Preserve full shader/BOOT/probe build as its own comparison image; do not mix its acceptance into selective source. |
| isolate | Warm/cool009 `7c60facb13d1e231f5d9c6dae0314ba02574874e`, tree `674923b134238fd92a7559b88b1d6932c645901c` | Depends on 008 surface/Gouraud palette infrastructure; cannot be described as an independent performance commit. |
| defer | 010 profiling, 011 textures, 012 coherent spans | Separate research source and evidence; no normal-firmware profiler admission. |
| reject from infrastructure move | Lighting, world art, BOOT/HUD semantics, clock probes | Changed behavior and visual output require their own opt-in review. |

The Cavern web build gains its missing vendor include path because the selective projection now consumes the existing `visions::ComputeExecutor` contract. This build flag is a real consumer dependency, not a new shared renderer.

## Evidence boundaries

Before the cloud executor went offline, separately compiled frozen #6 and the first local extraction completed 106 sampled frames over three full routes with identical combined RGB565/ray/save digest `dbb59c4cb326c3f4`. Threaded projection, modeled borrowed-DMA-buffer ownership, odd strips and aborted-frame recovery passed that local witness. This does **not** qualify the later published commit: the final adapter switch checks, binary-transcript comparator, web include path and workflow were prepared after the outage. Fresh CI must qualify the exact published head.

The workflow explicitly checks out the PR head. Its event SHA may be GitHub's synthetic merge SHA; actual source SHA and tree, build receipts and artifact names preserve that distinction. Each of frozen006, historical008 and candidate008 is compiled independently with PlatformIO 6.1.18 and the versions fixed in that source's `platformio.ini`. The package validates the actual app partition, source input hashes, embedded source identity, linked ELF definitions, and fresh ZIP contents. New binaries are **PHYSICAL NOT RUN**, including reference-source rebuilds.

Historical board evidence stays in its original source:
- [008 COM9 report at dc71bc0](https://github.com/techrote/CYD-WANDERER/blob/dc71bc0a3dc4fbe94d600492d7f5dcf3bd7bfc8a/experiments/voxel-frontiers-003/docs/roofed-atlas-perf/COM9-SURFACE-008.md): approximately 12.47 FPS at one matched loaded Gouraud pose, 40 MHz; not a whole-route acceptance or a timing result for this selective grid image.
- [009 COM9 report at 8e86052](https://github.com/techrote/CYD-WANDERER/blob/8e860525651792c26ad19507954519c7d17e31ed/experiments/voxel-frontiers-003/docs/roofed-atlas-perf/COM9-ACCENT-009.md): exact flash/readback and owner lamp sighting; camera moved during the enabled window, so no matched-pose performance comparison.
- Historical 008 app SHA-256: `16f2a36939fa7c669ee458fac7d0dc81d86fd1a6ac458079d279bb425ec3cd3f`, 474,480 bytes.
- Historical 009 app SHA-256: `3377f7d67a330c42de64e291b9d3a80671c8cbba617ada875052847ba0261928`, 475,536 bytes.

## Review, physical comparison and rollback

Review this narrow performance-path PR against the exact frozen #6 base, before considering 009. Retain Draft/HOLD until exact-head CI, independent review and owner physical acceptance. Native012 remains its own stack.

A future authorized #9 session must identify the actual board and preserve its accepted application plus overwritten span first. Use the candidate's own package receipt and SHA-256. Compare default/reference, v only, b only, then v+b in paired order at identical camp, close-wall, grazing, long-view, ladder, room-restore and moving-turn poses. Keep 40 MHz, fixed render size, the same display/HUD/input conditions and sparse telemetry. Require no RGB565/scene/save drift, no stale or unintended motion, no queue drops, no worse touch service gaps or optical seams, and no recurring hitch. Roofed ambitions remain 12 FPS with 10 FPS floor for accepted ambitious routes; retain below-floor true-3D research with its measured failure.

On any corruption, gesture regression, persistent seam/hitch or unsafe save behavior, restore the exact pre-test app bytes and read back their hash. Reboot disables v/b; source rollback is `d830740d24ecd5405d8491469dba0b25e634b03a`. Do not claim a newly compiled same-source binary is the historical rollback image. Issue #10's edge-look proposal is not implemented here.

## Compute-contract consumer correction

Independent review of the first published head found a real dependency regression: the prepared-ray comparison and old-save import materializers could not find `visions/compute.h`; the isolated Xtensa object inspector had the same missing include. This failure remains part of the record. The correction inventories and materializes the exact header, adds the include path in native and target compiles, and extends the strict package verifier to check the materialized contract against Git.

| Consumer | Required evidence |
| --- | --- |
| normal host / real adapter / selected threaded witness | existing vendor include; exact-source native tests |
| separate cavern WASM | vendor include in `tools/build.py`; browser build gate |
| prepared-ray native and Xtensa comparison | explicit candidate compute header and inventory, native comparison, target supplement |
| old final003 save import | separate old/current materialized compute header and exact journal roundtrip |
| isolated target object resource inspector | compute input hash and target include; no linked-firmware or hardware claim |
| strict historical package verifier on candidate packages | exact expected dependency set and materialized-header byte equality |

Historical donor commits are unchanged. Fresh exact-head CI and independent readback must cover these corrected consumers before software qualification.

## Source-history and resource readback correction

The first corrected CI run compiled the image but the newly added old-save test failed because the firmware matrix checkout was shallow. The checkout now fetches full source history; this is required to materialize the exact frozen predecessors rather than relaxing the old-save gate. The adverse run is retained.

Initial exact-head `cdec75b2a8b97931fee68c14b635390558913498` package artifact `16582212571` was downloaded and its outer SHA-256 `56de31b64252bb2a325e686faa6f3316e6f12e1dbfc89dd48d6f2a895bb9626d` matched. Its app was 422,032 bytes in the actual 1,310,720-byte app0 partition; app SHA-256 `23b2076ed3ba966dc211c6e2706ce78e8fc444693eeb6f050d7ad05d864aef81`. The linked resource descriptor reported 25,376 static DRAM bytes, 62,803 IRAM bytes, 26,020 Session bytes, two 5,120-byte DMA strips and 4,096/8,192-byte worker/loop stacks. Accounted game/DMA/task payload was 48,548 bytes; driver/RTOS/allocator costs and actual peak heap remain unmeasured.

The actual target DWARF reported a 92-byte Projection object. Nonbanded source declares one in the loop and one in prepare: a conservative 184-byte object declaration budget before other frames. This is not physical stack high-water. The CI now recompiles only the cave and adapter translation units from PlatformIO's exact compilation database with `-fstack-usage`; the final firmware is not relinked or altered by that measurement. Target object inspectors remain separate witnesses. Later heads require their own binary receipts before these initial-head values can be reused.

## Explicit Session storage contract

The full historical host campaign exposed its frozen 26,016-byte Session assertion. The selected path adds one non-owning Projection pointer. Its exact budget is 26,020 bytes on the classic 32-bit target and 26,032 bytes on a 64-bit host (pointer plus alignment); the 25,932-byte Cavern arena and 64-byte journal are unchanged. The ladder-resume test now checks each supported pointer ABI explicitly rather than deleting the resource guard. The target descriptor validator requires exactly 26,020 Session bytes.

The general browser/media package consumers also carry strict ray-comparison and old-save inventories. They now require the added compute contract, verify its materialized bytes, and expect the nine-file save compatibility inventory. These are consumer corrections; no historical package, original report or effect source was replaced. The full campaign failure at the initial head remains adverse evidence until the corrected head passes.

## Package names and stack numbers

The internal matrix label `frozen006` means **PR #6 / Frontiers 004 at d830740d**, not a Roofed 006 revision. New package filenames and START-HERE use `PR6-Frontiers004-baseline`, `Roofed008-selective-performance-candidate`, `Roofed008-full-historical-source`, or `Roofed009-warm-cool-opt-in-source`. Historical source refs, prior archives and existing receipt labels are not renamed. Native 012 and Roofed research 012 remain unrelated targets.

## Compilation-database ordering failure

Run 48900845215 compiled all three firmware sources, then the new `pio ... -t compiledb` stage reconfigured the build directory and removed the normal build receipt. Strict packaging correctly rejected all three instead of delivering unbound images. The workflow now generates and saves the compilation database first, removes that untracked root file, performs the final normal image build with its exact receipt, and only then recompiles supplementary stack objects outside `.pio`. Receipt validation is unchanged; the failed run is retained.
