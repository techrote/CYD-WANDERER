# Forest visibility and view-input experiments

**Default: TREES REF.** In Forest's MENU, the middle cell of the last settings row switches between **TREES REF** and **TREES FIX**. REF retains the 010 travel billboard raster. FIX masks billboard pixels hidden by nearer terrain. The scene, tree population, sprite geometry, camera and terrain remain the same. Amber Rift and Low Squall display TREES N/A because this correction belongs to the forest renderer.

FIX is an explicit evaluation option. It is not labelled a general quality or speed upgrade. Its physical ESP32 cost remains **NOT-RUN**. The setting is session-local; returning to MENU stops movement, so the owner can compare the same stationary view without reflashing.

## Geometry and storage

The terrain renderer walks each screen column from near to far. FIX records the current nearest-terrain ceiling when each crossing sprite's depth is reached, then masks the sprite pixels beneath that ceiling. The 34-sprite, 47-column limit bounds the visibility scratch at 1,598 bytes. This is part of the scene object even when REF is selected. The existing 76,800-byte indexed image and 101,376-byte scene arena are unchanged.

An independent oracle traverses each sprite column using direct division rather than the production reciprocal helper. Across 512 matched poses, both corrected paths produced zero disagreements over 245,432 independently checked sprite columns. The correction changed 268 final output pixels across 63 poses; the largest observed difference was 11 pixels. The optimized and original corrected paths matched every output pixel. No trees or geometry were removed to obtain the result.

Open the [same-camera capture comparison](evidence/forest/index.html) to inspect the largest observed difference. Its subtle result is shown at the exact native pixels, with optional browser enlargement; the performance cost remains visible beside it.

## Controlled host measurements

The final experiment runs all three variants in one executable. At each exact pose it rotates the adjacent trial order, with three warmups and 21 measured trials per variant. All 32,256 trials retain the same tree population and visible sprite count. These are hosted projection costs, not ESP32 FPS, physical travel speed or LCD transfer timings.

| Variant | Median projection, µs | Terrain phase, µs | Median paired ratio to REF |
|---|---:|---:|---:|
| REF | 118.849 | 106.531 | 1.0000 |
| Original correction | 127.317 | 114.508 | 1.0725 |
| FIX with empty-column specialization | 125.910 | 112.935 | 1.0560 |

The specialization sends columns that cross no sprite through the original terrain loop. It adds no visibility storage and preserves every corrected pixel. The final paired result reduces correction cost by about 1.5% relative to the original correction, while FIX still costs about 5.6% more projection time than REF on this host. Two preceding adjacent-trial runs measured 5.3% and 5.4% overhead. REF therefore remains the default until physical owner comparison establishes whether the correction is worthwhile on the device.

The earlier ordered sweep reported 15.3% overhead. Separate later binary sweeps suggested a much larger optimization gain, but their baseline drift made that inference unreliable. Those measurements are retained as exploratory adverse evidence. The adjacent matched experiment replaces them as the basis for the default decision.

The committed `evidence/forest` directory contains the exact-source receipt, raw trial CSV compressed without loss, pose CSV, phase summary, geometry result and native pixel captures. The two earlier controlled summaries and the adverse ordered sweeps are retained under `evidence/adverse`; their exploratory source scope is stated explicitly. The analysis script accepts either `trials.csv` or `trials.csv.gz`. Reproduce with:

```sh
cmake -S engine -B forest-build -DCMAKE_BUILD_TYPE=Release -DVISIONS_CANOPY_PHASES=ON
cmake --build forest-build --target wanderer_visibility_compare --parallel 2
forest-build/wanderer_visibility_compare forest-evidence
python wanderer-011/tools/analyse_visibility.py forest-evidence
```

The instrumentation exists only in the explicit host experiment. It is not compiled into firmware or the ordinary browser core.

## Avoiding repeated work during VIEW input

Forest pitch changes the bounded inverse sampling rows used by the output renderer. It does not change the underlying terrain source image. Earlier 011 code nevertheless rebuilt the source image on each VIEW sample, including horizontal jitter at unchanged pitch.

The production App now updates the sampling rows directly. A host counter witness sends 200 actual App VIEW samples while paused and observes zero source-image projections with identical source-image bytes. Leaving an earlier horizon override still performs the required single rebuild. An independent App that deliberately performs full reprojection produces identical rendered pixels across the tested pitch positions, including the paused transition from an override. This reduces repeated input work; it is not a claim of measured physical input latency or ESP32 frame-rate improvement.
