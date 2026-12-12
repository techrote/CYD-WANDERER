# CYD-WANDERER selective mergedown 001

**Draft / HOLD. Every newly compiled firmware image is PHYSICAL NOT RUN.**

Start with `CYD-WANDERER-SELECTIVE-001-HANDOFF.md` for the review order, exact source/CI identities, resource and performance findings, and physical follow-up.

## Try the software evaluator

Extract `evaluator/CYD-WANDERER-SELECTIVE-001-EVALUATOR.zip`. Open `web/cavern.html` for The Roofed Atlas or `web/index.html` for the portfolio. They run separately compiled C++ WebAssembly modules. A web server is not required. Historical gallery media are not included in this focused build.

This evaluator demonstrates simulation, rendering and browser controls. It does not measure CYD FPS or emulate ESP32 touch, SPI DMA, flash cache or RTOS contention.

## Review the firmware candidates

`firmware/` contains four separate authenticated packages: the PR6 / Frontiers004 baseline rebuild, the selected performance candidate, full historical008 rebuilt from its frozen source, and full009 warm/cool rebuilt from its frozen source. Each includes START-HERE, app/ELF/partition/source identities and compiler/package receipts. `TARGETS.json` maps their exact hashes and resources.

The selected candidate boots with the #6 grid, controls and 40 MHz reference. Its optional projection and overlap switches boot off. It is not the full008 visual/control image. Warm/cool009 depends on full008 and remains a separate optional lane.

No flash or release is authorized by this package. For any later authorized physical session, first read the standing issue and exact candidate's START-HERE instructions, identify the actual board and preserve its accepted pre-test bytes/configuration. A fresh baseline rebuild is not an already accepted physical rollback.

## Evidence and preservation

`evidence/` contains parent and independent source/archive readbacks, CI provenance, compatibility evidence, ELF symbol records, performance reports, raw local measurements and per-pose timing distributions. `research/` contains the earlier and corrected hosted experiment archives, including patches, CSV, Xtensa objects and stack receipts. Neither research variant is a linked flashable image.

`historical/COM13-WANDERER-008-preservation.zip` is the original native008 component backup, unchanged. It is not a full device or NVS backup. Original Tangents, Expeditions and native012 archives remain separate downloads; their authentic identities are recorded in the handoff and custody evidence.

`SHA256SUMS` covers every member of this outer handoff except itself. The inner firmware/evaluator archives retain their own unchanged manifests. The handoff receipt separately identifies the final outer ZIP.
