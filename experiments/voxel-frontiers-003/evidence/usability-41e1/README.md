# Preserved STOP and ending-panel failures

These ordinary-input witnesses ran against the unmodified production runtime at
`41e1ae192c167c1255819a721468c2f4efc87cc8`. The separate receipt authenticates the
actual runtime/header bytes against that commit. Both tests deliberately failed
before the new correction; no physical device was used.

The local 41e1 checkpoint was superseded before publication. To reconstruct it,
start from published `1d18c2dacc319286108e0b2f8dfc405b62cc3e68` and apply the included
`reconstruct-41e1-from-1d18.patch` with `git apply --binary`. Its resulting tree is
`be73824b42288138d8573e50912034d85006e344`; the receipt binds the patch and runtime
inputs. This is a reproduction workspace, not the corrected evaluation image.

The ladder witness holds the real STOP footer during an active ascent. The raw
height record proves that motion continued. The ending witness completes the
normal Tideworks route, then walks out of camp. The PNG is a lossless conversion
of the actual C++ RGB565 output and shows the obstructing panel away from camp.

Copy `ladder-stop-witness.cpp` into the pinned checkout's `cavern/` directory,
or `ending-presentation-witness.cpp` into its `sideworld/` directory. From
`experiments/voxel-frontiers-003`, compile and run the chosen witness:

```sh
g++ -std=c++17 -O2 -fno-fast-math -ffp-contract=off -I. \
  cavern/ladder-stop-witness.cpp cavern/cavern.cpp -o /tmp/cave-stop-before
/tmp/cave-stop-before /tmp/cave-stop-before-evidence

g++ -std=c++17 -O2 -fno-fast-math -ffp-contract=off -DTANGENT_ONLY=1 \
  -I. -Ivendor/visions/include sideworld/ending-presentation-witness.cpp \
  common/engine.cpp sideworld/sideworld.cpp -o /tmp/tideworks-panel-before
/tmp/tideworks-panel-before /tmp/tideworks-panel-before-evidence
```

Expected result: exit status 1 on the corresponding retained assertion. The
corrected tests run through the regular native and sanitizer builders. The hash
manifest covers the adverse files, excluding this explanatory README itself.
