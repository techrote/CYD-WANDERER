#pragma once
// Host fixtures only. Compile the witness with -fno-access-control; production
// firmware never gains private access or a different collision/save path.
#include "cavern/session.hpp"
#include <cmath>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

namespace rooflab {
using tangents::Input;
using tangents::cavern::Cavern;
using tangents::cavern::Session;
constexpr float Pi=3.14159265358979323846f;
struct Case {
 std::string name;
 unsigned view=0, geometry=0, range=32, ticks=0;
 bool hud=false, fixture=false, cameraOverride=false;
 float heading=0,pitch=0,alpha=1,speed=8;
 unsigned fixtureView=0;
};
inline void require(bool good,const char* why){if(!good)throw std::runtime_error(why);}
inline const char* sceneName(){return Cavern::CrystalRun?"crystal-run-023":Cavern::NightForest?"nightwood":"roofed-atlas";}
inline void fnv(uint64_t& h,const void* data,size_t n){
 const auto* p=static_cast<const uint8_t*>(data);
 for(size_t i=0;i<n;++i)h=(h^p[i])*1099511628211ull;
}
inline uint64_t sceneHash(const Cavern& c){
 uint64_t h=14695981039346656037ull;
 for(int y=0;y<Cavern::SizeY;++y)for(int z=0;z<Cavern::SizeZ;++z)for(int x=0;x<Cavern::SizeX;++x){
  const auto v=c.material(x,y,z);fnv(h,&v,1);
 }
 const auto g=c.geometryMode();fnv(h,&g,sizeof(g));return h;
}
inline uint64_t saveHash(const Cavern& c){
 uint8_t bytes[Cavern::SaveBytes]{};require(c.exportProgress(bytes,sizeof(bytes)),"export failed");
 uint64_t h=14695981039346656037ull;fnv(h,bytes,sizeof(bytes));return h;
}
inline void stackedFixture(Cavern& c,unsigned view){
 // The real engine's material encoding and shaped-cell law are deliberately
 // retained. Both passages share XZ extent, with a genuine separating slab.
 std::memset(c.cells_,0,sizeof(c.cells_));
 std::memset(c.occupied_,0,sizeof(c.occupied_));
 const int right=24,back=24;
 for(int z=0;z<Cavern::SizeZ;++z)for(int x=0;x<Cavern::SizeX;++x){
  c.set(x,0,z,2);
  if(x<1||x>right||z<1||z>back){for(int y=1;y<Cavern::SizeY;++y)c.set(x,y,z,1);}
  else {c.set(x,10,z,7);c.set(x,11,z,7);}
 }
 for(int x=8;x<=22;++x)for(int z=7;z<=20;++z)c.set(x,4,z,1);
 // An open stairwell at the far edge exposes upper and lower rooms at once.
 for(int x=18;x<=20;++x)for(int z=7;z<=9;++z)c.set(x,4,z,0);
 // A one-cell slit and two true shaped pillars make wrong occlusion obvious.
 for(int z=8;z<=20;++z)if(z!=14)for(int y=1;y<=3;++y)c.set(20,y,z,1);
 for(int y=1;y<=3;++y){c.set(12,y,12,3);c.set(13,y,16,3);}
 const Cavern::Pose poses[]={
  {5.5f,14.5f,1,Pi*.5f,.12f,0},
  {10.5f,14.5f,5,Pi*.5f,-.35f,0},
  {7.70f,14.5f,1,Pi*.5f,.60f,0},
  {18.5f,14.5f,1,Pi*.5f,-.60f,0}
 };
 c.state_=c.previous_=poses[view%4];c.cornerOcclusionDirty_=true;++c.revision_;
}
inline Input scriptedInput(unsigned tick){
 // Fixed 60Hz input. Full turn, acceleration, direction reversal, pitch limits,
 // wall contact and release all use the original tick/collision implementation.
 Input i{};
 if(tick<90){i.y=1;i.x=.18f;i.throttle=tick<40?.65f:-.65f;}
 else if(tick<180){i.y=1;i.x=1;i.throttle=-1;}
 else if(tick<270){i.y=-1;i.x=-.7f;i.throttle=1;}
 else if(tick<510){i.x=1;i.y=(tick%120)<60?1.f:0.f;}
 else if(tick<570){i.y=1;i.x=-1;i.throttle=-1;}
 else {i.held=tangents::Brake;}
 return i;
}
inline void configure(Session& s,const Case& c){
 require(s.reset(),"session reset fenced");
 if(c.fixture)stackedFixture(s.game_,c.fixtureView);
 else if(Cavern::NightForest)require(s.forestView(c.view),"named scene view unreachable");
 else {
  const Cavern::Pose atlas[]={
   {4.5f,4.5f,1,Pi*.5f,0,0},{8.5f,7.5f,1,0,.4f,0},
   {11.5f,8.5f,5,Pi*.5f,-.3f,0},{21.5f,11.5f,1,Pi*.5f,0,0},
   {25.5f,13.5f,1,Pi*.5f,.6f,0},{25.5f,25.5f,5,-Pi*.5f,-.6f,0},
   {21.5f,14.5f,1,-Pi*.5f,.2f,0}
  };
  s.game_.state_=s.game_.previous_=atlas[c.view%7];
 }
 if(Cavern::ShapeLab)require(s.geometryMode(c.geometry),"geometry not selectable");
 require(s.drawDistance(c.range),"draw range unavailable in pinned source");
 s.speed(Cavern::CrystalRun?c.speed:2.1f);
 for(unsigned tick=0;tick<c.ticks;++tick)s.step(scriptedInput(tick));
 if(c.cameraOverride){s.game_.state_.heading=c.heading;s.game_.state_.pitch=c.pitch;s.game_.previous_=s.game_.state_;}
 if(!c.hud)require(s.bootControl()&&s.cleanView(),"HUDless control unavailable");
 require(!s.portrait_,"landscape fixture unexpectedly portrait");
}
inline std::vector<Case> cases(bool smoke=false){
 std::vector<Case> out;
 const unsigned geometryCount=Cavern::CrystalRun?4:Cavern::ShapeLab?3:1;
 const unsigned viewCount=Cavern::CrystalRun?7:Cavern::ShapeLab?7:Cavern::LongForest?6:Cavern::NightForest?4:7;
 const std::vector<unsigned> ranges=Cavern::ShapeLab?std::vector<unsigned>{12,32,64,128}:
   Cavern::LongForest?std::vector<unsigned>{12,32,64,96}:std::vector<unsigned>{12,24,32,48};
 for(unsigned view=0;view<viewCount;++view)for(unsigned g=0;g<geometryCount;++g)
 for(unsigned range:ranges)for(bool hud:{false,true})for(unsigned ticks:{0u,23u,180u}){
  Case c{};c.view=view;c.geometry=g;c.range=range;c.hud=hud;c.ticks=ticks;c.alpha=ticks==23?.37f:1.f;
  c.name="view"+std::to_string(view)+"-g"+std::to_string(g)+"-r"+std::to_string(range)+"-t"+std::to_string(ticks)+(hud?"-hud":"-clean");
  if(!smoke||(view==0||view==viewCount-1)&&(g==0||g==geometryCount-1)&&range==ranges.back()&&ticks==0)out.push_back(c);
 }
 for(unsigned angle=0;angle<16;++angle)for(float pitch:{-.6f,0.f,.6f})for(bool hud:{false,true}){
  Case c{};c.view=viewCount-1;c.geometry=geometryCount-1;c.range=ranges.back();c.hud=hud;
  c.cameraOverride=true;c.heading=-Pi+angle*(2*Pi/16);c.pitch=pitch;
  c.name="fullturn"+std::to_string(angle)+"-pitch"+std::to_string(pitch)+(hud?"-hud":"-clean");
  if(!smoke||angle==0&&!hud)out.push_back(c);
 }
 for(unsigned v=0;v<4;++v)for(unsigned g=0;g<geometryCount;++g)for(bool hud:{false,true}){
  Case c{};c.fixture=true;c.fixtureView=v;c.geometry=g;c.range=ranges.back();c.hud=hud;
  c.name="stacked"+std::to_string(v)+"-g"+std::to_string(g)+(hud?"-hud":"-clean");
  if(!smoke||g==geometryCount-1&&!hud)out.push_back(c);
 }
 for(unsigned ticks:{90u,270u,390u,510u,570u,600u})for(bool hud:{false,true}){
  Case c{};c.view=0;c.geometry=geometryCount-1;c.range=ranges.back();c.ticks=ticks;c.speed=12;c.hud=hud;
  c.name="highspeed-route-t"+std::to_string(ticks)+(hud?"-hud":"-clean");
  if(!smoke||ticks==390&&!hud)out.push_back(c);
 }
 return out;
}
}
