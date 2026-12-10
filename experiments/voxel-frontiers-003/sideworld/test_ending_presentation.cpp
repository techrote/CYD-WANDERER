#include "frontier_fixtures.hpp"
#include "../common/engine.hpp"
#include "../common/overlay.hpp"
#include <array>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
using namespace tangents;
namespace {
unsigned checks=0,ordinaryTicks=0;
using Frame=std::array<uint16_t,Width*Height>;
constexpr uint16_t Panel=rgb565(7,17,28),Ink=rgb565(220,241,238);
void require(bool value,const char* label){++checks;if(!value){std::cerr<<"FAIL "<<label<<'\n';std::exit(1);}}
void keys(Engine& e,const Input& i){e.key(Key::Left,i.x<0);e.key(Key::Right,i.x>0);e.key(Key::Up,i.y>0);e.key(Key::Down,i.y<0);e.key(Key::Action,(i.pressed&Action)!=0);}
void advance(Engine& e){e.advance(e.status().ticks%3==2?16666:16667);++ordinaryTicks;}
void deliver(Engine& e,const Input& i){keys(e,i);advance(e);}
Frame frame(Engine& e,const std::filesystem::path& path){
 Frame result;const auto before=e.status();require(e.beginFrame(1),"ordinary ending frame opens");
 for(int y=0;y<Height;++y)e.renderRow(y,0,Width,result.data()+y*Width);
 e.endFrame();
 require(e.status().ticks==before.ticks&&e.status().x==before.x&&e.status().y==before.y,"ending rendering cannot change authoritative travel");
 std::ofstream file(path,std::ios::binary);file<<"P6\n320 240\n255\n";for(auto pixel:result){const char rgb[]={char(((pixel>>11)*255+15)/31),char((((pixel>>5)&63)*255+31)/63),char(((pixel&31)*255+15)/31)};file.write(rgb,3);}return result;
}
bool hasPanel(const Frame& image){for(int x=38;x<282;++x)if(image[83*Width+x]!=Panel)return false;return true;}
void continuationCue(const Frame& image){
 std::array<uint16_t,Width> expected;
 for(int y=113;y<120;++y){expected.fill(Panel);overlay::text(y,0,Width,expected.data(),50,113,"MOVE TO CONTINUE EXPLORING",Ink);
  for(int x=38;x<282;++x)require(image[y*Width+x]==expected[x],"camp panel contains the exact ordinary continuation caption");}
}
void run(bool lower,const std::filesystem::path& output){
 auto engine=std::make_unique<Engine>();auto& e=*engine;e.select(Mode::Sideworld,8,sideworld::frontier_fixtures::Seed);
 sideworld::frontier_fixtures::Pilot pilot;pilot.reset(lower);unsigned ticks=0;
 while(!e.status().complete&&ticks++<18000)deliver(e,pilot.next(e.status()));
 require(e.status().complete&&ticks==(lower?9673u:8565u),"ordinary original route retains its exact ending tick");
 const std::string name=lower?"lower":"upper";const auto first=frame(e,output/(name+"-camp.ppm"));
 require(hasPanel(first),"ending is visibly announced at the actual camp");uint8_t saved[64],again[64];e.exportProgress(saved,64);
 for(unsigned n=0;n<200;++n){Input i;i.x=1;deliver(e,i);}for(unsigned n=0;n<20;++n)deliver(e,{});
 const auto away=frame(e,output/(name+"-away.ppm"));
 require(e.status().x>30&&!hasPanel(away),"walking away from camp removes the completed-stage panel from the landscape");
 require(std::string(e.status().objective)=="EXPEDITION COMPLETE - FREE EXPLORATION","away objective reports historical completion without claiming current camp position");
 e.exportProgress(again,64);require(!std::memcmp(saved,again,64),"walking after the ending retains every saved campaign and mechanism byte");
 for(unsigned n=0;n<400&&e.status().x>8.5f;++n){Input i;i.x=-1;deliver(e,i);}for(unsigned n=0;n<20;++n)deliver(e,{});
 const auto returned=frame(e,output/(name+"-return.ppm"));require(e.status().x<12&&hasPanel(returned),"ordinary return to camp re-shows the ending announcement");
 require(std::string(e.status().objective).find("CAMP REACHED")!=std::string::npos,"current camp objective is truthful on return");continuationCue(first);continuationCue(returned);
 e.pointer(true,280,228);for(unsigned n=0;n<200;++n)advance(e);e.pointer(false,280,228);for(unsigned n=0;n<20;++n)advance(e);
 require(!hasPanel(frame(e,output/(name+"-pointer-away.ppm"))),"single-contact footer departure also clears the ending panel");
 e.pointer(true,40,228);for(unsigned n=0;n<400&&e.status().x>8.5f;++n)advance(e);e.pointer(false,40,228);for(unsigned n=0;n<20;++n)advance(e);
 require(hasPanel(frame(e,output/(name+"-pointer-return.ppm"))),"single-contact footer return restores the camp announcement");
 e.exportProgress(again,64);require(!std::memcmp(saved,again,64)&&e.status().complete,"panel visibility never erases completion or changes the journal");
 // The route card ignores only its own stop-at-completion condition. Every
 // production acquisition event and world flag remains ordinary and unchanged.
 pilot.reset();unsigned continued=0;
 while(pilot.current<3&&continued++<4000){auto cue=e.status();cue.complete=false;deliver(e,pilot.next(cue));}
 require(pilot.current==3,"completed player can still reach the real high valve");
 require(std::string(e.status().objective)=="ACTION: DIVERT FLOW TO THE EAST","post-ending valve guidance describes the current reversible mechanism");
 require(!hasPanel(frame(e,output/(name+"-valve.ppm"))),"mechanism inspection away from camp has no ending-panel occlusion");
 std::cout<<"ending presentation "<<name<<" PASS original_ticks="<<ticks<<'\n';
}
}
int main(int argc,char** argv){const std::filesystem::path out=argc>1?argv[1]:"/tmp/tideworks-ending";std::filesystem::create_directories(out);run(false,out);run(true,out);
 std::ofstream(out/"ending-presentation.json")<<"{\"result\":\"PASS\",\"checks\":"<<checks<<",\"ordinary_ticks\":"<<ordinaryTicks<<",\"routes\":2,\"input\":\"production Engine keyboard and single-contact footer\",\"physical_operations\":[]}\n";
 std::cout<<"PASS "<<checks<<" ending-presentation checks, "<<ordinaryTicks<<" ordinary ticks\n";
}
