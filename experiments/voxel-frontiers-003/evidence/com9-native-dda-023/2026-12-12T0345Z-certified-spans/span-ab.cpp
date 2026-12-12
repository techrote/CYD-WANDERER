#include "cavern.hpp"
#include <array>
#include <chrono>
#include <cstdio>
#include <algorithm>
#include <initializer_list>
#include <cstdint>
using namespace tangents;
using cavern::Cavern;
using Clock=std::chrono::steady_clock;
struct Result{std::array<uint16_t,320*240> pixels{};uint32_t steps=0,reused=0,same=0;double us=0;bool complete=false;};
void draw(Cavern& c,Result& ret,float a,bool span,bool copy){
 Cavern::Projection p;
 const auto t=Clock::now();
 c.startProjection(p,a,nullptr,nullptr,false,nullptr,true,true,4,Cavern::SurfaceReworked|(span?Cavern::SurfaceScanline:0),-1,Cavern::Raster::Native);
 for(unsigned end=8;end<=240;end+=8){
  c.projectThrough(p,end);
  if(copy)for(unsigned y=end-8;y<end;++y)c.renderRow(y,0,320,ret.pixels.data()+y*320);
 }
 ret.us=std::chrono::duration<double,std::micro>(Clock::now()-t).count();
 ret.steps=c.frameSteps();ret.reused=c.scanReused();ret.complete=p.displayComplete()&&c.edgeRays()==0;
}
int main(){
 Cavern c;Result a{},b{};
 std::puts("view,geometry,range,tick,mismatches,first_pixel,reference_steps,span_steps,certified_samples,reference_us,span_us");
 for(unsigned v=0;v<7;++v)for(unsigned g=0;g<4;++g)for(unsigned d:{12u,32u,64u,128u}){
  c.reset();if(!c.forestView(v))return 1;c.geometryMode(g);c.drawDistance(d);
  for(unsigned tick=0;tick<60;++tick){
   const float alpha=tick==23?.37f:1.f;
   if(tick==0||tick==23||tick==59){
    const auto state=c.stateHash();
    draw(c,a,alpha,false,true);draw(c,b,alpha,true,true);
    unsigned miss=0,first=a.pixels.size();
    for(unsigned i=0;i<a.pixels.size();++i)if(a.pixels[i]!=b.pixels[i]){if(!miss)first=i;++miss;}
    if(c.stateHash()!=state||!a.complete||!b.complete||a.reused||b.reused>76800)return 2;
    double control=0,alt=0;for(unsigned rep=0;rep<4;++rep){const bool enabled=((rep==1||rep==2)^bool((tick+v)&1));Result& r=enabled?b:a;draw(c,r,alpha,enabled,false);if(enabled)alt+=r.us*.5;else control+=r.us*.5;}
    std::printf("%u,%u,%u,%u,%u,%u,%u,%u,%u,%.5f,%.5f\n",v,g,d,tick,miss,first,a.steps,b.steps,b.reused,control,alt);
   }
   Input in;in.x=tick<30?.72f:-.58f;in.y=.9f;in.throttle=tick<30?.32f:-.22f;c.tick(in);
  }
 }
}
