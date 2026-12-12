# Lane A result: exact empty-prefix acceleration

**Draft/HOLD. The candidate removes useful traversal work while preserving the tested native output. It is not a proven board speedup or a robust host tail improvement.** The full pinned Crystal host comparison has a median per-pose candidate/control ratio of **0.97519**: a 2.48% reduction by that statistic. **300 of 812 poses are slower**, and pooled p99 does not improve. Matched Atlas and plain Longwood host populations regress by 1.48% and 3.06% respectively. This is a small, exact experimental candidate for a later Crystal comparison, subject to the unresolved transport/worker hang gate below; it is not a generally faster Roofed renderer.

This lane delivers an implemented renderer change, strict host comparisons, three verified linked ESP32 applications, primary-source representation research and preserved unsuccessful trials. The source change is a compile-time option in the authentic renderer. No camera, collision, movement, accepted scene, save format, material/shading function or draw-range rule changes. No board, emulator, DevRig, merge or release promotion was used.

## Source and runnable artifacts

The candidate branch is [`research/roofed-lab001-exact`](https://github.com/techrote/CYD-WANDERER/tree/research/roofed-lab001-exact). The initially qualified published source is `9b576bd160cd76a6a568f91f8de256a6fcaf7e19`, tree `2cb21a786ee4c70368ea9661f2ee7953cb81ffdd`, exactly equivalent to local `3f37d41744371272b8ce6950c2d2772f69cdf7e8`. Final runtime source `657a3ad390a6bc6463f3f8cbefd3db369e7b24c4`, tree `50991902c508d845012bf085b117b309df6a78c0`, adds only nine explicit lambda result types for GCC 8 compatibility; its mapping and executable identity checks are recorded in [source-map.json](evidence/source-map.json) and [compiler-compatibility.json](evidence/compiler-compatibility.json). The already qualified source/build identities remain preserved.

The host reference is published `9344e104967882f08976e9a2a2b9a05f20f3897a`: authenticated scalar `1e579c6` plus the native exposure gate and shared witness. Its four renderer/witness blobs are asserted by the runner and are identical to parent checkpoint `b2a9100`. The candidate is compared against this independently compiled reference, not only against an OFF switch in a counter-augmented candidate tree. Fresh runner builds reproduce both timed executable bytes exactly:

| Host executable | SHA-256 |
|---|---|
| Pinned Crystal scalar | `69dab0c56a5f5ccb9de11a11a8e3764ff44e2d2e64b259dfc0b6430a46925369` |
| Crystal exact prefix | `535bd44491609b21aca716bc8b88fd3b2393a446f70bccb5581d3c1637661573` |

[README.md](README.md) provides checkout-first, one-command reproduction. Use the candidate branch; the report-only branch deliberately does not assemble every backend. `run-host.py --scene all --adversarial --threads` builds Crystal, Atlas and plain Longwood from their matched source/flags, streams equality, runs both byte-oracle negatives, checks independent rays and actual joined host threads. `--timing --cpu N` appends matched timing. Choose a new output directory for each run.

Compact summaries, proofs, manifests and image pairs are committed. The separate `rooflab001-lane-a-host-evidence.zip` carries complete repeated CSVs, earlier bake-offs and the exact Linux host executables. [evidence/README.md](evidence/README.md) and its artifact manifest explain which runs are final and which are preliminary. No multi-gigabyte first-hit file is retained: the comparator streams it through bounded buffers.

## Exactness and mandatory geometry

The selected algorithm certifies one empty integer-cell prism around the frozen camera each frame. It checks the actual scene's material cells, grows the prism conservatively, and uses it only for an empty prefix of a ray. It retains every original per-axis binary32 addition, then resumes the original scalar/array walker for boundary ties, range endpoints, occupied cells and shaped intersections. [EXACTNESS.md](EXACTNESS.md) gives the induction and floating-point error bound, its strict compiler/domain assumptions, failure cases and costs.

The certificate treats every occupied shaped cell as occupied even when its wedge or triangle leaves part of the cell empty. This sacrifices opportunities, preserving real wedges, triangles, roofs and narrow passages. The profitability gate samples nine **central** image directions, `u = ±0.48, 0`, `v = ±0.36, 0`. Native pixel centres extend to about `±0.725` and `±0.54318`; the gate is not a viewport-corner proof. It cannot establish emptiness, and a poor estimate only changes cost. No retuning was applied after the timing result.

The shared frame population freezes native 320×240, all 76,800 fresh world samples, the original fixed-step input path, legal pitch, geometry modes, range, Gouraud/material controls, HUD state and strip ownership. It includes Crystal spawn and hard H, ranges 64/128, full yaw, steep pitch, moving interpolation, high-speed wall/branch crossings, Nightwood and overlapping/stacked fixtures. The full results are:

| Scene | Matched native frames | RGB565 bytes compared | First-hit bytes compared | Result |
|---|---:|---:|---:|---|
| Crystal Run 023 | 812 | 124,723,200 | 2,743,910,400 | Exact |
| Roofed Atlas | 284 | 43,622,400 | 959,692,800 | Exact |
| Plain Longwood/Nightwood | 260 | 39,936,000 | 878,592,000 | Exact |
| **Total** | **1,356** | **208,281,600** | **4,582,195,200** | **Zero differences** |

Each first-hit record includes hit/miss, material, face axis, cell coordinates, depth bits, diagonal/triangle flags, logical events and shaped-check count. Scene, simulation, exported save, service/sample count and strip ownership are checked separately. The comparator's explicit resident comparison buffers total 262,144 bytes; that is not a claim about total process memory. Source/flags, per-scene stream hashes and complete receipts are in `evidence/final-host/`.

Each scene also passes **2,097,152 independent traversal-oracle rays**, including one-ULP ties, grid-plane origins, almost-zero directions, exact/near range limits and all applicable geometry modes. Each run checks one million positive floating-point bound cases. This public scalar traversal shares the original shaped-intersection law; it is independent of the new prefix, not a second reimplementation of the accepted shape geometry. A deliberately overbroad empty certificate is rejected. Separate pixel and first-hit mutations are detected. The multiplication shortcut fails its negative control: 100 repeated additions and one multiplication differ in binary32 bits, so that shortcut was rejected.

An actual `std::thread` check adds 80 native serial/parallel frame pairs and 3,600 joined jobs across the three scenes, with two overlapping host execution lanes observed. Four/eight-row job quanta preserve RGB565, new work counters, scene/state/save and service/retired-strip fences. This is a host concurrency check, not an ESP32 scheduler or DMA model. Crystal's adversarial path also passes ASan/UBSan; LeakSanitizer was unavailable under the host's ptrace environment and was explicitly disabled for that rerun.

[Registered native pairs](evidence/visuals/registered-native-pairs.png) show spawn, hard H, stacked upper/lower views and a steep full-turn view. Their original RGB565 streams agree before PNG conversion; every difference panel is black. `make-visuals.py` regenerates the pairs and records frame and executable hashes. HUDless is the visual default; both HUD states remain in qualification.

## Useful work and construction cost

Across the 812 Crystal configurations, the candidate handles **371,808,530 of 736,505,196 logical cell events** inside the empty prefix: **50.48%**. The logical step count remains identical to the reference. The prefix avoids scalar axis selection, per-event bounds work and occupancy/material queries. It removes **zero floating-point additions**, **zero shaded samples** and **zero shaped intersections**. The compiled empty-cell path was already cheap: an occupancy mask read and branch, not an expensive material/shape call for every empty cell.

At hybrid spawn/range128, 923,478 of 1,294,615 events are handled by the prefix. At hard H/range128, it handles 916,496 of 1,275,608. The upper stacked fixture handles 735,790 of 818,138. Conversely, 348 configurations have no prefix work; their gate/counter/storage costs still count.

The other scenes expose the limits of the representation. Atlas handles 5,077,052 of 109,185,536 events in the prefix (4.65%), with zero prefix in 274/284 poses. Plain Longwood handles 32,806,832 of 184,879,012 (17.75%), with zero prefix in 206/260 poses. Those populations are not pooled with Crystal to disguise their smaller opportunity.

| Certificate/frame setup observation | Crystal | Atlas | Plain Longwood |
|---|---:|---:|---:|
| Maximum material queries observed | 5,005 | 3,036 | 3,036 |
| Largest certified cell count observed | 4,935 | 2,880 | 2,880 |
| Conservative source-bound queries | 56,738 | 14,402 | 50,402 |
| Host frame setup p50 | 26.819 μs | 0.886 μs | 1.646 μs |
| Host frame setup maximum | 260.562 μs | 7.099 μs | 29.986 μs |

Construction uses fixed local storage and no allocation or wait. These one-sample-per-pose frame setup observations include other `beginBandedFrame` work and are included in projection timing; they are not device input-latency numbers. They differ from witness `setup_us`, which constructs/configures the entire scene and scripted state before rendering. `work-full-{crystal,atlas,nightwood}.csv` records each logical/prefix event total and prism bound; complete raw copies are also in the host archive.

## Host performance and retained failures

The authoritative host runs use GCC 14.2, strict floating point, CPU affinity 2 and per-case **ABBA + BAAB**. Each invocation has two warm-up frames and three measured frames, giving 12 measurements per backend/pose. Crystal retains 19,488 raw measurements, Atlas 6,816 and plain Longwood 6,240: 32,544 total, with scene statistics kept separate. Each measured identity/output was rechecked. There are no missing selected samples and no outliers removed. The host exposes an Intel Xeon Platinum 8370C nominal clock, but frequency/governor control is unavailable; other VM/host work is not controlled. The clock/environment snapshot is explicitly limited to what the container exposes.

| Statistic | Pinned scalar | Exact prefix |
|---|---:|---:|
| Pooled projection p50 | 8.844 ms | 8.485 ms |
| Pooled projection p95 | 18.551 ms | 17.877 ms |
| Pooled projection p99 | 30.369 ms | 30.391 ms |
| Largest retained projection sample | 85.405 ms | 91.966 ms |

The **median of per-pose ratios is 0.97519**; the p95 ratio is 1.08936 and the worst ratio is 1.81868. Pooled p50 values mix different poses and must not replace that per-pose statistic. Per-pose p99 is not estimated from 12 samples. For 464 prefix-active poses, the median ratio is 0.92232 and 80 are slower. For 348 zero-prefix poses, the median ratio is 1.01804 and 220 are slower. [host-summary.json](evidence/summary/host-summary.json) retains conversion, host callback gap and workload-setup distributions separately. Projection is fused traversal/shading; there is no invented split or host LCD/join/optical timing.

The worst original pose is `view3-g1-r32-t23-clean` (case 319). It spends 694 material queries certifying 680 empty cells, skips 470,081 of 1,200,684 logical events, and retains 45,320 shaped checks. Its original 1.81868 ratio remains in the report. Early sample blocks have much larger setup and projection times than later blocks, showing variation beyond the prefix alone. A separate unchanged-binary repeat of ten selected poses uses five warm-ups and 12 measurements per invocation: 48/backend/pose. Case 319 becomes **1.00727**, still slightly slower. Whole-invocation CPU/wall ratios in this repeat are 0.979–0.999; the original run did not record those CPU counters, so no precise cause is claimed. The repeated run never overwrites or removes the original bad samples.

### Separate Atlas and plain Longwood results

| Per-pose statistic | Crystal, 812 poses | Atlas, 284 poses | Plain Longwood, 260 poses |
|---|---:|---:|---:|
| Median candidate/control ratio | 0.97519 | 1.01478 | 1.03056 |
| p95 ratio | 1.08936 | 1.08746 | 1.16885 |
| Worst ratio | 1.81868 | 1.19449 | 1.40287 |
| Slower poses, retained | 300 | 181 | 187 |
| Prefix-active median ratio | 0.92232, 464 poses | 0.75801, 10 poses | 1.00718, 54 poses |
| Zero-prefix median ratio | 1.01804, 348 poses | 1.01643, 274 poses | 1.03639, 206 poses |

Atlas's rare prefix-active cases benefit, but the overall population is slower. Plain Longwood's active population also has a slightly worse median, so a zero-prefix gate fix alone would not establish a win there. Atlas's worst ratio occurs at `view4-g0-r24-t23-hud` with no prefix work. Longwood's worst ratio occurs at `fullturn14-pitch0.000000-hud`, despite handling 398,896 of 794,621 events in the prefix. No gate or arithmetic change was made after those observations.

| Pooled projection (scalar → prefix) | Atlas | Plain Longwood |
|---|---:|---:|
| p50 | 6.931 → 6.902 ms | 5.607 → 5.853 ms |
| p95 | 10.892 → 10.842 ms | 9.048 → 9.039 ms |
| p99 | 14.791 → 13.691 ms | 15.778 → 16.406 ms |
| Largest retained sample | 58.647 → 39.461 ms | 74.878 → 102.550 ms |

The host service hook was actually called 60 times per fresh frame. The following values are the distribution of each frame's largest callback-to-callback gap, with host scheduling variation included. They do not measure touch acquisition or optical response.

| Host service gap (scalar → prefix) | Crystal | Atlas | Plain Longwood |
|---|---:|---:|---:|
| p50 | 0.377 → 0.363 ms | 0.270 → 0.274 ms | 0.232 → 0.240 ms |
| p95 | 2.867 → 2.766 ms | 0.726 → 0.751 ms | 0.887 → 1.152 ms |
| p99 | 5.816 → 6.036 ms | 3.324 → 3.215 ms | 4.267 → 4.638 ms |
| Maximum | 61.058 → 65.067 ms | 41.662 → 29.627 ms | 35.808 → 95.571 ms |

[scene-summaries.json](evidence/summary/scene-summaries.json) retains all per-scene distributions, resource counters, worst poses, sample completeness and exact raw input hashes. There are no dropped samples. These regressions narrow the next hypothesis to the cost of the certificate and repeated-add setup on particular scenes and the target, rather than supporting a claim that empty-space skipping is inherently faster.

![Work removal and host timing variation](evidence/summary/host-work-and-variation.png)

Earlier exact candidates failed their bake-off and remain reproducible: X-axis run masks cost 6,720 bytes and gave a cached host median ratio of 1.15186 with 291/336 slower poses; repeated 4×4 XZ empty-brick traversal cost 504 bytes and gave 1.31981 with 314/336 slower. Both replayed floating additions to preserve exact depth. They added too much repeated traversal machinery for these short rays. An early whole-pass camera-prefix timing suggested a much larger gain, but its control medians drifted from 12.149 to 8.279 ms; that result is retained as an inadequate timing comparison, not reported as a speedup. Later OFF/ON same-tree results are also labelled preliminary because their control layout/counters differ from the authenticated parent.

The source-pinned historical scalar experiment already showed the limitation: the retained host projection reduction was about 59.15%, while the COM9 native projection reduction was about 3.78% (roughly 435→419 ms). See the parent [baseline authentication](https://github.com/techrote/CYD-WANDERER/blob/research/roofed-rendering-alternatives-001/experiments/roofed-rendering-lab-001/evidence/baseline-authentication.json). No desktop percentage here is applied to board FPS, present cadence or input-to-photon.

## Target resources and the remaining HOLD

[TARGET-AUDIT.md](TARGET-AUDIT.md) gives exact linked instruction excerpts, storage and stack entries. On Xtensa, each prefix event still executes a delta load, integer increment, binary32 add, comparison and branch. `rayPrepared` grows from 1,101 to 1,453 linked bytes while retaining a 192-byte entry frame. `startProjection` grows from a 160- to 320-byte entry frame; `projectThrough` grows 208→240 bytes. Actual target Projection storage grows 28 bytes and Session grows 12 bytes. No native frame buffer is added.

The final source `657a3ad` has three independently built app-only packages. Each includes its matching ELF, map, source/SDK/compiler receipt, partition assumptions and rollback identities.

| Target application | App bytes | App SHA-256 |
|---|---:|---|
| Crystal Run exact prefix | 476,512 | `d63b3fae0c5e54519e59bccba32dff44b2c42508c4d8eb423a6b7547c063c8d8` |
| Roofed Atlas exact prefix | 492,096 | `d826a1f218547e7b21bbb5220dd2834ef02127962ce05d941b0c99f5472b5d2f` |
| Plain Longwood exact prefix | 471,152 | `f9fa1aa98c60c3330cea2d79f4451d24964b323561a2f712da40c1ce293947ea` |

The earlier Crystal `9b576bd` application and its different hash remain recorded as a checkpoint, not as the final image. Each targets classic ESP32, native 320×240, 240 MHz CPU request, 40 MHz LCD control, no PSRAM, 4 MiB DIO flash and app0 `0x10000`/`0x140000`. The exact target package, not a branch name, establishes those assumptions. The original rollback app remains `a02114f434c0633997f4d128970c7a819d7012ba57fdff1765c734e5fb373e56`; the physically compared scalar app remains `81a6155bca928dd27bdad1b6d58dd1efcf69da56780d17e37082d927785e93b0`.

**The inherited foreground worker joins and LCD/touch internal waits are unbounded. The required bounded-hang recovery gate is not satisfied.** The new prefix adds no waits, and declared ownership failures are checked, but neither that nor a compiled app qualifies a peripheral hang. No reset/abort workaround was added. Physical boot, runtime minimum/free internal and DMA heap, largest blocks, stack high-water, total completion cadence, actual input gap/drops and optical scanout remain unmeasured. The CRY1/CAV3 mismatch remains separate and unchanged.

When a later physical test is explicitly authorized and the bounded-hang gate has been satisfied, compare the exact image against its matched native scalar package at 40 MHz. Use the same scene, geometry, range, shading, save/start state, HUD, worker toggles and console cadence. Start with hybrid spawn and hard H at 64/128, then full turns, both pitch limits, stacked passages and high-speed wall/branch crossings. Keep ABBA/BAAB and all completion/service-gap samples. Any output/state/save/ownership difference invalidates the exact claim. Repeated regressions in the hard poses or input gaps without useful worst-case headroom are reasons to abandon this candidate.

The specific next implementation question is whether certificate selection or Xtensa register/setup costs can be reduced without changing source-level arithmetic. The central nine-ray gate is a measurable heuristic, not a proven optimum; no new gate is claimed to win. Reciprocal calls and shading remain substantial target work, and independent surface rendering is a separate lane's hypothesis. The current result supports a controlled Crystal physical evaluation after the HOLD conditions. The full Atlas and plain Longwood host regressions argue against broader integration without a different, measured hypothesis.
