#include "cavern/session.hpp"
#include "cavern/field_rows.hpp"
#include <array>
#include <cassert>
#include <iostream>
using namespace tangents::cavern;
using Frame=std::array<uint16_t,240*320>;
static void touch(Session&s,bool down,int x,int y){s.pointer(down,319-y,x);}
static unsigned draw(Session&s,Cavern::Raster r,int field,Frame& b){
 Cavern::Projection f;
 assert(s.beginBandedFrame(f,1,nullptr,nullptr,false,nullptr,true,true,field>=0?8:4,
   Cavern::SurfaceReworked|Cavern::SurfaceLamps|Cavern::SurfaceAccent,field,r));
 unsigned count=0,chunk=field<0?8:field>=2?4:1;
 for(int y=0;y<240;y+=chunk){
  if(!fieldSelects(field,y))continue;
  assert(s.projectDisplayRowsThrough(y+chunk));
  for(unsigned j=y;j<y+chunk;++j){assert(f.readyDisplayRow(j));s.renderRow(j,0,320,b.data()+320*j);count+=180;}
 }
 assert(s.projectDisplayRowsThrough(240)&&s.projectionComplete());
 s.endFrame();
 return count;
}
int main(){
 Session s; s.portrait(true); s.drawDistance(24);
 static_assert(Cavern::PortraitView==180);
 Frame native{};assert(draw(s,Cavern::Raster::PortraitNative,-1,native)==43200);
 const auto steps=s.game().frameSteps();
 for(int group:{0,2}){
  Frame combined{};combined.fill(0xabcd);
  assert(draw(s,Cavern::Raster::PortraitNative,group,combined)==21600);auto first=s.game().frameSteps();
  for(unsigned y=0;y<240;++y){if(fieldSelects(group,y))assert(std::equal(combined.begin()+320*y,combined.begin()+320*(y+1),native.begin()+320*y));else for(unsigned x=0;x<320;++x)assert(combined[y*320+x]==0xabcd);}
  assert(draw(s,Cavern::Raster::PortraitNative,group+1,combined)==21600);
  assert(combined==native&&s.game().frameSteps()+first==steps);
 }
 Frame adaptive{},corners{};
 draw(s,Cavern::Raster::Portrait,-1,adaptive);
 draw(s,Cavern::Raster::PortraitEdges,-1,corners);
 unsigned differences=0;for(unsigned y=0;y<240;++y){for(unsigned x=0;x<140;++x)assert(adaptive[y*320+x]==corners[y*320+x]);for(unsigned x=140;x<320;++x)differences+=adaptive[y*320+x]!=corners[y*320+x];}
 assert(differences>0&&s.game().edgeRays()<=1920&&differences<=s.game().edgeRays());
 auto alone=s.game().edgeRays();
 touch(s,true,110,90);touch(s,false,110,90);assert(s.paused());
 for(unsigned i=0;i<5;++i){touch(s,true,130,307);touch(s,false,130,307);assert(s.atlasPresentation()==(i+1)%5);}
 touch(s,true,35,217);touch(s,false,35,217);assert(!s.paused());
 touch(s,true,28,223);touch(s,false,28,223);assert(s.game().pose().pitch>.3);
 Frame pitched{},rec{};draw(s,Cavern::Raster::PortraitNative,-1,pitched);assert(pitched!=native);
 draw(s,Cavern::Raster::PortraitNative,2,rec);draw(s,Cavern::Raster::PortraitNative,3,rec);assert(rec==pitched);
 std::cout<<"180 viewport; 43200 native; 21600 x2 field RGB565 and DDA exact at rest; grouped also pitched; "<<alone<<" edge rays "<<differences<<" changed pixels; footer cycles all five modes\n";
}
