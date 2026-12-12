# Rebuilding the rejected narrow hypotheses

These are early host bake-offs, not target packages or final shared-workload qualification. The original 336-frame witness supplies digest checks; it predates the full byte-stream comparison. The raw timing passes did not serialize the complete compiler command or control all host variation. Treat their timings as measured reasons to stop a hypothesis, not a precise performance claim over the final reference.

Both patches apply to authenticated scalar source `1e579c617395fd44cb869ee819696d10527cc40b`. Its `cavern.cpp` Git blob is `973d5a2c7b2467c0e31c2de70ac9948048e7914b` and `cavern.hpp` is `fbd57657cefc89b915916710cc7a9ef7e941aca2`. Apply one patch to a fresh checkout of that source, never on top of the final camera-prefix candidate.

| Patch | Definition | Additional representation | Preserved result and next hypothesis |
|---|---|---:|---|
| `rejected-xruns.patch` | `CAVERN_EMPTY_XRUNS=1` | 6,720 bytes of X occupancy words | Cached-run host median ratio 1.15186; 291/336 slower. Per-event bit-run selection costs more than it saves for these short rays. Test one shared camera-origin certificate instead. |
| `rejected-bricks.patch` | `CAVERN_EMPTY_BRICKS=1` | 504 bytes of 4×4 XZ aggregate masks | Host median ratio 1.31981; 314/336 slower. Repeated brick entry/interval work is too expensive here. Test one origin certificate with no per-ray hierarchy walk instead. |

The final candidate reuses the `CAVERN_EMPTY_BRICKS` name but has a different implementation. The patch/source pair, not the macro alone, identifies this rejected brick hypothesis.

From the candidate checkout, the following creates an isolated host-only X-run comparison. The strict floating-point flags make the intended rebuild contract explicit; the timing of a new run is new evidence.

```sh
git worktree add --detach /tmp/rooflab-rejected-xruns 1e579c617395fd44cb869ee819696d10527cc40b
git -C /tmp/rooflab-rejected-xruns apply "$PWD/experiments/roofed-rendering-lab-001/lane-a/evidence/rejected-xruns.patch"
g++ -O2 -std=c++17 -fno-fast-math -ffp-contract=off -fno-access-control -DCAVERN_NIGHT_FOREST=1 -DCAVERN_NIGHTWOOD_LONG=1 -DCAVERN_SHAPE_LAB=1 -DCAVERN_CRYSTAL_RUN=1 -DCAVERN_SCALAR_DDA=1 -DCAVERN_EMPTY_XRUNS=1 -I/tmp/rooflab-rejected-xruns/experiments/voxel-frontiers-003 -I/tmp/rooflab-rejected-xruns/experiments/voxel-frontiers-003/vendor/visions/include /tmp/rooflab-rejected-xruns/experiments/voxel-frontiers-003/cavern/cavern.cpp /tmp/rooflab-rejected-xruns/experiments/voxel-frontiers-003/cavern/native_dda_witness.cpp -o /tmp/rooflab-xruns
/tmp/rooflab-xruns
/tmp/rooflab-xruns bench
```

Build the scalar control with the same command and no `CAVERN_EMPTY_XRUNS` definition, using a different executable name. For the brick trial use another fresh worktree, `rejected-bricks.patch` and `CAVERN_EMPTY_BRICKS=1`. No physical operation is part of these commands. The full selected-candidate runner is the stronger reproducible comparison and remains the final evidence path.
