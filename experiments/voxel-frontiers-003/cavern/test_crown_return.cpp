#include "session.hpp"
#include "fixtures.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
using namespace tangents;
namespace {
unsigned checks=0;
void check(bool value,const char* message){++checks;if(!value){std::fprintf(stderr,"FAIL %s\n",message);std::exit(1);}}
void keys(cavern::Session& s,const Input& i){s.key(Key::Left,i.x<0);s.key(Key::Right,i.x>0);s.key(Key::Up,i.y>0);s.key(Key::Down,i.y<0);s.key(Key::Action,(i.pressed&Action)!=0);}
}
int main(){
 cavern::Session session;cavern::fixtures::Pilot pilot;
 const auto walk=[&](float x,float z){pilot.route[pilot.count++]={cavern::fixtures::Kind::Walk,x,z};};
 walk(8.5f,5.5f);walk(8.5f,7.5f);pilot.route[pilot.count++]={cavern::fixtures::Kind::Ladder};
 walk(11.5f,8.5f);walk(11.5f,14.5f);walk(10.5f,20.5f);walk(11.5f,25.5f);walk(16.5f,25.5f);
 unsigned ticks=0;
 for(;ticks<9000&&pilot.current<pilot.count;++ticks){
  const auto in=pilot.next(session.game().status(),session.game().climbing());keys(session,in);session.advance(ticks%3==2?16666:16667);
  const auto& pose=session.game().pose();check(session.game().traversable(pose.x,pose.feet,pose.z,false),"ordinary approach stays outside occupied volume");
 }
 check(pilot.current==pilot.count&&session.game().restored()==0,"new balcony is reachable before any instrument restoration");
 for(unsigned t=0;t<160;++t){Input in;const float a=1.57079632679f-session.game().pose().heading;in.x=a>.02f?1:a<-.02f?-1:0;keys(session,in);session.advance(16667);}
 for(unsigned t=0;t<240;++t){Input in;in.y=1;keys(session,in);session.advance(16667);}
 check(session.game().pose().x<17.8f&&session.game().status().collisions>0,"unrestored pump shutter stops actual forward controls");
 check(session.game().material(18,5,25)==7&&session.game().restored()==0,"blocked route does not invent restoration progress");
 // The third route restores the real pump first and crosses this same gate.
 std::printf("{\"result\":\"PASS\",\"checks\":%u,\"approach_ticks\":%u,\"closed_shutter_ordinary_input\":true,\"physical\":\"NOT RUN\"}\n",checks,ticks);
}
