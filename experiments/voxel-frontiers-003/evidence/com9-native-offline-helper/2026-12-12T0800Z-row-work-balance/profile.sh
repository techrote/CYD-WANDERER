#!/usr/bin/env bash
set -euo pipefail
python3 - <<'PY'
from pathlib import Path
s=Path('cavern/cavern.cpp').read_text()
prefix='  for(unsigned i=0;i<rows;++i){frameSteps_+='
assert s.count(prefix)==1
s='#include <cstdio>\n'+s.replace(prefix,'''  if(f.width_==320 && f.height_==240 && tasks==rows) {
    for(unsigned i=0;i<rows;++i) std::fprintf(stderr,"%u%s",batch.sum[i],i+1==rows ? "\\n" : ",");
  }
'''+prefix)
Path('cavern/profile_only.cpp').write_text(s)
PY
flags=(-O2 -std=c++17 -fno-fast-math -ffp-contract=off -fno-access-control -DCAVERN_SCALAR_DDA=1 -DCAVERN_NIGHT_FOREST=1 -DCAVERN_NIGHTWOOD_LONG=1 -DCAVERN_SHAPE_LAB=1 -DCAVERN_CRYSTAL_RUN=1 -Icavern -Ivendor/visions/include)
g++ "${flags[@]}" cavern/profile_only.cpp cavern/native_dda_witness.cpp -o /tmp/rig08/witness
/tmp/rig08/witness > /tmp/rig08/oracle.json 2>/tmp/rig08/row-steps.csv
cmp /tmp/rig08/oracle.json evidence/com9-native-dda-023/2026-12-12T0645Z-native-column-table/base.json
