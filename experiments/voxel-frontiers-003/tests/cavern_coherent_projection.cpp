#include "../cavern/fixtures.hpp"
#include "../cavern/session.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <cmath>
#include <chrono>
using namespace tangents;
using namespace tangents::cavern;
using Image=std::array<uint16_t,Width*Height>;
static void grab(Session& s,Image& img,unsigned mode,bool light=true,bool strips=false){
 Cavern::Projection p;
 if(strips)assert(s.beginBandedFrame(p,1,nullptr,nullptr,false,nullptr,light,true,4,uint8_t(mode)));
 else assert(s.beginFrame(1,nullptr,nullptr,false,nullptr,light,true,4,uint8_t(mode)));
 for(int y=0;y<Height;++y){
  if(strips)assert(s.projectDisplayRowsThrough(y+1));
  s.game().renderRow(y,0,Width,img.data()+y*Width);
 }
 if(strips)assert(s.projectionComplete());
 s.endFrame();
}
static void word(std::FILE* f,uint16_t v){
 const unsigned char rgb[]={uint8_t((v>>11)*255/31),uint8_t(((v>>5)&63)*255/63),uint8_t((v&31)*255/31)};
 std::fwrite(rgb,1,3,f);
}
int main(int argc,char** argv){
 Session s; fixtures::Pilot pilot;pilot.reset(true,false,false);
 Image base{},accent{},repeat{},bestA{},bestB{};
 uint64_t spokes=0; unsigned moved=0; double baseMs=0,spanMs=0;
 unsigned frames=0,same=0,best=0,bw=0,bc=0,ladder=0;bool finished=false;
 for(unsigned i=0;i<11000;++i){
  const auto p=s.game().pose();
  const auto st=s.game().status();
  if(i%41==0||st.complete){
   std::array<uint8_t,Cavern::SaveBytes> j{},k{};assert(s.save(j.data(),j.size()));
   const auto old=s.game().stateHash();
   using T=std::chrono::steady_clock;
   const auto timed=[&](Image& im,unsigned mode,double& sum){const auto start=T::now();grab(s,im,mode);sum+=std::chrono::duration<double,std::milli>(T::now()-start).count();};
   if(frames&1){
    timed(repeat,Cavern::SurfaceScanline|Cavern::SurfaceStrata,spanMs);
    spokes+=s.game().scanReused();
    timed(base,Cavern::SurfaceStrata,baseMs);
   }else{
    timed(base,Cavern::SurfaceStrata,baseMs);
    timed(repeat,Cavern::SurfaceScanline|Cavern::SurfaceStrata,spanMs);
    spokes+=s.game().scanReused();
   }
   assert(base==repeat);
   const auto steps=s.game().frameSteps();const auto mx=s.game().maxRaySteps();
   grab(s,repeat,Cavern::SurfaceScanline|Cavern::SurfaceStrata,true,true);assert(base==repeat);
   assert(s.game().frameSteps()==steps&&s.game().maxRaySteps()==mx);
   grab(s,accent,Cavern::SurfaceReworked);
   assert(s.game().frameSteps()==steps&&s.game().maxRaySteps()==mx);
   grab(s,repeat,Cavern::SurfaceScanline|Cavern::SurfaceReworked,true,true);assert(accent==repeat);++same;
   assert(s.game().frameSteps()==steps&&s.game().maxRaySteps()==mx);
   assert(s.save(k.data(),k.size())&&j==k&&old==s.game().stateHash());
   moved+=p.speed!=0;
   if(std::abs(p.x-21.5f)<5&&std::abs(p.z-12.5f)<6&&p.feet<2){
    unsigned changed=0,rock=0;
    const float sh=std::sin(p.heading),ch=std::cos(p.heading),sp=std::sin(p.pitch),cp=std::cos(p.pitch);
    for(int y=0;y<Cavern::RenderHeight;++y)for(int x=0;x<Cavern::RenderWidth;++x){
     const float v=(Cavern::RenderHeight*.5f-y-.5f)/110.f,u=(x+.5f-Cavern::RenderWidth*.5f)/110.f;
     const float ff=cp-v*sp;
     const auto hit=s.game().ray(p.x,p.feet+1.35f,p.z,sh*ff+ch*u,sp+v*cp,ch*ff-sh*u);
     const auto idx=y*2*Width+x*2;
     if(hit.hit&&hit.material==6){assert(accent[idx]==base[idx]);++ladder;continue;}
     changed+=accent[idx]!=base[idx];rock+=(hit.hit&&hit.material==1&&hit.axis!=1&&accent[idx]!=base[idx]);
    }
    if(rock>best){best=rock;bw=changed;bc=rock;bestA=base;bestB=accent;}
   }
   ++frames;
  }
  if(st.complete){finished=true;break;}
  s.step(pilot.next(st,s.game().climbing()));
 }
 assert(finished&&best>250&&same==frames&&ladder>100&&spokes>50000&&moved>10);
 if(argc>1){auto* f=std::fopen(argv[1],"wb");assert(f);std::fprintf(f,"P6\n640 240\n255\n");
 for(int y=0;y<240;++y){for(int x=0;x<320;++x)word(f,bestA[y*320+x]);for(int x=0;x<320;++x)word(f,bestB[y*320+x]);}std::fclose(f);}
 std::printf("%u route poses (%u moving), exact RGB565 both textures (strip/full), ray counters, state and save; %llu/%u certified samples; %u unchanged glyph samples; texture comparison %u changed blue rock / %u total. Stock prepared %.2f ms, scanlines %.2f ms (native projection+frame only).\n",frames,moved,(unsigned long long)spokes, frames*Cavern::RenderWidth*Cavern::RenderHeight,ladder,bc,bw,baseMs,spanMs);
}
