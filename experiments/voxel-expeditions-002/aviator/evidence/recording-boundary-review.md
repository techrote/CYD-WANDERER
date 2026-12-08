# Flight recording boundary correction

This is a host recorder correction. It does not change the game, the controller pilot, the 60 Hz simulation, the selected trajectories, the renderer or the 30/60 fps capture cadence.

## Historical evidence retained

The movies and review at source **114f3f39f93d109f872b8f114f9944398e1503ed** remain historical evidence with their original file hashes. The five keyboard journeys and one pointer journey completed, and their frame CSVs retain the exact simulation tick and RGB565 frame hash of every emitted frame.

A final source audit found that the recorder advanced one additional, already grounded simulation tick after its 120-tick finish hold before it broke out of the loop. That final tick was not emitted. The old JSON field named **ticks** described the loop window; for complete journeys the Engine's final tick count was one larger. This does not change any captured frame, the completed objective state, the 120 emitted-window hold ticks, or the ordinary-control completion result. It limits any interpretation of the old field as the exact final Engine tick.

The slow, pitch and idle probes already had a separate initial cruise-stop tick. Their loop-window duration excluded that setup tick. Their new metadata makes the starting tick explicit.

## Corrected recorder contract

The successor recorder stops before the extra advance. It records:

- The simulation start and end ticks, with their difference equal to the recorded window's tick count.
- The first and last emitted simulation ticks.
- The exact finish hold, 120 simulation ticks for completed journeys and zero for motion probes.
- The existing per-frame pose, control and native RGB565 hash authority.

Capture begins after the first ordinary update and emits every second update for journeys or every update for motion probes. The movie therefore contains the ceiling of the window tick count divided by its capture stride. A journey may finish with one unsampled simulation tick when the end tick falls between its two-tick capture samples. The JSON distinguishes that bounded sampling interval from the final simulation state.

The Python runner independently parses every frame CSV, checks its schema, contiguous frame numbers, exact simulation stride, finite values, first/last tick coverage and count. It recomputes the sequence hash from the native frame hashes and compares it with the recorder's sequence receipt. The actual MP4 track supplies its dimensions, rate, count and duration through FFprobe. These checks supplement the existing source hashes and compiled-core controller parity; codec pixels remain lossy.

## Source and execution disposition

The corrected recorder is Git blob **270855effd27224568848f9ddd204d8d78935262**. The runner is Git blob **d0c2a7d00c09a287aa9ccda32c074f73618c5a38**. The integrated successor Actions receipt, on its own exact commit, is the execution authority for these changes. This source-level correction note does not label the earlier 114f3f3 movies as regenerated evidence.

Physical display cadence, LCD appearance and motion feel remain **NOT RUN**.
