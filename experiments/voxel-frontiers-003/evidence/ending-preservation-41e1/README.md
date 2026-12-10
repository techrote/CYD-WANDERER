# Independent predecessor overlay comparison

The retained `driver.cpp` executes all 20 predecessor scenes through ordinary
`Engine::step(Input)` routes. It renders the complete production Engine output,
including its overlay, at opening, completion, pause and help in all three quality
settings. Navigation reads public telemetry; it never writes position or flags.

The actual 41e1 reference and corrected candidate each completed 58,421 ordinary
ticks. Their 240 complete RGB565 frames matched byte for byte: 18,432,000 pixels.
The state CSV also matched. `result.json` binds every compiled project input,
compiler identity, driver digest and all output hashes. This was a development
comparison: its candidate worktree was dirty and is labelled accordingly.
It is not a physical performance measurement or a relabelled final build receipt.

The local reference can be reconstructed using the patch in the adjacent
`usability-41e1` evidence directory. For each reference/candidate checkout, compile
the driver against that checkout's four source files and header search paths:

```sh
g++ -std=c++17 -O2 -fno-fast-math -ffp-contract=off -I. \
  -Ivendor/visions/include evidence/ending-preservation-41e1/driver.cpp \
  common/engine.cpp aviator/aviator.cpp sideworld/sideworld.cpp \
  isometric/isometric.cpp -o /tmp/ending-preservation
/tmp/ending-preservation /tmp/ending-preservation-frames
```

Copy the driver into the reference checkout before compiling there. Keep distinct
output directories, then compare every `.rgb565` file and `states.csv`. The new
Tideworks scene8 is intentionally excluded from this predecessor comparison;
its required new presentation has its own ordinary-control pixel witness.
