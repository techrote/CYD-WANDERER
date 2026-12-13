#include "cavern/session.hpp"
#include "cavern/atlas_triage.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace tangents::cavern;
using R=Cavern::Raster;
static void require(bool v){if(!v)std::abort();}
// The exact motion function is spliced from the firmware entrypoint below.
tangents::Input atlasRouteInput(unsigned n){
 tangents::Input i;
 if(n>=8&&n<22)i.y=1.f;
 else if(n>=22&&n<31)i.x=.72f;
 else if(n>=40&&n<52)i.y=-.82f;
 else if(n>=52&&n<60)i.x=-.72f;
 return i;
}

int main(){
 std::array<uint32_t,70> poses{},rayCounts{};
 std::array<uint16_t,76800> portraitIdle{},landscapeIdle{},full{};
 for(unsigned o=0;o<2;++o){
  const bool portrait=o==0;auto s=std::make_unique<Session>();s->portrait(portrait);s->drawDistance(24);s->speed(2.1f);
  const auto begin=s->game().pose();float maxMove=0.,maxTurn=0.;
  std::array<unsigned,3> tiers{};AtlasMotion motion;
  for(unsigned n=0;n<70;++n){
   const auto command=atlasRouteInput(n);
   for(unsigned k=0;k<6;++k)s->step(command);
   const auto& p=s->game().pose();
   maxMove=std::max(maxMove,std::hypot(p.x-begin.x,p.z-begin.z));
   maxTurn=std::max(maxTurn,std::abs(p.heading-begin.heading));
   require(s->game().traversable(p.x,p.feet,p.z,false));
   const auto state=s->game().stateHash();
   const auto tier=motion.detect(p,command.x!=0.f,s->game().climbing(),n*100u);
   const unsigned div=Cavern::nativeRaster(tier)?1:Cavern::atlasDivisor(tier);
   require(div<=3);++tiers[div-1];
   const auto r=Cavern::atlasOrientation(tier,portrait);
   const unsigned rays=Cavern::scaledAxis(320,div)*Cavern::scaledAxis(240,div);
   if(o){require(poses[n]==state&&rayCounts[n]==rays);}else{poses[n]=state;rayCounts[n]=rays;}
   Cavern::Projection f;
   require(s->beginBandedFrame(f,1.f,nullptr,nullptr,false,nullptr,true,true,4,Cavern::SurfaceReworked,-1,r));
   require(f.height()==Cavern::scaledAxis(240,div));
   for(int y=0;y<240;y+=8){
    require(s->projectDisplayRowsThrough(y+8));
    for(int k=y;k<y+8;++k){
     s->renderRow(k,0,320,full.data()+k*320);
     for(int x=0;x<320;x+=17){
      uint16_t span[19];std::fill(std::begin(span),std::end(span),0x1);
      const int m=std::min(17,320-x);s->renderRow(k,x,m,span+1);
      require(span[0]==1&&span[m+1]==1);
      require(std::equal(span+1,span+1+m,full.data()+k*320+x));
     }
    }
   }
   require(s->projectionComplete()&&state==s->game().stateHash()&&s->game().frameSteps()>0);
   s->endFrame();
   if(n==0)(portrait?portraitIdle:landscapeIdle)=full;
  }
  require(maxMove>2.f&&maxTurn>0.8f&&tiers[0]>0&&tiers[1]>0&&tiers[2]>0);
  std::printf("%s: %u native %u half %u third; displacement %.3f; heading excursion %.3f rad; contacts %u\\n",portrait?"portrait":"landscape",tiers[0],tiers[1],tiers[2],double(maxMove),double(maxTurn),unsigned(s->game().status().collisions));
 }
 unsigned errors=0;for(unsigned y=0;y<240;++y)for(unsigned x=0;x<240;++x)
   errors+=portraitIdle[x*320+279-y]!=landscapeIdle[y*320+x+40];
 std::printf("common square native spawn %u differences of 57600; 140 coherent frames\\n",errors);
}

