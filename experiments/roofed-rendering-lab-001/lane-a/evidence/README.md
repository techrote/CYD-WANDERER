# Evidence index

**Host-only rendering/timing, plus linked-target inspection. Physical operation was not run.** The frozen expanded-scene runtime source is `657a3ad390a6bc6463f3f8cbefd3db369e7b24c4`; it is equivalent to local `c89986d`. Its predecessor `9b576bd` differs only by nine GCC 8 lambda return annotations. Fresh strict host executables are identical across that change. See `source-map.json` and `compiler-compatibility.json`.

## Authoritative retained runs

| Evidence | Meaning |
|---|---|
| `final-host/{crystal,atlas,nightwood}/build-receipt.json` | Pinned public scalar control, exact flags/compiler, source inventories and executable hashes |
| `final-host/*/equality/comparison.json` | Full 812/284/260 native RGB565 and hit-stream comparisons; zero byte/identity differences |
| `final-host/*/negative-{pixel,hit}/comparison.json` | Oracle rejects independent deliberate pixel/hit changes |
| `final-host/*/adversarial.json` | 2,097,152 independent traversal rays per scene; forced certificate, bound checks and overbroad negative |
| `paired-pinned-full-crystal/{summary,analysis,run-receipt}.json` | Authoritative 812-pose timing versus the independent parent scalar binary; all 19,488 samples retained |
| `paired-pinned-full-atlas/`, `paired-pinned-full-nightwood/` | Separate full native populations: 284 and 260 poses, 6,816 and 6,240 retained measurements; both regress overall |
| `selected-tail-recheck/` | Separately labelled ten-pose repeat, 48 measurements per backend/pose; never replaces the full run |
| `work-full-{crystal,atlas,nightwood}.csv` | Actual logical events, prefix events, certificate cost/bounds, unchanged shaped checks |
| `summary/host-summary.json`, `summary/scene-summaries.json` | Reproducible aggregate and per-stage summaries, slowest poses, exact input CSV hashes |
| `summary/host-work-and-variation.{png,svg}` | Work-removal and worst-pose timing plots, with all slow samples retained |
| `visuals/` | Five registered native image pairs/differences and raw RGB565/executable hashes |
| `threaded-*.json`, `threaded-build-receipt.json` | Actual host threads, 80 native pairs, 3,600 joined jobs and 4/8-row service/strip/counter parity |
| `host-sizes.json`, `host-environment.json` | Host storage and available CPU/clock facts; no target inference |
| `target-observations.json`, `*-ray-prepared.asm` | Selected facts from source-bound lane C target packages; static function/layout observations |
| `adversarial-sanitize.json`, `test-development-notes.md` | Crystal ASan/UBSan result and the explicit unavailable LeakSanitizer limitation |

The full raw repeated CSVs and exact Linux host executables are in the separately delivered **`rooflab001-lane-a-host-evidence.zip`**. `host-artifact-manifest.json` records its SHA-256, size, member count and source pins. The ZIP contains its own member-hash manifest and an archive README with commands that run the already-built binaries. It also contains the raw files omitted from the compact Git tree. It stores no giant first-hit transcript: equality was streamed and hashed directly.

After unpacking to a new directory, `tools/compare_streams.py` can run the packaged Crystal/Atlas/Longwood executables directly. Their qualified runtime is Linux x86-64, glibc 2.41 and the GCC 14.2 libstdc++/libgcc libraries; a minimum symbol-version requirement was not established. For other hosts, check out `research/roofed-lab001-exact` and use the source runner in the lane README. Exact rebuild commands are also in the ZIP README. The binaries are host executables, not ESP32 images.

## Preliminary and rejected evidence

Earlier `full-*-parity`, `pinned-full-crystal-parity` and `final-pinned-full-crystal-parity` directories preserve successive checkpoints in the raw archive; `final-host/` is the cleanly pinned final reproduction. Earlier same-tree `paired-smoke`, `paired-gated-smoke` and `paired-full-crystal` runs have a counter-augmented control and must not be presented as improvement over the authenticated parent. They remain labelled and preserved.

`prototype-*` and `cached-*` samples record the rejected X-run and repeated-brick bake-offs plus an early camera-prefix run with severe control drift. The two `rejected-*.patch` files retain the buildable failed hypotheses. Original prototype digest witnesses use a different 336-frame population; their hashes are not the shared 812-frame hashes.

Concurrent correctness CSV timing fields are deliberately not benchmark data. Each scene's host p50/p95/p99 are pooled over its own poses, while 0.97519 (Crystal), 1.01478 (Atlas) and 1.03056 (plain Longwood) are medians of paired per-pose medians. Scene populations are never pooled together into a headline. Per-pose p99 is not estimated from twelve samples. No failed/slow case is removed.
