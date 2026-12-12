# Lane A — exact empty-prefix experiment

Draft/HOLD. Buildable exact accelerator; physical performance remains unmeasured.

`CAVERN_EMPTY_BRICKS=1` with `CAVERN_SCALAR_DDA=1` enables a single conservatively certified empty camera-origin prism in the real roof renderer. Crystal Run and Longwood use the scalar specialization; Atlas and short Nightwood retain their original array-DDA suffix. Every frame builds the prism from authentic material queries. Every ray replays its original per-axis binary32 additions strictly inside the empty region, then resumes the original scalar traversal. Shapes, range endpoints and axis ties are handled by that unchanged suffix.

See `DECISION-MATRIX.md` for primary-source research and memory/traversal tradeoffs. `evidence/rejected-xruns.patch` and `evidence/rejected-bricks.patch` preserve two prior buildable exact trials that lost the first matched host bake-off. Raw timing samples are retained, including slow samples. Their names say *prototype*, and they are not firmware recommendations.

The selected candidate passes the shared full Crystal workload: 812 configurations, 124,723,200 RGB565 bytes and 2,743,910,400 first-hit witness bytes agree with the independently built pinned scalar control. The full Atlas and plain Longwood populations also agree in the tested comparisons. A separate 2,097,152-ray adversarial run agrees with the public scalar oracle, and both pixel and hit mutations are detected. `EXACTNESS.md` states the proof assumptions and remaining scope limits. Raw qualification and timing receipts are under `evidence/`; concurrent equality timings are not performance data. No physical performance is claimed.

## Reproduce the host comparison

From the repository root, on a Linux host with GCC and Python 3:

```sh
python3 experiments/roofed-rendering-lab-001/lane-a/run-host.py --scene all --out /tmp/rooflab-exact --adversarial
```

Use `--scene crystal`, `--scene atlas` or `--scene nightwood` to select one scene. Add `--smoke` for the small initial population, and `--timing --cpu 2` to append the matched host timing run after equality succeeds. Select an available CPU on your host. The runner stages published scalar control `9344e104967882f08976e9a2a2b9a05f20f3897a` from Git, asserts its renderer and witness hashes, builds both executable paths, records compiler/source/binary provenance, byte-compares RGB565 and hit streams with bounded buffers, and verifies independent pixel/hit negative controls. The large first-hit transcript is streamed, not stored on disk. `--adversarial` adds the two-million-ray independent public-oracle comparison with the profitability gate forced open.

Timing can also be started as a separate command after a successful equality run:

```sh
python3 experiments/roofed-rendering-lab-001/lane-a/compare-paired.py --control /tmp/rooflab-exact/crystal/reference --candidate /tmp/rooflab-exact/crystal/candidate --out /tmp/rooflab-exact/crystal/timing --cpu 2 --cases 812 --full
```

This measures projection on the selected host CPU, using per-case ABBA+BAAB and two warm-up frames before each three-frame sample block. It retains every slow sample. It does not measure LCD, touch, optical scanout, device completion cadence or device FPS.

## Isolated ESP32 target names

- `cyd-cavern-crystal-run-lab-empty` versus `cyd-cavern-crystal-run-lab-scalar`.
- `cyd-cavern-atlas-lab-empty` versus `cyd-cavern-atlas-lab-scalar`.
- `cyd-cavern-nightwood-lab-empty` versus `cyd-cavern-nightwood-lab-scalar` (plain Longwood, not the separate shape variant).

Each empty-prefix target enables one accelerator only. It retains native 320×240, HUDless initial presentation, SurfaceReworked lighting, 40 MHz display control and the inherited input/collision/save behavior. Final package receipts, app SHA-256 values and partition assumptions come from lane C's source-matched build. No target is flashed by these scripts.
