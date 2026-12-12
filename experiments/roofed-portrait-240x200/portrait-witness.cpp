#include "cavern/session.hpp"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <iostream>
using namespace tangents;
using namespace tangents::cavern;
static void touch(Session& s,bool down,int x,int y,bool valid=true){s.pointer(down,319-y,x,valid);}
static uint64_t frame(Session& s){
 Cavern::Projection f;assert(s.beginBandedFrame(f,1,nullptr,nullptr,false,nullptr,true,true,4,
   Cavern::SurfaceReworked|Cavern::SurfaceLamps|Cavern::SurfaceAccent,-1,Cavern::Raster::PortraitNative));
 assert(f.height()==240&&Cavern::PortraitView==200);
 uint64_t rgb=1469598103934665603ULL,ui=rgb;unsigned px=0;
 for(int end=8;end<=240;end+=8){assert(s.projectDisplayRowsThrough(end));for(int y=end-8;y<end;++y){
  std::array<uint16_t,320> row{};s.renderRow(y,0,320,row.data());
  for(unsigned x=0;x<320;++x){auto& h=x<120?ui:rgb;h=(h^row[x])*1099511628211ULL;px+=x>=120;}
 }}
 assert(px==48000&&s.projectionComplete());s.endFrame();
 std::cout<<rgb<<' '<<ui<<' '<<s.game().frameSteps()<<'\n';return rgb;
}
int main(){
 Session s;s.portrait(true);s.drawDistance(24);
 const auto first=frame(s);
 touch(s,true,24,218);touch(s,false,24,218);
 assert(s.game().pose().pitch>.35&&!s.paused());const auto angled=frame(s);assert(angled!=first);
 touch(s,true,25,303);touch(s,false,25,303);assert(std::abs(s.game().pose().pitch)<.001f);
 touch(s,true,30,284);assert(s.game().pose().pitch<-.35);touch(s,false,30,284);
 assert(std::abs(s.game().pose().pitch)<.001f);
 auto q=s.game().pose();touch(s,true,124,270);touch(s,true,174,225);
 for(int n=0;n<24;++n)s.advance(16667);assert(s.game().pose().heading>q.heading+.3f);
 assert(s.game().pose().speed>1.f);frame(s);
 touch(s,false,174,225);for(int n=0;n<40;++n)s.advance(16667);
 assert(std::abs(s.game().pose().speed)<.001f&&!s.paused());frame(s);
 touch(s,true,180,230);touch(s,true,110,110);touch(s,false,110,110);assert(!s.paused());
 touch(s,true,110,100);touch(s,false,110,100);assert(s.paused());frame(s);
 touch(s,true,180,226);touch(s,false,180,226);assert(s.game().drawDistance()==48&&s.paused());
 touch(s,true,30,225);touch(s,false,30,225);assert(!s.paused());frame(s);
 touch(s,true,165,250);touch(s,true,198,225);s.advance(33334);
 touch(s,true,0,0,false);touch(s,true,124,220);touch(s,false,124,220);assert(!s.paused());
}
