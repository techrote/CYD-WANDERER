#include "isometric.hpp"
#include "expedition_fixture.hpp"
#include "../common/input.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <limits>
#include <string>
using namespace tangents;
using tangents::isometric::Isometric;
namespace fixture=tangents::isometric::fixture;
namespace {
uint64_t checks=0;
void check(bool condition){++checks;if(!condition){std::fprintf(stderr,"check %llu failed\n",static_cast<unsigned long long>(checks));std::abort();}}
uint32_t frameHash(Isometric& game,Quality q=Quality::Balanced) {
  RenderSettings settings;settings.quality=q;game.prepare(1,settings);
  uint16_t row[Width];uint32_t hash=2166136261u;
  for(int y=0;y<Height;++y){game.renderRow(y,0,Width,row);for(auto p:row){hash^=p;hash*=16777619u;}}
  return hash;
}
void capture(Isometric& game,const std::string& path){
  game.prepare(1,RenderSettings{});std::ofstream f(path,std::ios::binary);check(bool(f));
  f<<"P6\n320 240\n255\n";uint16_t row[Width];
  for(int y=0;y<Height;++y){game.renderRow(y,0,Width,row);for(auto p:row){char rgb[]={char(((p>>11)&31)*255/31),char(((p>>5)&63)*255/63),char((p&31)*255/31)};f.write(rgb,3);}}
}
void picking(Isometric& game) {
  game.prepare(1,RenderSettings{});
  std::array<int16_t,Width*Height> owner;owner.fill(-1);
  const auto contains=[](const std::array<std::array<int,2>,4>& v,int x,int y){
    int sign=0;for(unsigned i=0;i<4;++i){const auto& a=v[i];const auto& b=v[(i+1)%4];const int c=(b[0]-a[0])*(y-a[1])-(b[1]-a[1])*(x-a[0]);if(!c)continue;const int n=c>0?1:-1;if(sign&&sign!=n)return false;sign=n;}return true;
  };
  // Independent polygon painter, including actual foreground side rejection.
  for(int depth=0;depth<63;++depth)for(int x=0;x<32;++x){
    const int z=depth-x;if(z<0||z>=32)continue;const int h=game.heightAt(x,z);int px=0,py=0;game.project(x+.5f,z+.5f,h,px,py);const int d=h*7;
    const std::array<std::array<int,2>,4> top={{{px,py-5},{px+10,py},{px,py+5},{px-10,py}}};
    const std::array<std::array<int,2>,4> left={{{px-10,py},{px,py+5},{px,py+5+d},{px-10,py+d}}};
    const std::array<std::array<int,2>,4> right={{{px,py+5},{px+10,py},{px+10,py+d},{px,py+5+d}}};
    for(int yy=std::max(0,py-5);yy<=std::min(Height-1,py+5+d);++yy)for(int xx=std::max(0,px-10);xx<=std::min(Width-1,px+10);++xx){
      if(h&&(contains(left,xx,yy)||contains(right,xx,yy)))owner[yy*Width+xx]=-1;
      if(contains(top,xx,yy))owner[yy*Width+xx]=static_cast<int16_t>(z*32+x);
    }
  }
  for(int y=16;y<216;++y)for(int x=0;x<Width;++x){int cx=0,cz=0;bool selected=game.pick(x,y,cx,cz);const int expected=owner[y*Width+x];check(selected==(expected>=0));if(selected)check(cz*32+cx==expected);}
}
void gates(){
  Isometric game;game.reset(2,9);check(game.heightAt(16,21)==10);check(!game.traversable(16.5f,21.5f,4));
  game.reset(3,9);check(game.heightAt(14,7)==10&&game.heightAt(24,14)==10&&game.heightAt(14,24)==10);check(game.openGateMask()==0);
  game.reset(1,9);check(game.heightAt(10,12)==0&&game.heightAt(10,6)==2);check(game.heightAt(23,10)==5&&game.heightAt(24,10)==6);
  for(unsigned s=0;s<Isometric::SceneCount;++s){game.reset(s,9);check(game.status().scene==s);check(game.heightAt(5,5)==2);check(game.discoveryTotal()==(s?2:0));}
  game.reset(255,9);check(game.status().scene==3);float x=0,z=0;check(!game.relayLocation(4,x,z)&&!game.discoveryLocation(2,x,z));
}
void route(unsigned scene,const std::string& directory){
  Isometric game,replay;game.reset(scene,103);replay.reset(scene,103);const auto path=fixture::route(scene);
  std::ofstream trace;if(!directory.empty()){trace.open(directory+"/mesa-"+std::to_string(scene)+"-input.csv");trace<<std::setprecision(std::numeric_limits<float>::max_digits10)<<"tick,input_x,input_y,held,pressed,x,z,height,relays,archives,gates,complete\n";capture(game,directory+"/mesa-"+std::to_string(scene)+"-start.ppm");}
  picking(game);check(frameHash(game)==frameHash(game,Quality::Reference));
  unsigned lastRelayMask=0;
  for(unsigned i=0;i<path.count;++i){const auto& point=path.points[i];unsigned budget=0;
    while(!fixture::arrived(game.status(),point)&&budget++<1800){
      const Input input=fixture::steer(game.status(),point);game.tick(input);replay.tick(input);
      const auto s=game.status();const auto r=replay.status();check(s.x==r.x&&s.z==r.z&&s.y==r.y&&s.collected==r.collected);
      if(trace)trace<<s.ticks<<','<<input.x<<','<<input.y<<','<<input.held<<','<<input.pressed<<','<<s.x<<','<<s.z<<','<<s.y<<','<<s.collected<<','<<unsigned(game.discoveryMask())<<','<<unsigned(game.openGateMask())<<','<<s.complete<<'\n';
    }
    if(budget>=1800){auto s=game.status();std::fprintf(stderr,"scene %u waypoint %u stalled %.4f %.4f h%.1f target %.1f %.1f collisions%u\n",scene,i,s.x,s.z,s.y,point.x,point.z,s.collisions);std::abort();}
    if(point.survey){Input action;action.pressed=Action;game.tick(action);replay.tick(action);if(trace){const auto s=game.status();trace<<s.ticks<<",0,0,0,1,"<<s.x<<','<<s.z<<','<<s.y<<','<<s.collected<<','<<unsigned(game.discoveryMask())<<','<<unsigned(game.openGateMask())<<','<<s.complete<<'\n';}}
    check(frameHash(game)==frameHash(replay));
    if(game.relayMask()!=lastRelayMask){lastRelayMask=game.relayMask();check(frameHash(game)==frameHash(game,Quality::Reference));picking(game);if(!directory.empty())capture(game,directory+"/mesa-"+std::to_string(scene)+"-relay-"+std::to_string(game.status().collected)+".ppm");}
    if(scene==2&&(game.relayMask()&3)==3)check(game.heightAt(16,21)==5&&game.openGateMask()==1);
    if(scene==3){if(game.relayMask()&1)check(game.heightAt(14,7)==4);if(game.relayMask()&2)check(game.heightAt(24,14)==5);if(game.relayMask()&4)check(game.heightAt(14,24)==5);}
  }
  check(game.status().complete&&game.status().collected==4&&game.status().collisions==0);
  check(game.discoveryMask()==(scene?3:0));
  const auto before=game.status();Input recovery;recovery.pressed=Alternate;game.tick(recovery);check(game.status().collected==4&&game.status().complete);check(game.traversable(game.status().x,game.status().z,int(game.status().y)));
  std::printf("scene=%u title=%s ticks=%u relays=4 archives=%u gates=%u collisions=%u complete=1 sizeof=%zu\n",scene,Isometric::sceneName(scene),before.ticks,unsigned(game.discoveryMask()),unsigned(game.openGateMask()),before.collisions,game.storageBytes());
}
// This second pilot supplies genuine key edges through the same InputRouter
// used by the Engine. It uses telemetry as a human may use the visible rover;
// no position, progress, geometry, checkpoint or completion state is writable.
void keyboard(unsigned scene,const std::string& directory){
  std::ofstream trace;
  if(!directory.empty()){trace.open(directory+"/mesa-"+std::to_string(scene)+"-keyboard.csv");trace<<std::setprecision(std::numeric_limits<float>::max_digits10)<<"tick,input_x,input_y,held,pressed,x,z,height,relays,archives,gates,complete\n";}
  const auto record=[&](const Input& input,const Isometric& current){
    if(trace){const auto s=current.status();trace<<s.ticks<<','<<input.x<<','<<input.y<<','<<input.held<<','<<input.pressed<<','<<s.x<<','<<s.z<<','<<s.y<<','<<s.collected<<','<<unsigned(current.discoveryMask())<<','<<unsigned(current.openGateMask())<<','<<s.complete<<'\n';}
  };
  Isometric game;game.reset(scene,103);InputRouter router;router.mode(Mode::Isometric);const auto path=fixture::route(scene);
  float lastX=game.status().x,lastZ=game.status().z;
  for(unsigned point=0;point<path.count;++point){const auto target=path.points[point];unsigned tick=0;
    while(++tick<3600){const auto s=game.status();float dx=target.x-s.x,dz=target.z-s.z;const float vx=(s.x-lastX)*60,vz=(s.z-lastZ)*60;lastX=s.x;lastZ=s.z;
      // Bounded proportional/velocity feedback chooses digital directions.
      // Opposing both keys is never used to manufacture an analog control.
      const float ex=dx-0.22f*vx,ez=dz-0.22f*vz;const float a=ex-ez,b=-ex-ez;
      const bool settle=std::sqrt(dx*dx+dz*dz)<.16f;
      router.key(Key::Right,!settle&&a>.12f);router.key(Key::Left,!settle&&a<-.12f);
      router.key(Key::Up,!settle&&b>.12f);router.key(Key::Down,!settle&&b<-.12f);router.key(Key::Brake,settle);
      const auto input=router.consume();game.tick(input);record(input,game);if(settle&&game.status().speed<.01f)break;
    }
    if(tick>=3600){auto s=game.status();std::fprintf(stderr,"KEY scene%u point%u stalled %.3f %.3f goal%.3f %.3f\n",scene,point,s.x,s.z,target.x,target.z);std::abort();}
    if(target.survey){router.key(Key::Action,true);const auto input=router.consume();game.tick(input);record(input,game);router.key(Key::Action,false);}
  }
  check(game.status().complete&&game.discoveryMask()==(scene?3:0));
  std::printf("keyboard_router_scene=%u ticks=%u complete=1 archives=%u collisions=%u\n",scene,game.status().ticks,unsigned(game.discoveryMask()),game.status().collisions);
}
void touch(unsigned scene,const std::string& directory){
  Isometric game;game.reset(scene,103);InputRouter router;router.mode(Mode::Isometric);
  router.expeditionActions(scene!=0);
  // New scenes reserve y16..27 for the shared objective hint. Picking remains
  // against the actual visible world; original scene0 retains its old bounds.
  const int worldTop=scene?28:16;
  std::ofstream trace;
  if(!directory.empty()){trace.open(directory+"/mesa-"+std::to_string(scene)+"-pointer.csv");check(bool(trace));trace<<std::setprecision(std::numeric_limits<float>::max_digits10)<<"event,down,x,y,valid,ticks,state_x,state_z,height,relays,archives,gates,complete\n";}
  const auto record=[&](const char* event,bool down=false,int x=0,int y=0){
    if(trace){const auto s=game.status();trace<<event<<','<<int(down)<<','<<x<<','<<y<<",1,"<<s.ticks<<','<<s.x<<','<<s.z<<','<<s.y<<','<<s.collected<<','<<unsigned(game.discoveryMask())<<','<<unsigned(game.openGateMask())<<','<<s.complete<<'\n';}
  };
  const auto pointer=[&](bool down,int x,int y){router.pointer(down,x,y);record("pointer",down,x,y);};
  const auto advance=[&](){game.tick(router.consume());record("tick");};
  const auto path=fixture::route(scene);unsigned taps=0;
  for(unsigned point=0;point<path.count;++point){const auto target=path.points[point];unsigned hops=0;
    while(!fixture::arrived(game.status(),target)&&++hops<150){
      const auto s=game.status();const float dx=target.x-s.x,dz=target.z-s.z;
      game.prepare(1,RenderSettings{});record("prepare");int sx=0,sy=0,cx=0,cz=0;bool visible=false;
      const float distance=std::sqrt(dx*dx+dz*dz);
      // A tall foreground column can hide a road cell. Select a farther visible
      // top on the same safe line instead of selecting invisible terrain.
      for(float reach=std::min(6.f,distance);reach>.25f&&!visible;reach-=.5f){
        cx=int(std::floor(s.x+dx/distance*reach));cz=int(std::floor(s.z+dz/distance*reach));
        const float goalX=cx+.5f,goalZ=cz+.5f;bool safe=true;int support=int(s.y);
        for(unsigned sample=1;sample<=64;++sample){const float u=float(sample)/64;const float x=s.x+(goalX-s.x)*u,z=s.z+(goalZ-s.z)*u;
          if(!game.traversable(x,z,support)){safe=false;break;}support=game.heightAt(int(x),int(z));}
        if(!safe)continue;
        int centerX=0,centerY=0;game.project(goalX,goalZ,game.heightAt(cx,cz),centerX,centerY);
        int pickX=0,pickZ=0;
        for(int y=centerY-5;y<=centerY+5&&!visible;++y)for(int x=centerX-10;x<=centerX+10;++x){
          // The ordinary dispatcher now selects visible markers as well as
          // terrain. Do not pilot through a tower glyph to the road behind it.
          if(y>=worldTop&&y<216&&game.pickTarget(x,y,pickX,pickZ)&&pickX==cx&&pickZ==cz){sx=x;sy=y;visible=true;break;}}
      }
      if(!visible){std::fprintf(stderr,"TOUCH scene%u point%u no safe visible target at %.2f %.2f goal %.2f %.2f\n",scene,point,s.x,s.z,target.x,target.z);std::abort();}
      pointer(true,sx,sy);pointer(false,sx,sy);advance();++taps;
      unsigned ticks=0;while(game.targetActive()&&++ticks<240)advance();
      if(ticks>=240||game.targetBlocked()){auto st=game.status();std::fprintf(stderr,"TOUCH scene%u point%u blocked next%d %d at%.2f %.2f\n",scene,point,cx,cz,st.x,st.z);std::abort();}
      // Arrival uses gentle deceleration after the persistent target clears.
      for(unsigned settle=0;settle<24;++settle)advance();
    }
    if(hops>=150){std::fprintf(stderr,"TOUCH scene%u point%u repeated hops\n",scene,point);std::abort();}
    if(target.survey){pointer(true,120,228);pointer(false,120,228);advance();}
  }
  check(game.status().complete&&game.discoveryMask()==(scene?3:0)&&game.status().collisions==0);
  std::printf("single_contact_router_scene=%u ticks=%u visible_top_taps=%u complete=1 archives=%u collisions=0\n",scene,game.status().ticks,taps,unsigned(game.discoveryMask()));
}
}
int main(int argc,char** argv){gates();for(unsigned s=0;s<Isometric::SceneCount;++s){route(s,argc>1?argv[1]:"");keyboard(s,argc>1?argv[1]:"");touch(s,argc>1?argv[1]:"");}std::printf("MESA EXPEDITIONS PASS checks=%llu\n",static_cast<unsigned long long>(checks));}
