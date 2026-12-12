#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=${1:?absolute output directory}
cpu=${2:?CPU number for taskset}
mkdir -p "$out"
flags=(-O2 -std=c++17 -fno-fast-math -ffp-contract=off -fno-access-control -DCAVERN_NIGHT_FOREST=1 -DCAVERN_NIGHTWOOD_LONG=1 -DCAVERN_SHAPE_LAB=1 -DCAVERN_CRYSTAL_RUN=1 -Icavern -Ivendor/visions/include)
git show 5f83fdabb79e1142f156914df3a00e0077501f34:experiments/voxel-frontiers-003/cavern/cavern.cpp > "$out/exact023.cpp"
"${CXX:-g++}" "${flags[@]}" "$out/exact023.cpp" cavern/native_dda_witness.cpp -o "$out/base"
"${CXX:-g++}" "${flags[@]}" -DCAVERN_SCALAR_DDA=1 cavern/cavern.cpp cavern/native_dda_witness.cpp -o "$out/dda"
for name in base dda; do "$out/$name" >"$out/$name.json"; done
cmp "$out/base.json" "$out/dda.json"
for mut in negative negative-hit; do
 "$out/dda" "$mut" >"$out/$mut.json"
 if cmp -s "$out/base.json" "$out/$mut.json"; then exit 1; fi
done
for run in a1 b1 b2 a2; do
 exe=base; [[ "$run" != b* ]] || exe=dda
 taskset -c "$cpu" "$out/$exe" bench >"$out/$run.us"
done
