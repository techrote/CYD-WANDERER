#include "visions/scene.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
namespace visions::population {Scene* makeCanopyVoxel(); Scene* makeCanopyVoxel008();}
using namespace visions;
struct World {
 std::vector<unsigned char> bytes=std::vector<unsigned char>(112000);
 Arena mem{bytes.data(),bytes.size()}; std::unique_ptr<Scene> s;
 World(Scene* scene,unsigned preset):s(scene){assert(s->init(mem,0,preset));}
 void step(int n){FrameContext f{};f.defer_projection=true;while(n--)s->update(f);s->refreshProjection(f);}
 void dump(const char* name,bool sky=false){static Palette p{};uint16_t row[kWidth];FILE* f=fopen(name,"wb");assert(f);
 for(int y=0;y<kHeight;++y){s->renderSpan(0,y,kWidth,row,RenderContext{p,{}});if(sky){int code=-1;for(int x=0;x<kWidth;++x){int c=bytes[24576+y*kWidth+x];if(c<30){if(code<0)code=c;else assert(c==code);}}}fwrite(row,2,kWidth,f);}fclose(f);}
};
int main(){
 for(unsigned p=0;p<3;++p){World a(population::makeCanopyVoxel008(),p),b(population::makeCanopyVoxel(),p);
  for(int count:{0,30,50,160}){a.step(count);b.step(count);assert(a.s->stateHash()==b.s->stateHash());}
 }
 World a(population::makeCanopyVoxel008(),1),b(population::makeCanopyVoxel(),1);
 a.step(240);b.step(240);a.s->beginTravel();b.s->beginTravel();
 a.step(1);b.step(1);a.dump("008-start.raw");b.dump("010-start.raw",true);
 assert(!memcmp(a.bytes.data(),b.bytes.data(),16384)); int replaced=0;
 for(int i=0;i<16384;++i){int j=16384+i/2,shift=(i&1)*4,old=(a.bytes[j]>>shift)&15,now=(b.bytes[j]>>shift)&15;
  assert(now!=0);if(old==0){assert(now==2);++replaced;} else assert(old==now);}
 assert(replaced>0);int x0,y0,x1,y1,u0,v0,u1,v1;unsigned h,h1;bool rev;
 a.s->coursePose(x0,y0,h,rev);b.s->coursePose(u0,v0,h1,rev);assert(h==h1);
 a.step(60);b.step(60);a.s->coursePose(x1,y1,h,rev);b.s->coursePose(u1,v1,h1,rev);
 double before=hypot(x1-x0,y1-y0),after=hypot(u1-u0,v1-v0);assert(after>0&&after/before>0.48&&after/before<0.52);
 a.s->travelInput(20,true);b.s->travelInput(20,true);a.step(52);b.step(52);
 a.s->travelInput(0,false);b.s->travelInput(0,false);a.step(80);b.step(80);
 b.s->coursePose(u0,v0,h,rev);b.step(30);b.s->coursePose(u1,v1,h1,rev);
 assert(h==h1&&(u0!=u1||v0!=v1));
 a.dump("008-turn.raw");b.dump("010-turn.raw",true);
 printf("PASS: 12 exact stock comparisons, terrain heights identical, %d water cells are dry forest floor with all other materials unchanged, half-speed %.2f%%, heading holds, tested sky rows X-uniform\n",replaced,100*after/before);
}
