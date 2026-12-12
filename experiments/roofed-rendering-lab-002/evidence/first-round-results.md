# ROOFED-RENDERING 002 — first independent experiments, verified results
2026-12-12 UTC. Issue #20, draft PR #21. **EXPERIMENTAL / DRAFT / HOLD.**
Tested source fcada4891ffde94395c7df2c64602cb213a13320, tree 94c3aa9fd4fd166ccf42bdc5ff0f05323bf785e9. Source-pinned scalar A ae5675796c3487be1a1ffaa837423f1087fa46f0 and exact-prefix B 657a3ad390a6bc6463f3f8cbefd3db369e7b24c4. Mainline and #19 untouched. No physical operations. Existing save and bounded-wait HOLDs unchanged.

[Workflow run 48992143359](https://github.com/techrote/CYD-WANDERER/actions/runs/48992143359): all 19 jobs completed successfully. All 19 original ZIP artifacts independently downloaded, CRC checked, SHA-256 recorded below; clean exact source verified for all native/target receipts. All six linked firmware, ELF, map and resources files independently matched their recorded SHA-256. This is NOT target runtime qualification.

## Matched host experiments
12 native comparisons: 5,424 exact native frames, 416,563,200 sample positions across the four variants and three scenes. RGB565 and hit records streamed byte-for-byte against the frozen control; no identity mismatches, both hit and pixel corruption controls passed separately in every job. No new physical, parallel scheduling, or independent large adversarial campaign. Timings are the smoke selector, 16 Crystal poses and 12 each Atlas and Nightwood, 12 samples per arm per pose, ABBA BAAB with warmups, pinned CPU; 3,840 retained measurements. Ratios are median of paired pose ratios, p95 and worst of pose ratios, not p99 within each pose. Different hosted jobs may use different CPUs; do not compare their absolute times or extrapolate host ratios to ESP32.

| Scene | Experiment | Correct frames | Median B/A | p95 B/A | Worst B/A | Slower poses |
|---|---|---:|---:|---:|---:|---:|
| Crystal | U-table | 812 | .966045 | .981040 | .982041 | 0/16 |
| Crystal | XZ cache | 812 | .970001 | .978293 | .982812 | 0/16 |
| Atlas | U-table | 284 | .976556 | .993506 | .993507 | 0/12 |
| Atlas | XZ cache | 284 | 1.080813 | 1.184797 | 1.254742 | 9/12 |
| Nightwood | U-table | 260 | .933558 | .978484 | 1.002226 | 1/12 |
| Nightwood | XZ cache | 260 | 1.000252 | 1.010517 | 1.012830 | 6/12 |
| Crystal | cost prefix | 812 | 1.144571 | 1.181086 | 1.202696 | 16/16 |
| Crystal | cost scalar | 812 | 1.010524 | 1.055659 | 1.089148 | 16/16 |
| Atlas | cost prefix | 284 | 1.035123 | 1.040369 | 1.053971 | 10/12 |
| Atlas | cost scalar | 284 | 1.003863 | 1.046894 | 1.081238 | 6/12 |
| Nightwood | cost prefix | 260 | 1.115659 | 1.130184 | 1.133763 | 12/12 |
| Nightwood | cost scalar | 260 | 1.233069 | 1.253509 | 1.319666 | 12/12 |

Disposition: U-table first candidate for later quiet physical A/B (opt-in only); XZ cache retain as Crystal candidate only, adverse Atlas tails prevent general admission. Pitched fallback cases can also be faster in the Crystal XZ build; the measured improvement cannot be assigned solely to removed reciprocal work. No combined candidate yet.

## Computational attribution (host, diagnostic)
Rotating 1/64 samples, 1200 rays/frame. Medians of raw per-frame totals on Crystal, divided by 1200, approximate ns/sample. Scalar and prefix are separate hosted jobs, not matched absolute cost measurements. Shape is nested inside suffix; never add it twice. Job wall is not summed per-ray time.

| Phase | Scalar raw ns/sample | Prefix raw ns/sample |
|---|---:|---:|
| Direction | 25.02 | 29.62 |
| Reciprocal/setup | 26.62 | 30.28 |
| Prefix (scalar has no prefix work) | 24.13 | 45.92 |
| Suffix including shape | 138.24 | 100.69 |
| Shape nested | 5.52 | 6.52 |
| Shading | 49.24 | 51.81 |
| Clock pair floor | 23.81 | 22.19 |

Scalar's empty prefix demonstrates the measurement floor; direction and reciprocal attribution on x86 is near that floor. Prefix instrumentation overhead +14.46% Crystal, +3.51% Atlas, +11.57% Nightwood. Scalar overhead +1.05%, +0.39%, +23.31%, respectively. **Do not claim precise phase percentages or low-perturbation measurement.** The suffix is the largest observable raw phase, shading is a distinct substantial phase; ESP32 reciprocal hypothesis independently supported by the linked division helper. Physical attribution pending. Next diagnostic should use one phase per build or rotating phase cohorts and matched overhead controls. Material reads currently counted, not timed separately. Physical evidence from #19 remains the performance anchor: H128 341.87 ms projection and 354 ms complete quiet period, 916496/1275608 logical events skipped by prefix; not a fraction of time.

## Adverse arithmetic experiments (strict binary32)
Local G++ 14.2 and hosted G++ 13.3 independently reproduced identical counts: zero-pitch setup 19,660,800 comparisons / 0 mismatches; U-table 68,812,800 / 0. Replacing repeated float adds by multiply-and-add differed in 887,356/1,000,000 sequences. Exact-reciprocal-seeded 12-bit truncation plus Newton iteration differed in 456,867/1,000,000 cases, max 2 ULP. The latter is only an adverse numerical witness, not a demonstrated faster reciprocal. Neither shortcut admitted.

## Linked classic ESP32 build audit (Crystal)
All six target images use native 320x240, 76800 fresh samples, no PSRAM requirement. Static DRAM 25,520 B and IRAM sections 62,803 B in all six builds. Target GCC 8.4.0. No measurement of heap minima, stack high-water, input latency, physical frame rate or power recovery. New reference builds are not the previously physically qualified binary identities.

| Variant | App bytes | Engine bytes | Mode bytes | rayPrepared bytes | rayPrepared entry frame | projectThrough entry frame | startProjection entry frame |
|---|---:|---:|---:|---:|---:|---:|---:|
| scalar | 474848 | 32520 | 32420 | 1101 | 192 | 208 | 160 |
| prefix | 476528 | 32532 | 32432 | 1453 | 192 | 240 | 320 |
| U-table | 477840 | 32532 | 32432 | 1453 | 192 | 240 | 320 |
| XZ cache | 477264 | 32532 | 32432 | 1457 | 192 | 240 | 352 |
| scalar-cost | 476064 | 32640 | 32536 | 1457 | 192 | 1136 | 176 |
| prefix-cost | 477872 | 32656 | 32552 | 1817 | 192 | 1168 | 320 |

NativeU symbol verified at 0x3f408ecc, size 0x500 = 1280 B flash rodata. XZ cache mode storage unchanged (7680 B of existing inactive workspace reused); startProjection entry +32 B. Two direct __divsf3 references in rayPrepared remain for fallback; this is static, not a dynamic call count. Prefix-cost projectThrough frame grows +928 B; separate diagnostic only, physical stack margin must be verified before any authorized use. CCOUNT instructions present in linked cost variants. No default firmware selection changed.

Firmware SHA-256:
- scalar: 954b285056cac63a2342185ae8e9d5578a530215d69585560e0dc7edfa33d5ec
- prefix: abc5687bdf46076ce1a6d6c0fc55b246d3aff5159480041af6c7579a0195f9a4
- U-table: 9042c35314042f47ff62f7acd52e7a6cc7cf51c752b8dbe7c8d9efcf3b89617c
- XZ-cache: ec1e9001889039726b903c6dfa014ba7c0af1923e98b7ca3ac275c3568b37056
- scalar-cost: ec5254e0c415bb28b8e598355507d787d6104fffe0e6c2c11bccc7fb7b099518
- prefix-cost: ae8a65234a2331686c9089d7a5791d72fce741cd70bd9a63f223a9dc64d94f18

## Retained evidence and continuation
See artifact-index.json for every archive ID and downloaded ZIP SHA-256; raw timing CSV, comparison receipts, exact source manifests, negative controls, target maps, disassembly and app binaries are preserved in the original archives, separately downloaded and bundled for the owner. Pixel/hit raw streams were directly compared via FIFOs; they are not stored in the artifacts, but hashes, byte counts and mismatch evidence are. The evidence-only follow-up commit uses [skip ci] intentionally: tested runtime remains fcada489, not the evidence commit. Next independent candidates: exact row-shared Y recurrence/prefix event reduction; axis-specialized exact shading; lower-perturbation cycle attribution. Do not start combined admission until individual full workload timing, adversarial/worker/raster/ownership tests and authorized board evidence. #20 stays open; PR #21 stays draft.
