#!/usr/bin/env bash
set -euo pipefail
flags=(-O2 -std=c++17 -fno-fast-math -ffp-contract=off -fno-access-control -DCAVERN_SCALAR_DDA=1 -DCAVERN_NIGHT_FOREST=1 -DCAVERN_NIGHTWOOD_LONG=1 -DCAVERN_SHAPE_LAB=1 -DCAVERN_CRYSTAL_RUN=1 -Icavern -Ivendor/visions/include)
: > base.us; : > lut.us
g++ "${flags[@]}" cavern/cavern.cpp cavern/native_dda_witness.cpp -o base
python native-u.py
g++ "${flags[@]}" cavern/u_candidate.cpp cavern/native_dda_witness.cpp -o lut
./base > base.json
./lut > lut.json
cmp base.json lut.json
python native-u.py negative
g++ "${flags[@]}" cavern/u_candidate.cpp cavern/native_dda_witness.cpp -o neg
./neg > neg.json
! cmp -s base.json neg.json
for v in base lut lut base; do
 taskset -c "$1" ./"$v" bench >> "$v.us"
done
