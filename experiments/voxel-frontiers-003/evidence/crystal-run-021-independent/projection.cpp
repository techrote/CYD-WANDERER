#include "cavern/cavern.hpp"
#include <chrono>
#include <cstdio>
#include <cassert>
#include <array>
using namespace tangents::cavern;
int main(){
 static_assert(Cavern::CrystalRun);
 using clock=std::chrono::steady_clock;
 std::puts("geometry,range,view,jobRows,repeat,ns,steps,shapeChecks");
 for(unsigned geom=0;geom<4;++geom)for(unsigned range:{48u,64u,96u,128u}){
  Cavern c;c.reset();assert(c.geometryMode(geom));c.drawDistance(range);
  for(unsigned view=0;view<7;++view){assert(c.forestView(view));for(unsigned rows:{4u,8u}){
   c.prepare(1.f,nullptr,nullptr,false,nullptr,true,true,rows,Cavern::SurfaceReworked);
   for(unsigned i=0;i<4;++i){
    const auto t=clock::now();c.prepare(1.f,nullptr,nullptr,false,nullptr,true,true,rows,Cavern::SurfaceReworked);
    const auto ns=std::chrono::duration_cast<std::chrono::nanoseconds>(clock::now()-t).count();
    std::printf("%u,%u,%u,%u,%u,%lld,%u,%u\n",geom,range,view,rows,i,(long long)ns,c.frameSteps(),c.shapeChecks());
   }
  }}
 }
}
