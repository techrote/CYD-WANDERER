# Crystal Run 021 — scalar prepared DDA, isolated experiment

Draft/HOLD. PHYSICAL NOT RUN. Parent: exact 020 arithmetic source 48fdff4c3bc529afeb9d74f1168ceed9289370ca. U-table is disabled in this target, so the comparison is attributable to the DDA change alone. The older array-indexed path remains the default.

The optional Longwood/Crystal path keeps the existing ordered DDA tie rule, boundary behavior, occupancy/material reads, shaped-cell clipping, ray-step counters and hit distances. It moves the three next/delta values and axis increments into scalar locals and explicit branches. No rays are skipped, no precision is relaxed, and no storage or frame buffering is introduced. Shape and scanline methods and controls remain unchanged.

Host timing is full-frame serial projection only, not hardware FPS. The independent transcript comparison exercises all admitted current Crystal views/ranges/geometries/HUD and field/banded paths. A separate Xtensa target compiles the scalar path, verifies its source/partition/ELF and emits a distinct startup marker. No physical operation or default promotion is authorized. Use the original approved 019 image as physical rollback, not an untested rebuild. Compare both full and field presentation at matched 40 MHz poses and record actual cadence, simulation rate, latency and headroom. 
