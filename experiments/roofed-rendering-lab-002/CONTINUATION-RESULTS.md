# Roofed per-ray cost reduction 002 — continuation results

**DRAFT / HOLD — research only.** Issue [#20](https://github.com/techrote/CYD-WANDERER/issues/20), draft [PR #21](https://github.com/techrote/CYD-WANDERER/pull/21). No board, flash, device or serial operation, deployment, release or mainline merge was performed. Previous U-table and adverse results remain independently selectable. This report selects profiles for a future separately authorized physical comparison, not production defaults. Host timing is not ESP32 cadence.

## Final balanced selection

All 812 Crystal Run, 284 Atlas and 260 Nightwood native cases; six balanced arm permutations per pose, two warmups and two recorded samples per invocation, same pinned CPU within each comparison. A = historical exact empty-prefix control `657a3ad390a6bc6463f3f8cbefd3db369e7b24c4`; B = original combined; C = one-factor ablation. B/C both pinned to `ef91b4449745d3366a6ba6ab213474d2aff6b970`. Full RGB/hit equality and per-sample identity checks pass; pixel and hit corruption negative controls reject. 48,816 retained timing samples. Predeclared C admission: median C/B <= .99, p95 <= 1.05, worst <= 1.10; separate exact, worker, mode and build qualification also required.

| Scene | B/A median | C/A median | C/B median | C/B p95 | C/B worst | C/B slower poses | Selected |
|---|---:|---:|---:|---:|---:|---:|---|
| Crystal | .90402273 | .90659575 | 1.00467535 | 1.01919623 | 1.03048327 | 612/812 | B |
| Atlas | .65862120 | .61818198 | .94340235 | .98154244 | .98714431 | 0/284 | C |
| Nightwood | .81383069 | .77851649 | .95735263 | .97274301 | .97720883 | 0/260 | C |

Selected same-run median host projection reductions vs A: Crystal 9.60%, Atlas 38.18%, Nightwood 22.15%. No selected pose slower than A. [Balanced triad](https://github.com/techrote/CYD-WANDERER/actions/runs/48998641061). Do not multiply results from independent machines or add individual gains. Earlier original B comparisons vs historical scalar/prefix/best individual gave Crystal -20.32/-9.83/-8.48%, Atlas -23.66/-33.64/-18.67%, Nightwood -10.97/-13.32/-13.16%. These are separate experiments, not estimates for selected C arms.

| Scene | Selected environment | Additional flags beyond native prefix |
|---|---|---|
| Crystal | cyd-cavern-crystal-run-lab-combined | AXIS_SHADE, CORNER_STRIDE, NATIVE_U_TABLE, SHARED_Y, FAST_Y |
| Atlas | cyd-cavern-atlas-lab-combined-ablation | AXIS_SHADE, CORNER_STRIDE, MIXED_DDA, NATIVE_U_TABLE, SHARED_Y, FAST_Y |
| Nightwood | cyd-cavern-nightwood-lab-combined-ablation | AXIS_SHADE, CORNER_STRIDE, MATERIAL_LUT, NATIVE_U_TABLE |

Flags have CAVERN_LAB_ prefix and value 1. No XZ scratch reuse, approximate fixed-point traversal, reduced resolution, camera restriction, or scene simplification enters selected profiles.

## Individual and adverse experiments

Full-population median paired host projection percent change vs frozen prefix (negative faster):

| Exact experiment | Crystal | Atlas | Nightwood |
|---|---:|---:|---:|
| U-table | -5.01% | -2.12% | -6.64% |
| Axis shading | -3.07% | -6.47% | -1.76% |
| Corner stride | -2.90% | -3.16% | -1.41% |
| Refined fast Y | +0.15% | -4.20% | not selected |
| Guarded mixed DDA | not selected | -18.32% | not selected |
| Material LUT | not selected | n/a | -3.25% |
| Zero-pitch XZ cache | -1.85% | not selected | not selected |

Earlier smaller cohorts: initial shared-Y +3.03/+4.09/+3.54%; grouped prefix +0.13/+0.03/-0.48%; axis shading -2.17/-6.13/-7.61%; material +0.04 Crystal/-2.93 Nightwood; mixed DDA +5.31/-14.36/+11.58%. Exact binade jump +38.94/+0.08/+17.09% (Atlas worst >48%); bit-event ordering +3.39/-0.87/+13.62%; integer binade suffix +29.20/+13.14/+60.98%. Smoke-cohort timings are not substitutes for full population. Row-base, fog and fade remain independent, generally neutral/adverse. Exact comparisons pass; negative timing is not grounds for removing records.

Approximate fixed-point DDA suffix isolated and rejected for exact profiles. Full native accuracy and timing plus 240 moving frames per arm; registered reference/difference and depth histograms retained:

| Scene/precision | Native changed pixels | Hit-presence errors | Both-hit wrong identities | Native max both-hit depth error (cells) | Moving max (cells) | Host projection change |
|---|---:|---:|---:|---:|---:|---:|
| Crystal Q16 | 7857 | 198 | 1862 | 18.2514 | 40.32 | +7.71% |
| Crystal Q20 | 547 | 0 | 250 | .7071 | 2.023 | +3.78% |
| Atlas Q16 | 760 | 2 | 180 | 7.6478 | 1.833 | +2.04% |
| Atlas Q20 | 42 | 0 | 2 | 6.0370 | .47466 | +4.41% |
| Nightwood Q16 | 6210 | 492 | 420 | 3.7723 | 12.818 | +8.15% |
| Nightwood Q20 | 626 | 180 | 390 | 3.7723 | 1.399 | +12.31% |

Reciprocal certificates recip8/recip11 each check 12,391,704 cases with zero mismatch; fallback 78,210/79,196. Native equality and builds pass; host smoke regressions Crystal +26.36/+16.05%, Atlas +27.73/+21.50%, Nightwood +42.20/+38.79%. Retain without selecting.

All-pitch mirrored products independently certify 2,621,440 products and 20,971,520 components, zero mismatch; full RGB/hit/adversarial/threaded/mode checks, six source-matched target images. Frame-local 1,280-byte Projection table does not alias image storage. Median projection ratio vs U-table: Crystal .98953423 (76/812 slower), Atlas .99443852 (48/284 slower), Nightwood 1.00847050 (234/260 slower). Vs prefix: .94300337/.96343168/.93622357. Small Crystal gain with larger local/stack footprint; retain optional, not fold into selected profiles without device and stack evidence. Runtime source `a7e9f8799c181a683252561b014ec014175e59da`, workflow head `26d935eabdc7323933ff0fa803c56b3d89d882c4` explicitly checks it out.

## Lower-overhead attribution

Eight independently enabled phase probes retain 812 exact Crystal cases each. Median observer effect vs prefix: direction +2.10%, reciprocal +2.79%, prefix +0.30%, suffix +3.00%, shaped +0.44%, shading +2.65%, row -0.83% (noise), frame +0.55%, vs earlier fused +14.46%. Host clock-pair overhead around 20–29 ns, close to cheap per-ray probes; do not assign precise absolute CPU shares or sum separately instrumented timings. Batch-replay trace on 8 representative poses/scene: isolated axis shading -15.58/-18.82/-14.65%, corner stride -10.32/-7.62/-9.46%. Nightwood material traversal with setup -12.46%, trace only -1.58%; Crystal little benefit. Batch replay changes cache/work context. Target diagnostics linked; no target cycle samples collected.

## Ownership, provenance and adverse records

Initial cross-mode witness incorrectly expected physical rather than logical row parity for interlaced paired rows; five jobs in 48997225163 and one combined job in 48997419923 failed. Preserved; corrected only witness/workflow at `7cdf7b2dfa0c9ceed91488751504effc9daf8867`. All 15 corrected mode jobs pass (528 Crystal / 264 Atlas or Nightwood per variant); 1,056 frames across B profiles. Matched ablation modes pass. XZ direct unsupported Native -> Noise transition produces 7,580 changed pixels on one frame; adapter-style full refresh passes all 528. New mirror-products avoids image overlap and both direct and adapter tests pass. Do not select XZ cache.

16 original research campaigns (including round-one), 221 jobs: 215 success and 6 harness failures retained. Archive jobs additional. First archive verification all 5 jobs pass, including 124 host original ZIPs and 15 matched target ZIPs. Initial final archive failed 12 source-binding checks due to intentional frozen checkout. [Corrected final archive](https://github.com/techrote/CYD-WANDERER/actions/runs/49000015020) 15/15 pass. First failed audit retained, not a renderer/target compile failure. Original failed artifact records and original run logs remain linked. No mainline promotion.

## Source-matched app-only handoff

All 15 images from clean commit `ef91b4449745d3366a6ba6ab213474d2aff6b970`, tree `2fbf423d816f70c12178334fe83c131468c37512`; [matched build run](https://github.com/techrote/CYD-WANDERER/actions/runs/48998146981), [independent archive audit](https://github.com/techrote/CYD-WANDERER/actions/runs/48999331793). Audit checks committed source files, tree, original archive SHA/CRC, linked app/ELF/map/resources SHA and embedded fingerprint. Installed dependency and compiler environment inventories recorded from original builds, not independently recompiled on archive runner. Static DRAM Crystal/Atlas/Nightwood 25520/25488/25480 B, IRAM 62803 B; engine prefix/selected 32532/28352/31188 B. No additional engine bytes in selected builds. Static entries are not dynamic stack high-water.

| Scene | Arm | App bytes | SHA-256 |
|---|---|---:|---|
| Crystal | prefix | 476528 | ac0ab79fee13c3deb66a087e6a05d5758967bc25232df51293d08e2e029bcd65 |
| Crystal | B selected | 480848 | 11e736b47c9c00040e4bda6edb543f69aa8d9ab232d147c8007de51aa20853d8 |
| Atlas | prefix | 492112 | c2540b933bedcb3839a74c569048263b6ee28528a5dda8f09bcc06d917160aac |
| Atlas | C selected | 497712 | a602c538eff6ce9c5d8d4ea15b86c4fb25608177a472b66a3565059f28803fc2 |
| Nightwood | prefix | 471152 | 5faa2e2569fb99a526350f8e26e3ca1368a8ac1dbc542e2721b6d0ba07dc3c33 |
| Nightwood | C selected | 478384 | 68530d9e8fbc575b363e5841cfd068292a6a13d99d8267c545851de4b5934dee |

[15 matched app-only ZIP](https://github.com/techrote/CYD-WANDERER/actions/runs/48999331793/artifacts/16627084244) · [all matched original linked archives](https://github.com/techrote/CYD-WANDERER/actions/runs/48999331793/artifacts/16627410875) · [host evidence](https://github.com/techrote/CYD-WANDERER/actions/runs/48999331793/artifacts/16626474062) · [final triad/products original archives](https://github.com/techrote/CYD-WANDERER/actions/runs/49000015020/artifacts/16627189819). All flags/hashes inside. App-only excludes bootloader/partitions/NVS; not flash authorization.

## Finite owner physical campaign — NOT RUN

Separate owner approval required; no automatic deployment. Resolve inherited rollback and bounded-wait/CAV3/CRY1 holds from #20; identify board, active app slot, verified backup/restore and application hashes before any future action. Stock CYD, same clocks 240 MHz CPU / 40 MHz SPI, 320x240 fresh HUDless mode 3, surface32 vertex lighting, dual-core four-row jobs, genuine shaped geometry, unchanged input/control. Compare same-source prefix A vs selected B/C, with scalar and best individual as controls. Begin Crystal H and A cap64/128 fixed poses and recorded moving route; then Atlas/Nightwood. Balanced ABBA/BAAB blocks, warmups, distinct post-warmup presents, quiet buffered telemetry instead of repeated serial polling. Record p50/p95/p99/max projection and complete present, conversion/panel/worker timing, input service gap/dropped ticks, clock and heap/largest block/stack high-water; optical cadence if available. Reject identity/control/geometry/visual or stability regression and assess tail latency/dynamic margins. Separate lean-instrumented cycle attribution with observer-effect control; not speed-promotion images.

Prior H128 prefix: 341.87 ms projection; quiet present 354 ms (~2.82 firmware presents/s); 916,496 of 1,275,608 logical events skipped, not a time share. No extrapolated device FPS from Linux. HOLD until actual separately authorized hardware evidence and existing blockers resolved.

## Campaign ledger

| Campaign | Run | Source |
|---|---|---|
| Round one | [48992143359](https://github.com/techrote/CYD-WANDERER/actions/runs/48992143359) | `fcada4891ffde94395c7df2c64602cb213a13320` |
| Exact second round and lean phases | [48994688018](https://github.com/techrote/CYD-WANDERER/actions/runs/48994688018) | `1808aa75c98955739ee5abff72e64910e48e7675` |
| Fixed-point accuracy | [48995017168](https://github.com/techrote/CYD-WANDERER/actions/runs/48995017168) | `46f67c012cae4ba37230a07d0877b5d97e0e491e` |
| Full individual | [48995414442](https://github.com/techrote/CYD-WANDERER/actions/runs/48995414442) | `670c11179af32007750349575ae67b90b00c5d42` |
| Refined kernels | [48995762017](https://github.com/techrote/CYD-WANDERER/actions/runs/48995762017) | `33dbc608a3374e6beafe20a208344551ac8d5492` |
| Event/bit DDA | [48996143658](https://github.com/techrote/CYD-WANDERER/actions/runs/48996143658) | `f86753a0ec74ce9b10810d475ab2afc50ef4dd28` |
| Refined full | [48996451545](https://github.com/techrote/CYD-WANDERER/actions/runs/48996451545) | `a9517596e01e1dd480053067217a1ddfe55daac2` |
| Batch replay | [48996787947](https://github.com/techrote/CYD-WANDERER/actions/runs/48996787947) | `c3e4ee906479bebf9acb7bc4b3227aa4579bb0fe` |
| Original modes (adverse) | [48997225163](https://github.com/techrote/CYD-WANDERER/actions/runs/48997225163) | `f82f622a1e7c9b353272ff812608723d7a7bca6c` |
| Combined original (mode harness failure retained) | [48997419923](https://github.com/techrote/CYD-WANDERER/actions/runs/48997419923) | `7700012dd24159fd974aafd65851c78da19199a9` |
| Corrected modes | [48997578074](https://github.com/techrote/CYD-WANDERER/actions/runs/48997578074) | `7cdf7b2dfa0c9ceed91488751504effc9daf8867` |
| Matched app builds / ablation | [48998146981](https://github.com/techrote/CYD-WANDERER/actions/runs/48998146981) | `ef91b4449745d3366a6ba6ab213474d2aff6b970` |
| Reciprocal | [48998330883](https://github.com/techrote/CYD-WANDERER/actions/runs/48998330883) | `713c39cd399a8ff9b52736081da04e4bc0d33cdd` |
| Product certificate | [48998570425](https://github.com/techrote/CYD-WANDERER/actions/runs/48998570425) | `a7e9f8799c181a683252561b014ec014175e59da` |
| Balanced triad | [48998641061](https://github.com/techrote/CYD-WANDERER/actions/runs/48998641061) | `70892342e7e637b90905e5ac720afd731419e662` |
| Products full (runtime a7e9) | [48998823935](https://github.com/techrote/CYD-WANDERER/actions/runs/48998823935) | `26d935eabdc7323933ff0fa803c56b3d89d882c4` |
| Evidence audit | [48999331793](https://github.com/techrote/CYD-WANDERER/actions/runs/48999331793) | `0152cb2b094934121769706e0566b7bc7ca7ff03` |
| Initial final archive (adverse) | [48999869467](https://github.com/techrote/CYD-WANDERER/actions/runs/48999869467) | `d276196e962cbe7facdf49030b163772047fb63f` |
| Corrected final archive | [49000015020](https://github.com/techrote/CYD-WANDERER/actions/runs/49000015020) | `429db9e537f0981a6c625c89ea9769334a9dd120` |
