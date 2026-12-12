# Exactness contract for the empty camera prism

## Geometry certificate

At `startProjection`, after freezing the original interpolated camera, the candidate grows an axis-aligned integer-cell prism from the camera cell. It expands X, then Z, then Y, in both signs. An expansion succeeds only if every cell on its new face has `material()==0`. The induction is simple: the initial cell is empty, the old prism is empty, and the new face is empty; therefore their union is empty. The world remains immutable through the projection lifetime under the existing Session fence.

The prism therefore contains neither cube faces nor wedges, triangles or hybrid occupied cells. It is conservative about shaped cells: an occupied cell whose shaped solid misses the ray still prevents expansion. The certificate does not depend on material colour, vertex lighting, yaw, pitch, range, HUD or a neighbouring pixel's first hit. No visibility sample is used to establish emptiness.

## Profitability gate

Nine central-view directions (`u = -0.48, 0, +0.48`, `v = -0.36, 0, +0.36`) estimate the number of scalar cell crossings inside this already-proven empty prism. A mean estimate below six crossings disables the prefix and uses scalar traversal. The native outer pixel centres extend to approximately `u = ±0.725`, `v = ±0.54318`; the probe therefore does not sample the full native corners. The estimate is a performance heuristic only. Incorrect estimates can add overhead or miss an opportunity; they cannot permit skipping occupied cells. The ungated and gated bake-offs are both retained. The strong adversarial test uses `CAVERN_LAB_FORCE_EMPTY` so the profitability gate cannot hide a correctness defect.

## Binary32 prefix advance

For an axis, let `n` be its integer number of crossings from the camera cell to the prism exit, `a` its existing first boundary time and `d` its existing positive boundary increment. The reference computes the exit by `n-1` separate binary32 additions. Directly replacing those additions by `a+(n-1)*d` changes depth bits and can change fog/texture thresholds. The retained accelerator does not make that replacement.

It uses the product only to choose an interior stop. Let `u=2^-24` and `gamma_k=k*u/(1-k*u)`. Under round-to-nearest binary32, nonnegative sums of at most 144 terms have relative error bounded by `gamma_143` (less than `8.53e-6`). The product-plus-add estimate adds at most approximately `2u` relative error. The candidate subtracts `2^-12` of its estimated bound, about `2.44e-4`, before using it. This is comfortably more conservative than either accumulated-sum and product error together. The supported dimensions are compile-time bounded to 144 per axis. The camera path uses finite, bounded directions; nonzero reciprocal increments are positive and products stay finite. Zero-ish axes retain the original `1e30` sentinel and are not advanced within ordinary draw ranges.

The minimum of the three conservative bounds is strictly inside every prism exit. It is also clipped to the original draw range. For each axis independently, the candidate repeats exactly the original `next += delta` operation while `next < stop`. It advances the corresponding cell index by the exact number of repetitions. There are no occupied cells among those events. Their interleaving cannot affect a first-hit result, and each axis's floating-point history remains identical. The sum of those repetitions is retained in `RayHit.steps`. The original scalar walker resumes at this state.

A strict inequality leaves boundary events, ties, range equality, first occupied cells and shaped clipping with the original scalar axis rule. The skip cannot exhaust the logical step budget: the three whole-world extents sum to less than the pinned renderer's `MaxSteps`, enforced by `static_assert`. A one-cell or invalid-origin certificate provides no skip. If the source changes to larger dimensions, another rounding model, fast-math, reassociation, different sentinel rules or a new range contract, this proof must be revisited. The current targets retain `-fno-fast-math -ffp-contract=off`.

## What work is actually removed

`emptySkipped()` counts logical events handled inside the certified prefix. Each such event removes one scalar axis-selection decision, one per-cell bounds check and one material lookup. It removes **zero floating-point additions**: all of those are replayed. It changes neither shaped-intersection count nor shaded sample count. `frameSteps()` remains the authentic total number of logical events, including the skipped prefix.

Counters reduce from per-row batch storage after the existing worker join. No shared mutable counter is incremented by both workers. Prism-build material queries and prism cell count are separate counters; the build happens once per frame, before row workers start. The object gains 12 bytes of diagnostic counters; the frozen RayOrigin gains 28 bytes. No full frame buffer, scene copy, dynamic allocation or persistent visibility cache is introduced.

## Counterexamples and negative controls

The test `adversarial.cpp` verifies 2,097,152 rays against the independent public `rayLimited` path, including exact and one-ULP diagonal near-ties, short range values on either side of one, zero-ish axes, thin/stacked fixtures, all four geometry modes and camera origins on grid boundaries. It compares hit, material, axis, cell coordinates, depth bits, logical steps and shaped flags.

It also checks one million positive binary32 bound cases, all cells in each of 1,024 generated certificates, and two negative controls. A deliberately overbroad prism must disagree with the scalar oracle; it does. A naïve multiply replacing 100 successive additions differs by two binary32 bit patterns (`1092668623` versus `1092668621`), demonstrating why the actual prefix retains every addition.

The shared frame contract separately byte-compares RGB565 and first-hit transcripts and validates strip ownership, service quantum, scene/movement/save hashes and both HUD states. Those checks establish the implementation's tested domain; they are not a universal proof that every future source change remains exact.

## Bounded construction and source isolation

The X/Z/Y face-growth order checks at most the accepted prism volume minus the initial cell, plus failed faces. A conservative whole-world upper bound is `SizeX*SizeY*SizeZ + 2*(1 + SizeX + SizeX*SizeZ)`: 56,738 material queries for Crystal's fixed dimensions. The measured shared Crystal population peaks at 5,005 queries, certifying at most 4,935 cells. The build does not wait for another task and uses fixed local storage. A later board run must measure its contribution to the acquisition gap; host microseconds do not qualify touch latency.

The same bound gives 14,402 queries for Atlas's 32×12×32 grid and 50,402 for plain Longwood's 112×12×32 grid. Both measured full populations peak at 3,036 queries and 2,880 certified cells. These source bounds limit operations; they do not establish a hardware service deadline. `RESULTS.md` reports observed frame setup maxima and actual host service-hook gaps separately.

Work-counter fields and batch reductions are compiled only for `CAVERN_EMPTY_BRICKS`; the disabled control retains its original storage and loop. Final performance comparisons use the parent's independently compiled `b2a9100` scalar control (renderer/witness blobs identical to published `9344e104967882f08976e9a2a2b9a05f20f3897a`), whose renderer is the authenticated `1e579c6` implementation plus the native exposure gate. Earlier same-tree OFF/ON bake-offs are retained and explicitly labelled preliminary. The selected exact candidate is still charged for its instrumentation overhead.
