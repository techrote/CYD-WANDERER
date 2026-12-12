#!/usr/bin/env bash
set -euo pipefail
: "${XTENSA_PREFIX:?set e.g. /path/to/xtensa-esp32-elf/bin/xtensa-esp32-elf-}"
flags=(-std=gnu++17 -O2 -fno-fast-math -ffp-contract=off -mlongcalls -ffunction-sections -fdata-sections -DCAVERN_SCALAR_DDA=1 -DCAVERN_NIGHT_FOREST=1 -DCAVERN_NIGHTWOOD_LONG=1 -DCAVERN_SHAPE_LAB=1 -DCAVERN_CRYSTAL_RUN=1 -I. -Icavern -Ivendor/visions/include)
python3 native-u.py
for f in cavern u_candidate; do
 "${XTENSA_PREFIX}g++" "${flags[@]}" -fstack-usage -c "cavern/$f.cpp" -o "$f.o"
 "${XTENSA_PREFIX}objdump" -dr "$f.o" > "$f.asm"
 "${XTENSA_PREFIX}size" -A "$f.o" > "$f.size"
done
for f in cavern u_candidate; do
 echo "=== $f ==="
 grep -E 'nativeU|[.]text[.].*projectThrough' "$f.size"
 grep -E 'projectThrough' "$f.su"
 grep -nE '__divsf3|nativeU' "$f.asm" | tail -30
done
