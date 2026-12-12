# Native Crystal Run · empty-brick coverage before optimizing

05:00 UTC · Software-only on exact [installed scalar DDA source](https://github.com/techrote/CYD-WANDERER/commit/1e579c617395fd44cb869ee819696d10527cc40b). The [04:45 cross-frame estimate](https://github.com/techrote/CYD-WANDERER/commit/586a5569d59de0c780238b97847f8022315b2fa9) put transport overlap below 1.024 ms useful tail at the measured pose. This experiment instead asks how often projection actually travels through provably empty spatial blocks.

Instrumented serial witness, GCC 14.2.0, exact 336 native 320×240 frames (25,804,800 displayed samples) plus its independent direct-ray pass. Total valid DDA cell visits across both: 886,072,746. At each valid coordinate, test a coarse occupancy OR, count a probe opportunity within an already known-empty block and continue the original walk. Instrumentation does not skip steps or change hit or shade. Zero false empty claims. Full witness output byte identical, RGB565 `ee8bec829a3132cd`, precise ray hits `9fbb5e1469b1c30c`, state/work/save `8266a6825b4396f0`, including original save mismatch.

| Brick X×Y×Z | Entries | Visits in empty brick | Empty visits after entry | Potential omitted fine probes |
|---|---:|---:|---:|---:|
| 2×2×2 | 467,158,888 | 634,383,058 | 309,666,982 | 34.95% |
| 4×4×4 | 263,326,356 | 136,635,010 | 99,627,290 | 11.24% |
| 8×8×8 | 149,137,088 | 0 | 0 | 0% |
| 2×1×2 | 546,530,280 | 758,000,616 | 302,490,234 | 34.14% |
| 4×1×4 | 380,106,414 | 574,621,830 | 339,657,038 | 38.33% |
| 8×1×8 | 292,034,766 | 20,496,728 | 12,732,994 | 1.44% |

**Decision:** reject coarse 8³; none is empty anywhere the rays reach. 4×1×4 is the best block here, 3,024 bits (378 bytes) ideally packed or 3,024 bytes byte-addressed. It still incurs on average more than one block entry for each fine probe removed, before block-boundary checks, tie preservation and bookkeeping. Do not treat 38% as a speedup. An exact candidate would only attempt it where multiple proven steps amortize lookup, and must preserve the order of single-axis floating additions, <=depth, equal-distance tie priority, step budget and shaped boundary checks. Compare against unchanged native control before any physical recommendation; no build/flash produced. Both host repetitions infer fixed occupancy for this single generated map; a deployed implementation must recalculate its map on edits.

Reproduce in `experiments/voxel-frontiers-003` at the linked commit. Save below as `probe.py` with writable path changed if needed. The column-banded run changes `(y>>q)` to `y` and `(cell[1]>>q)` to `cell[1]` inside the inserted instrumentation only. Build both unmodified and instrumented with:
```sh
g++ -O2 -std=c++17 -fno-fast-math -ffp-contract=off -fno-access-control \
  -DCAVERN_NIGHT_FOREST=1 -DCAVERN_NIGHTWOOD_LONG=1 -DCAVERN_SHAPE_LAB=1 \
  -DCAVERN_CRYSTAL_RUN=1 -DCAVERN_SCALAR_DDA=1 -Icavern -Ivendor/visions/include \
  /tmp/c9-0500/probe.cpp cavern/native_dda_witness.cpp -o probe
./probe > proof.json
```

<details><summary>Instrumentation</summary>

```python
from pathlib import Path
s=Path('cavern/cavern.cpp').read_text()
begin=s.index('Cavern::RayHit Cavern::rayPrepared(')
stop=s.index('#endif',begin)
f=s[begin:stop]
anchor='  if(origin.material&&fill(origin.material,0))return hit;'
f=f.replace(anchor,'''  static std::array<std::array<uint8_t, SizeX*SizeY*SizeZ>,3> coarse{};
  static bool built=false;
  if(!built){
   for(int z=0;z<SizeZ;++z)for(int x=0;x<SizeX;++x)for(int y=0;y<SizeY;++y)
    if(columnMaterial(z*SizeX+x,y))for(int k=0;k<3;++k){
     const int q=k+1, sx=(SizeX+(1<<q)-1)>>q, sz=(SizeZ+(1<<q)-1)>>q;
     coarse[k][(((y>>q)*sz)+(z>>q))*sx+(x>>q)]=1;
    }
   built=true;
  }
  int previous[3]={-1,-1,-1};
  struct Coverage {
   uint64_t visits=0, entries[3]{}, empty[3]{}, same_empty[3]{}, false_claims=0;
   ~Coverage(){std::fprintf(stderr,"visits=%llu false=%llu\\n",
    (unsigned long long)visits,(unsigned long long)false_claims);
    for(int k=0;k<3;++k)std::fprintf(stderr,"edge=%d entries=%llu empty_steps=%llu same_empty_steps=%llu\\n",
     2<<k,(unsigned long long)entries[k],(unsigned long long)empty[k],(unsigned long long)same_empty[k]);}
  };
  static Coverage br;
'''+anchor)
assert f.count('static Coverage br')==1
anchor='   const uint8_t value=columnMaterial(unsigned(index),cell[1]);'
assert f.count(anchor)==1
f=f.replace(anchor,anchor+'''
   ++br.visits;
   for(int k=0;k<3;++k){
    const int q=k+1,sx=(SizeX+(1<<q)-1)>>q,sz=(SizeZ+(1<<q)-1)>>q;
    const int key=(((cell[1]>>q)*sz)+(cell[2]>>q))*sx+(cell[0]>>q);
    const bool entered=key!=previous[k], air=!coarse[k][key];
    br.entries[k]+=entered; br.empty[k]+=air; br.same_empty[k]+=air&&!entered;
    br.false_claims+=air&&value; previous[k]=key;
   }
''')
Path('/tmp/c9-0500/probe.cpp').write_text('#include <cstdio>\n'+s[:begin]+f+s[stop:])

```
</details>
