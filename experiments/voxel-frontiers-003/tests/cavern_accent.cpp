#include "../cavern/fixtures.hpp"
#include "../cavern/session.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <cmath>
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
 unsigned frames=0,same=0,best=0,bw=0,bc=0,ladder=0;bool finished=false;
 for(unsigned i=0;i<11000;++i){
  const auto p=s.game().pose();
  const auto st=s.game().status();
  if(i%41==0||st.complete){
   std::array<uint8_t,Cavern::SaveBytes> j{},k{};assert(s.save(j.data(),j.size()));
   const auto old=s.game().stateHash();
   grab(s,base,0);
   const auto steps=s.game().frameSteps();const auto mx=s.game().maxRaySteps();
   grab(s,accent,Cavern::SurfaceAccent);
   assert(s.game().frameSteps()==steps&&s.game().maxRaySteps()==mx);
   grab(s,repeat,Cavern::SurfaceAccent,true,true);assert(accent==repeat);
   assert(s.game().frameSteps()==steps&&s.game().maxRaySteps()==mx);
   grab(s,repeat,0);assert(base==repeat);++same;
   assert(s.save(k.data(),k.size())&&j==k&&old==s.game().stateHash());
   if(std::abs(p.x-21.5f)<5&&std::abs(p.z-12.5f)<6&&p.feet<2){
    unsigned warm=0,cool=0;
    const float sh=std::sin(p.heading),ch=std::cos(p.heading),sp=std::sin(p.pitch),cp=std::cos(p.pitch);
    for(int y=0;y<Cavern::RenderHeight;++y)for(int x=0;x<Cavern::RenderWidth;++x){
     const float v=(Cavern::RenderHeight*.5f-y-.5f)/110.f,u=(x+.5f-Cavern::RenderWidth*.5f)/110.f;
     const float ff=cp-v*sp;
     const auto hit=s.game().ray(p.x,p.feet+1.35f,p.z,sh*ff+ch*u,sp+v*cp,ch*ff-sh*u);
     const auto idx=y*2*Width+x*2;const unsigned a=accent[idx];
     if(hit.hit&&hit.material==6){assert(accent[idx]==base[idx]);++ladder;continue;}
     const int rb=int((a>>11)*255/31)-int((a&31)*255/31);
     warm+=rb>40;cool+=rb< -25;
    }
    if(std::min(warm,cool)>best){best=std::min(warm,cool);bw=warm;bc=cool;bestA=base;bestB=accent;}
   }
   ++frames;
  }
  if(st.complete){finished=true;break;}
  s.step(pilot.next(st,s.game().climbing()));
 }
 assert(finished&&best>250&&same==frames&&ladder>100);
 if(argc>1){auto* f=std::fopen(argv[1],"wb");assert(f);std::fprintf(f,"P6\n640 240\n255\n");
 for(int y=0;y<240;++y){for(int x=0;x<320;++x)word(f,bestA[y*320+x]);for(int x=0;x<320;++x)word(f,bestB[y*320+x]);}std::fclose(f);}
 std::printf("%u moving A/B poses: exact accent strip/full, off restore, save and rays; %u unchanged glyph samples. Representative internal frame %u warm / %u cool (RGB R-B thresholds).\n",frames,ladder,bw,bc);
}
