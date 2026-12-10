#include "session.hpp"
#include "fixtures.hpp"
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
using namespace tangents;
namespace {
unsigned checks=0,cases=0,ordinaryTicks=0;
void require(bool condition,const char* text){++checks;if(!condition){std::cerr<<"FAIL "<<text<<'\n';std::exit(1);}}
constexpr float Ladders[3][2]={{8.5f,7.5f},{25.5f,11.5f},{25.5f,23.5f}};
void advance(cavern::Session& session,unsigned count=1){for(unsigned i=0;i<count;++i){session.advance(16667);++ordinaryTicks;}}
void tap(cavern::Session& session,int x,int y){session.pointer(true,x,y);session.pointer(false,x,y);}
void inspect(cavern::Session& session){tap(session,120,228);advance(session);}
struct Pointer {
 bool down=false;int x=160,y=120;
 void release(cavern::Session& session){if(down)session.pointer(false,x,y);down=false;}
 void apply(cavern::Session& session,const Input& input){
  if(input.pressed&Action){release(session);tap(session,120,228);return;}
  if(!down){session.pointer(true,160,120);down=true;}
  x=160+int(input.x*64);y=120-int(input.y*56);session.pointer(true,x,y);
 }
};
void approach(cavern::Session& session,unsigned ladder){
 cavern::fixtures::Pilot pilot;pilot.reset(true,ladder==1);Pointer pointer;unsigned ticks=0;
 for(;ticks<14000;++ticks){
  const auto pose=session.game().pose();
  if(pilot.current<pilot.count&&pilot.route[pilot.current].kind==cavern::fixtures::Kind::Ladder&&
     pose.feet==1&&std::hypot(pose.x-Ladders[ladder][0],pose.z-Ladders[ladder][1])<.3f)break;
  pointer.apply(session,pilot.next(session.game().status(),session.game().climbing()));advance(session);
 }
 pointer.release(session);advance(session,2);
 require(ticks<14000,"ordinary single-contact route reaches the selected lower ladder");
 require(session.game().traversable(session.game().pose().x,session.game().pose().feet,session.game().pose().z,false),"approach ends in real free volume");
}
void finish(cavern::Session& session,int direction){
 unsigned ticks=0;while(session.game().climbing()&&ticks++<200)advance(session);
 require(!session.game().climbing()&&session.game().pose().feet==(direction>0?5.f:1.f),"resumed transition reaches its intended physical endpoint");
}
enum class Interruption {Menu,Focus,Invalid};
const char* name(Interruption kind){return kind==Interruption::Menu?"menu":kind==Interruption::Focus?"focus":"invalid-contact";}
void interrupt(cavern::Session& session,Interruption kind){
 const float feet=session.game().pose().feet;
 if(kind==Interruption::Menu){tap(session,290,8);require(session.paused(),"ordinary MENU contact pauses climbing");}
 else if(kind==Interruption::Focus){session.focusLost();session.focusLost();require(session.paused(),"focus cancellation pauses and is idempotent");}
 else session.pointer(true,120,228,false);
 require(!session.game().climbing()&&session.game().pose().speed==0,"cancellation stops active motion");
 advance(session,20);require(session.game().pose().feet==feet,"cancelled vertical motion cannot continue while waiting");
 if(kind==Interruption::Invalid){
  session.pointer(true,120,228);advance(session,6);require(session.game().pose().feet==feet&&!session.game().climbing(),"held contact after invalid acquisition cannot resume a ladder");
  session.pointer(false,120,228);advance(session,2);require(session.game().pose().feet==feet,"valid release alone cannot resume a cancelled ladder");
 }else{tap(session,160,46);require(!session.paused(),"fresh ordinary RESUME contact closes the pause menu");}
 advance(session,20);require(session.game().pose().feet==feet&&!session.game().climbing(),"returning focus or resuming the menu never restarts stale climbing");
}
void atMidpoint(cavern::Session& session,unsigned ladder,int direction,bool above){
 approach(session,ladder);
 if(direction<0){inspect(session);finish(session,1);}
 inspect(session);require(session.game().climbing(),"fresh INSPECT starts the selected ordinary transition");
 const float wanted=above?3.7f:2.3f;unsigned ticks=0;
 while((direction>0?session.game().pose().feet<wanted:session.game().pose().feet>wanted)&&ticks++<200)advance(session);
 require(session.game().climbing()&&ticks<200,"ordinary climbing reaches either side of the midpoint");
}
void matrix(const std::filesystem::path& output){
 std::ofstream raw(output/"ladder-cases.jsonl");raw<<std::setprecision(9);
 for(unsigned ladder=0;ladder<3;++ladder)for(int direction:{1,-1})for(bool above:{true,false})
  for(auto kind:{Interruption::Menu,Interruption::Focus,Interruption::Invalid})for(bool overrideDirection:{false,true}){
   auto session=std::make_unique<cavern::Session>();atMidpoint(*session,ladder,direction,above);
   interrupt(*session,kind);const float before=session->game().pose().feet;
   const int expected=overrideDirection?-direction:direction;
   if(overrideDirection){const auto key=expected>0?Key::Up:Key::Down;session->key(key,true);session->key(Key::Action,true);advance(*session);session->key(Key::Action,false);session->key(key,false);}
   else inspect(*session);
   const float after=session->game().pose().feet;
   raw<<"{\"ladder\":"<<ladder<<",\"direction\":"<<direction<<",\"above_midpoint\":"<<(above?"true":"false")<<",\"interruption\":\""<<name(kind)<<"\",\"explicit_override\":"<<(overrideDirection?"true":"false")<<",\"before\":"<<before<<",\"after\":"<<after<<",\"expected_direction\":"<<expected<<"}\n";raw.flush();
   if((after-before)*expected<=0)std::cerr<<"ladder="<<ladder<<" original="<<direction<<" above="<<above<<" interruption="<<name(kind)<<" override="<<overrideDirection<<" before="<<before<<" after="<<after<<'\n';
   require((after-before)*expected>0,"fresh neutral INSPECT resumes remembered direction, while explicit W/S can override");
   require(session->game().climbing(),"fresh action, rather than focus return, resumes active climbing");
   finish(*session,expected);const float endpoint=session->game().pose().feet;inspect(*session);
   require((session->game().pose().feet-endpoint)*(-expected)>0,"terminal arrival clears intent and the next neutral action chooses the other floor");
   finish(*session,-expected);++cases;
  }
}
}
int main(int argc,char** argv){const std::filesystem::path output=argc>1?argv[1]:"/tmp/cave-ladder-resume";std::filesystem::create_directories(output);matrix(output);
 std::ofstream report(output/"ladder-resume.json");report<<"{\"result\":\"PASS\",\"ordinary_input_cases\":"<<cases<<",\"checks\":"<<checks<<",\"ordinary_ticks\":"<<ordinaryTicks<<",\"mode_bytes\":"<<sizeof(cavern::Cavern)<<",\"session_bytes\":"<<sizeof(cavern::Session)<<",\"physical_operations\":[],\"physical_acceptance\":\"NOT RUN\"}\n";
 std::cout<<"PASS ladder interruption cases="<<cases<<" checks="<<checks<<" ticks="<<ordinaryTicks<<" mode="<<sizeof(cavern::Cavern)<<" session="<<sizeof(cavern::Session)<<'\n';
}
