from pathlib import Path
s=Path('cavern/cavern.cpp').read_text()
a=s.index('Cavern::RayHit Cavern::rayPrepared(')
b=s.index('#endif',a)
f=s[a:b]
pre='  if(origin.material&&fill(origin.material,0))return hit;'
n=f.count(pre); assert n==1
f=f.replace(pre,'''  // Host-only immutable Crystal Run layout. Not safe for mutable maps.
  constexpr int bx=(SizeX+3)/4,bz=(SizeZ+3)/4;
  static const auto occ=[&](){
   std::array<uint8_t,bx*bz*SizeY> arr{};
   for(int z=0;z<SizeZ;++z)for(int y=0;y<SizeY;++y)for(int x=0;x<SizeX;++x)
    if(columnMaterial(z*SizeX+x,y))arr[(y*bz+(z>>2))*bx+(x>>2)]=1;
   return arr;
  }();
'''+pre)
needle='   const uint8_t value=columnMaterial(unsigned(index),cell[1]);'
assert f.count(needle)==1
f=f.replace(needle,'''   const unsigned bi=(cell[1]*bz+(cell[2]>>2))*bx+(cell[0]>>2);
   const uint8_t value=occ[bi]?columnMaterial(unsigned(index),cell[1]):0;''')
Path('/tmp/c9-0515/candidate.cpp').write_text(s[:a]+f+s[b:])
