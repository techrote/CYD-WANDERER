# Forest projection and terrain occlusion

**TREES REF stays the default.** FIX remains an explicit comparison that masks billboard pixels hidden behind nearer terrain. Both retain the same map, tree population, sprite geometry and camera.

## Selected arithmetic change

A 4,224-byte immutable table covers the two retained eye heights, two source lenses, depths 2..32 and bounded height values 0..31. Current authored heights occupy 4..20. Each entry is the exact direct integer quotient capped at 255. This cap is equivalent for rendering: the horizon is nonnegative and the current visible ceiling cannot exceed 240, so either value is fully below the screen.

The table replaces repeated numerator/reciprocal arithmetic in moving projection. Heights outside the table domain retain the old helper fallback. No depth, terrain cell, tree or pixel is dropped. Runtime arena/image buffers are unchanged. The actual target linker report checks table storage and memory separately from flash capacity.

## Independent comparisons

The hosted matched experiment checks 575,360 scalar eye/lens/depth/height/horizon combinations with a direct-division oracle; 216 additional authored preset, seed, density, eye and horizon cases; and 384 genuinely moving forest poses in both REF/FIX modes. Full source/output image bytes, terrain and ray populations are compared. The separate independent per-sprite-column geometry oracle remains in place.

Each pose runs adjacent rotating variants with 21 measured repeats: old reciprocal arithmetic, selected table only, and table plus an exact ray recurrence. Raw distributions and adverse maxima are preserved, not replaced by a single FPS figure.

The retained initial checkpoint's 384-pose run found median paired cost ratios 0.792 REF and 0.827 FIX: about 21% and 17% lower host projection cost. Its raw CSVs are preserved under evidence/projection. Later unpublished local measurements are not relabelled as final source qualification; the workflow generates new source-bound results.

The added ray recurrence had no consistent benefit over table only and is not selected in firmware. It remains host-only experimental code for reproduction. Faster common terrain arithmetic can increase FIX's relative overhead compared with REF even while both get faster. There is no claim that subtle occlusion correction became free.

These measurements cover host projection, not full presentation, DMA, ESP32 FPS or physical touchscreen latency. Some worst host outliers worsened in exploratory trials; raw tails remain adverse evidence.

## Reproduce

Reconstruct 012, configure CMake Release with VISIONS_CANOPY_PHASES=ON, build wanderer_projection_compare and wanderer_visibility_compare, execute both into separate evidence directories, and run the matching Python analysis tools. Instrumentation and experimental variants are excluded from normal firmware.

The preserved 011 comparison covered 512 poses and 245,432 sprite columns, with FIX costing about 5–6% more host projection time. That remains historical evidence for 011. Source-bound successor results must be interpreted independently.
