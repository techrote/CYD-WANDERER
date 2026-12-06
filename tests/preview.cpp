#include "walk.hpp"
#include <cstdio>
int main(){
  using namespace wander;
  if(!selfTest())return 2;
  uint64_t checksums[4]{};
  for(int i=0;i<4;++i){
    Walk walk;
    if(i==1)walk.camera.p={-2,8};
    if(i==2)walk.camera.p={3,19};
    if(i==3){walk.scene=1;walk.camera.p={0,0};}
    Frame frame;frame.build(walk,1540);
    char p[64];std::snprintf(p,sizeof(p),"crystal-%d.ppm",i);
    auto *f=std::fopen(p,"wb");if(!f)return 3;std::fprintf(f,"P6\n%d %d\n255\n",W,H);
    for(unsigned n=1;n<frame.n;++n)if(frame.sprites[n].z>frame.sprites[n-1].z)return 4;
    uint16_t padded[W+2]{}; auto *line=padded+1;
    padded[0]=0xa11a;padded[W+1]=0x5eed;
    uint64_t check=14695981039346656037ull;
    for(int y=0;y<H;++y){frame.row(y,line);if(padded[0]!=0xa11a||padded[W+1]!=0x5eed)return 5;
      for(int x=0;x<W;++x){uint16_t c=line[x];check=(check^c)*1099511628211ull;
      std::fputc(((c>>11)&31)*255/31,f);std::fputc(((c>>5)&63)*255/63,f);std::fputc((c&31)*255/31,f);
    }}
    std::fclose(f);checksums[i]=check;
    for(int prior=0;prior<i;++prior)if(checksums[prior]==check)return 6;
    std::printf("camera %d frame %016llx\n",i,(unsigned long long)check);
  }
}
