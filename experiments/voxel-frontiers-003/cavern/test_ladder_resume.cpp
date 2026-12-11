#include "session.hpp"
#include "fixtures.hpp"
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
using namespace tangents;
namespace {
unsigned checks=0,cases=0,lifecycleCases=0,brakeCases=0,ordinaryTicks=0;
static_assert(sizeof(cavern::Cavern)==25932,"resume intent must not grow persistent mode storage");
// The joined/strip frame adds one non-owning Projection pointer. It adds
// four bytes on the classic 32-bit ESP32, or eight plus eight alignment bytes
// on the 64-bit host. The persistent Cavern and 64-byte journal stay unchanged.
static_assert(sizeof(void*)==4||sizeof(void*)==8,"qualify any other pointer ABI explicitly");
constexpr size_t ExpectedSessionBytes=sizeof(void*)==4?26020:26032;
static_assert(sizeof(cavern::Session)==ExpectedSessionBytes,"unexpected growth beyond the explicit projection pointer/alignment budget");
void require(bool condition,const char* text){++checks;if(!condition){std::cerr<<"FAIL "<<text<<'\n';std::exit(1);}}
constexpr float Ladders[3][2]={{8.5f,7.5f},{25.5f,11.5f},{25.5f,23.5f}};
void advance(cavern::Session& session,unsigned count=1){for(unsigned i=0;i<count;++i){session.advance(16667);++ordinaryTicks;}}
void tap(cavern::Session& session,int x,int y){session.pointer(true,x,y);session.pointer(false,x,y);}
void inspect(cavern::Session& session){tap(session,120,228);advance(session);}
void capture(cavern::Session& session,const std::filesystem::path& path){
 const auto state=session.game().stateHash();std::array<uint16_t,Width> row;
 require(session.beginFrame(1),"suspended ladder frame opens");std::ofstream file(path,std::ios::binary);file<<"P6\n320 240\n255\n";
 for(int y=0;y<Height;++y){session.renderRow(y,0,Width,row.data());for(auto pixel:row){const char rgb[]={char(((pixel>>11)*255+15)/31),char((((pixel>>5)&63)*255+31)/63),char(((pixel&31)*255+15)/31)};file.write(rgb,3);}}
 session.endFrame();require(session.game().stateHash()==state,"resume cue renders without restarting suspended movement");
}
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
   require(session->game().suspendedClimbDirection()==direction,"bounded suspended state retains the actual interrupted direction");
   require(std::string(session->game().status().objective).find(direction>0?"RESUME UP":"RESUME DOWN")!=std::string::npos,"world objective explains the fresh direction-aware action");
   if(ladder==0&&above&&kind==Interruption::Menu&&!overrideDirection)capture(*session,output/(direction>0?"suspended-ascent.ppm":"suspended-descent.ppm"));
   const int expected=overrideDirection?-direction:direction;
   if(overrideDirection){const auto key=expected>0?Key::Up:Key::Down;session->key(key,true);session->key(Key::Action,true);advance(*session);session->key(Key::Action,false);session->key(key,false);}
   else inspect(*session);
   const float after=session->game().pose().feet;
   raw<<"{\"ladder\":"<<ladder<<",\"direction\":"<<direction<<",\"above_midpoint\":"<<(above?"true":"false")<<",\"interruption\":\""<<name(kind)<<"\",\"explicit_override\":"<<(overrideDirection?"true":"false")<<",\"before\":"<<before<<",\"after\":"<<after<<",\"expected_direction\":"<<expected<<"}\n";raw.flush();
   if((after-before)*expected<=0)std::cerr<<"ladder="<<ladder<<" original="<<direction<<" above="<<above<<" interruption="<<name(kind)<<" override="<<overrideDirection<<" before="<<before<<" after="<<after<<'\n';
   require((after-before)*expected>0,"fresh neutral INSPECT resumes remembered direction, while explicit W/S can override");
   require(session->game().climbing(),"fresh action, rather than focus return, resumes active climbing");
   finish(*session,expected);require(session->game().suspendedClimbDirection()==0,"terminal arrival clears suspended intent");const float endpoint=session->game().pose().feet;inspect(*session);
   require((session->game().pose().feet-endpoint)*(-expected)>0,"terminal arrival clears intent and the next neutral action chooses the other floor");
   finish(*session,-expected);++cases;
  }
}
void lifecycle(const std::filesystem::path& output){
 std::ofstream raw(output/"ladder-lifecycle.jsonl");
 for(unsigned ladder=0;ladder<3;++ladder)for(int direction:{1,-1})for(bool above:{true,false})for(unsigned action=0;action<3;++action){
  auto session=std::make_unique<cavern::Session>();atMidpoint(*session,ladder,direction,above);
  interrupt(*session,action==0?Interruption::Invalid:action==1?Interruption::Menu:Interruption::Focus);
  uint8_t saved[64],bad[64],again[64];require(session->save(saved,64),"suspended ladder can export the existing checkpoint journal");
  std::memcpy(bad,saved,64);bad[0]^=1;const auto before=session->game().stateHash();
  require(!session->load(bad,64)&&session->game().stateHash()==before&&session->game().suspendedClimbDirection()==direction,"rejected import preserves suspended authority atomically");
  if(action==0){tap(*session,290,8);tap(*session,160,78);tap(*session,160,46);}
  else if(action==1){
   tap(*session,290,8);tap(*session,160,110);require(session->game().suspendedClimbDirection()==direction,"unconfirmed native restart retains suspended direction");tap(*session,160,110);
  }else require(session->load(saved,64),"valid ordinary journal import resumes at a checkpoint");
  require(!session->game().climbing()&&session->game().suspendedClimbDirection()==0,"recovery, confirmed reset and import clear temporary ladder intent");
  const auto pose=session->game().pose();require((pose.feet==1||pose.feet==5)&&session->game().traversable(pose.x,pose.feet,pose.z),"lifecycle recovery selects a physically supported endpoint");
  advance(*session,20);require(session->game().pose().feet==pose.feet&&!session->game().climbing(),"cleared intent cannot restart on subsequent ordinary ticks");
  if(action!=1){session->save(again,64);require(!std::memcmp(saved,again,64),"recovery and import retain complete progress bytes without serializing mid-ladder intent");}
  raw<<"{\"ladder\":"<<ladder<<",\"direction\":"<<direction<<",\"above_midpoint\":"<<(above?"true":"false")<<",\"action\":\""<<(action==0?"menu checkpoint":action==1?"confirmed native restart":"journal import")<<"\",\"result\":\"PASS\"}\n";++lifecycleCases;
 }
}
void brakeMatrix(const std::filesystem::path& output){
 std::ofstream raw(output/"ladder-stop-cases.jsonl");raw<<std::setprecision(9);
 for(unsigned ladder=0;ladder<3;++ladder)for(int direction:{1,-1})for(bool above:{true,false})
  for(bool footer:{true,false})for(bool suspended:{false,true})for(bool overlapAction:{false,true}){
   auto session=std::make_unique<cavern::Session>();atMidpoint(*session,ladder,direction,above);
   if(suspended)interrupt(*session,Interruption::Menu);
   const auto stopped=session->game().pose();const float before=stopped.feet;const auto opposite=direction>0?Key::Down:Key::Up;
   if(footer)session->pointer(true,200,228);else session->key(Key::Brake,true);
   if(overlapAction){session->key(opposite,true);session->key(Key::Action,true);}
   advance(*session,20);const float after=session->game().pose().feet;
   raw<<"{\"ladder\":"<<ladder<<",\"direction\":"<<direction<<",\"above_midpoint\":"<<(above?"true":"false")<<",\"input\":\""<<(footer?"STOP footer":"keyboard Brake")<<"\",\"already_suspended\":"<<(suspended?"true":"false")<<",\"overlapping_action\":"<<(overlapAction?"true":"false")<<",\"before\":"<<before<<",\"after\":"<<after<<"}\n";raw.flush();
   require(after==before&&!session->game().climbing(),"STOP and Brake suspend active ladder movement immediately");
   require(session->game().suspendedClimbDirection()==direction,"STOP takes precedence over overlapping INSPECT without reversing remembered intent");
   if(footer)session->pointer(false,200,228);else session->key(Key::Brake,false);
   advance(*session,20);
   require(session->game().pose().feet==before&&!session->game().climbing(),"release and a stale overlapping INSPECT cannot restart suspended movement");
   require(session->game().pose().x==stopped.x&&session->game().pose().z==stopped.z&&session->game().pose().speed==0,"pending ladder intent prevents stale travel input from sliding the body away");
   if(overlapAction){session->key(Key::Action,false);session->key(opposite,false);advance(*session,2);}
   const auto observation=session->game().pose();session->key(Key::Left,true);session->key(Key::Faster,true);advance(*session,6);session->key(Key::Left,false);session->key(Key::Faster,false);
   require(session->game().pose().heading!=observation.heading&&session->game().pose().pitch!=observation.pitch&&session->game().pose().feet==before,"yaw and pitch remain available for stationary ladder observation");
   const int wanted=overlapAction?-direction:direction;
   if(overlapAction){session->key(opposite,true);session->key(Key::Action,true);advance(*session);session->key(Key::Action,false);session->key(opposite,false);}
   else inspect(*session);
   require((session->game().pose().feet-before)*wanted>0,"fresh INSPECT resumes remembered intent and fresh explicit direction may override");
   finish(*session,wanted);++brakeCases;
  }
 // STOP also wins when a new climb would otherwise start from a resting floor.
 for(unsigned ladder=0;ladder<3;++ladder)for(bool footer:{true,false}){
  auto session=std::make_unique<cavern::Session>();approach(*session,ladder);
  if(footer)session->pointer(true,200,228);else session->key(Key::Brake,true);
  session->key(Key::Up,true);session->key(Key::Action,true);advance(*session);
  require(session->game().pose().feet==1&&!session->game().climbing()&&session->game().suspendedClimbDirection()==0,"same-tick INSPECT plus STOP cannot start a new ladder");
  if(footer)session->pointer(false,200,228);else session->key(Key::Brake,false);
  advance(*session,4);require(session->game().pose().feet==1&&!session->game().climbing(),"stale INSPECT remains consumed after a floor STOP");
  session->key(Key::Action,false);session->key(Key::Up,false);advance(*session,2);inspect(*session);
  require(session->game().climbing(),"fresh ordinary INSPECT can start after releasing floor STOP");finish(*session,1);++brakeCases;
 }
}
}
int main(int argc,char** argv){const std::filesystem::path output=argc>1?argv[1]:"/tmp/cave-ladder-resume";std::filesystem::create_directories(output);brakeMatrix(output);matrix(output);lifecycle(output);
 std::ofstream report(output/"ladder-resume.json");report<<"{\"result\":\"PASS\",\"ordinary_input_cases\":"<<cases<<",\"lifecycle_cases\":"<<lifecycleCases<<",\"stop_cases\":"<<brakeCases<<",\"checks\":"<<checks<<",\"ordinary_ticks\":"<<ordinaryTicks<<",\"mode_bytes\":"<<sizeof(cavern::Cavern)<<",\"session_bytes\":"<<sizeof(cavern::Session)<<",\"physical_operations\":[],\"physical_acceptance\":\"NOT RUN\"}\n";
 std::cout<<"PASS ladder interruption cases="<<cases<<" lifecycle="<<lifecycleCases<<" stop="<<brakeCases<<" checks="<<checks<<" ticks="<<ordinaryTicks<<" mode="<<sizeof(cavern::Cavern)<<" session="<<sizeof(cavern::Session)<<'\n';
}
