# Crystal Run 018 — Alternate-field evaluator

An isolated successor to the physically flashed 017. Renderer mode only; unchanged map, steering, shaders and default cruise speed. Boots in full-frame mode. At 115200 baud send uppercase **I** to toggle, and **?** for the `cavern-interlace` record. Leave the field mode set while playing both views; press **I** again to restore all rows on the next present. Pause/menu and HUD transitions get a full refresh. The pause menu is intentionally not interlaced.

At 160×120 internal resolution, two adjacent LCD rows share one source row. Alternate **pairs** on the physical panel: field 0 updates LCD rows 0–1, 4–5 …, while field 1 updates rows 2–3, 6–7 …. It computes one set of 60 source rows and sends 38,400 RGB565 pixels per field. It retains the other field in panel memory. The full mode computes 120 and sends 76,800 pixels. Alternate fields require 60 address windows per present instead of 30, so less work does not imply twice the present rate. There is no panel scan synchronization. A larger tear may become less obvious, but field edges can produce combing on fast pans, and at a given field rate each LCD row updates only every other present.

## Qualification

The host test runs the actual cavern projection, band puller and DMA-pipeline state machine with a simulated panel. Seven fixed views × two job sizes × HUD on/off yield 28 exact field pairs. Each field touches only selected rows; unselected rows cannot accidentally be rendered by Session. The test also compares changed camera positions, verifies that a full present clears the old weave, checks total ray-step equivalence for matched stationary pairs, and asserts exact pixel/window counts and DMA ownership.

Build with `pio run -e cyd-cavern-crystal-run`. This is an experimental application image. Use the same partition layout and preserve 017. No physical performance/tearing claim until a matched serial run and an on-panel moving comparison.

### Physical A/B

Use COM9 and the same render settings: default 64 distance, 40 MHz, hybrid geometry, stationary A (spawn) and H (angled crystal). Keep unpaused but do not touch for timing. Compare full/field/field/full with `?` at each sample boundary; record presented intervals, image mode, rays, windows, input gaps and drops. Report fields/s and halves of that as per-row refreshes/s. Then use the same heading changes at 8 and 12 cells/s in both modes, checking tear-band visibility, two-row combing, and touch feel. Don't infer touch-to-photon latency from firmware acquisition timestamps.
