# Preserved wrong-direction ladder witness

This is adverse evidence from source
`1d18c2dacc319286108e0b2f8dfc405b62cc3e68`, before the interrupted-ladder correction.
The witness uses the real `Session` pointer dispatcher to walk to the west ladder,
ascend above the midpoint, open MENU, select RESUME and make a fresh neutral INSPECT.
Its first case fails because height decreases despite the interrupted ascent.

`adverse-receipt.json` authenticates the eight unchanged runtime inputs against
that commit. `witness.cpp` is the original pre-correction test source;
`ladder-cases.jsonl` and `before-fix.log` retain the exact failed observation.
`SHA256SUMS` identifies those four files.

To reproduce, use a separate checkout of the pinned commit, copy `witness.cpp`
into its `experiments/voxel-frontiers-003/cavern/` directory, and compile there:

```sh
g++ -std=c++17 -O2 -fno-fast-math -ffp-contract=off -I. \
  cavern/witness.cpp cavern/cavern.cpp -o /tmp/cave-ladder-before-fix
/tmp/cave-ladder-before-fix /tmp/cave-ladder-before-fix-evidence
```

Expected result: exit status 1 on the fresh neutral INSPECT direction assertion.
The corrected successor instead runs `cavern/test_ladder_resume.cpp` through the
normal native and sanitizer builders. No physical device was used in either case.
