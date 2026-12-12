#!/usr/bin/env bash
set -euo pipefail
base=144a5dcea5885773ae845df9d0b4a0d0e80266d9
envname=cyd-cavern-crystal-run-scalar
target=experiments/voxel-frontiers-003
evidence=evidence/com9-native-dda-023/2026-12-12T0645Z-native-column-table/native-u.py
pio="${PIO:?set path to the pinned PlatformIO executable}"
out="${1:?give absolute output directory}"
[[ $out = /* ]] && mkdir -p "$out"
[[ $(git rev-parse HEAD) = "$base" && -z $(git status --porcelain) ]]
cd "$target"
build=".pio/build/$envname"
for case in control lookup; do
 if [[ $case = lookup ]]; then
   python3 "$evidence"
   mv cavern/u_candidate.cpp cavern/cavern.cpp
   git -c user.name=Dot -c user.email=dot@users.noreply.github.com commit -m 'Native landscape immutable column factors' -- cavern/cavern.cpp
 fi
 "$pio" run -j 6 -e "$envname"
 mkdir -p "$out/$case"
 cp "$build"/{firmware.elf,firmware.bin,firmware.map,resources.json,build-receipt.json} "$out/$case/"
 git show --pretty=raw -s > "$out/$case/commit.txt"
done
python3 - "$out" <<'PY'
import hashlib,json,pathlib,sys
d=pathlib.Path(sys.argv[1])
a,b=[json.loads((d/x/'build-receipt.json').read_text()) for x in ('control','lookup')]
assert not a['dirty'] and not b['dirty']
assert a['compiler']==b['compiler'] and a['resolved_packages']==b['resolved_packages']
assert a['inputs'].keys()==b['inputs'].keys()
assert {k for k,v in a['inputs'].items() if v!=b['inputs'][k]}=={'cavern/cavern.cpp'}
for label,r in [('control',a),('lookup',b)]:
 x=d/label/'firmware.bin'
 assert hashlib.sha256(x.read_bytes()).hexdigest()==r['outputs']['firmware.bin']
 assert r['source_sha256'].encode() in x.read_bytes()
 print(label,r['commit'],r['source_sha256'],x.stat().st_size,r['outputs']['firmware.bin'])
PY
