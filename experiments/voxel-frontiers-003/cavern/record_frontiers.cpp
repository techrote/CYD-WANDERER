// Native-only recorder. Every simulation change uses the production key router;
// snapshots, films and traces are actual C++ RGB565 output, never pose setters.
#include "session.hpp"
#include "fixtures.hpp"
#include "../common/engine.hpp"
#include "../sideworld/frontier_fixtures.hpp"
#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <memory>
#include <string>
using namespace tangents;
namespace {
using Frame=std::array<uint16_t,Width*Height>;
using Clock=std::chrono::steady_clock;
double micros(Clock::time_point a,Clock::time_point b){return std::chrono::duration<double,std::micro>(b-a).count();}
struct Phases{double prepare=0,rows=0;};
void keys(Engine& e,const Input& i){for(unsigned k=0;k<10;++k){const bool values[]={i.x<0,i.x>0,i.y>0,i.y<0,bool(i.pressed&Action),bool(i.pressed&Alternate),bool(i.held&Brake),bool(i.pressed&Recenter),i.throttle>0,i.throttle<0};e.key(Key(k),values[k]);}}
void keys(cavern::Session& e,const Input& i){for(unsigned k=0;k<10;++k){const bool values[]={i.x<0,i.x>0,i.y>0,i.y<0,bool(i.pressed&Action),bool(i.pressed&Alternate),bool(i.held&Brake),bool(i.pressed&Recenter),i.throttle>0,i.throttle<0};e.key(Key(k),values[k]);}}
Phases draw(Engine& e,Frame& f){const auto a=Clock::now();e.beginFrame(1);const auto b=Clock::now();for(int y=0;y<Height;++y)e.renderRow(y,0,Width,f.data()+y*Width);e.endFrame();return {micros(a,b),micros(b,Clock::now())};}
Phases draw(cavern::Session& e,Frame& f){const auto a=Clock::now();e.beginFrame(1);const auto b=Clock::now();for(int y=0;y<Height;++y)e.renderRow(y,0,Width,f.data()+y*Width);e.endFrame();return {micros(a,b),micros(b,Clock::now())};}
std::array<char,Width*Height*3> rgb(const Frame& f){std::array<char,Width*Height*3> bytes{};unsigned i=0;for(auto p:f){bytes[i++]=char(((p>>11)*255+15)/31);bytes[i++]=char((((p>>5)&63)*255+31)/63);bytes[i++]=char(((p&31)*255+15)/31);}return bytes;}
void still(const Frame& f,const std::filesystem::path& path){const auto bytes=rgb(f);std::ofstream s(path,std::ios::binary);s<<"P6\n320 240\n255\n";s.write(bytes.data(),bytes.size());}
}
int main(int argc,char**argv){
 if(argc<4){std::cerr<<"usage: record_frontiers sideworld|cavern 0|1|2 output-dir\n";return 2;}
 const bool cave=std::string(argv[1])=="cavern";const int variant=std::stoi(argv[2]);const bool alternate=variant!=0;const std::filesystem::path out=argv[3];std::filesystem::create_directories(out);
 auto e=std::make_unique<Engine>();cavern::Session c;sideworld::frontier_fixtures::Pilot sPilot;cavern::fixtures::Pilot cPilot;
 e->select(Mode::Sideworld,8,sideworld::frontier_fixtures::Seed);sPilot.reset(alternate);cPilot.reset(true,variant==1,variant==2);
 std::ofstream trace(out/"ordinary-keys.csv"),frames(out/"frames.jsonl"),phases(out/"frame-phases.csv"),ticks(out/"tick-phases.csv");phases<<"frame,tick,prepare_us,rows_us,travel_cells,dda_steps,max_ray_steps\n";ticks<<"tick,tick_us,travel_cells\n";trace<<"tick,x,y,throttle,held,pressed,player_x,player_y,player_z,collected,complete\n";Frame frame;unsigned tick=0,frameCount=0,shots=0,lastStep=0,pan=0,panSite=0,endingLook=0;bool bridgeView=false,basinView=false;
 const auto status=[&](){return cave?c.game().status():e->status();};
 for(;tick<20000;++tick){const auto before=status();Input in;
  if(cave&&!alternate&&cPilot.current+1==cPilot.count&&endingLook<120){
   // The last waypoint approaches camp facing its west wall. Ordinary turn/look
   // keys give the recorded conclusion a readable view of the actual camp and
   // copper doorway before the same final inspect action; no pose is assigned.
   ++endingLook;float angle=1.57079632679f-before.heading;while(angle>3.14159265f)angle-=6.2831853f;while(angle< -3.14159265f)angle+=6.2831853f;
   in.x=angle>.02f?1:angle<-.02f?-1:0;in.throttle=before.pitch>-.17f?-1:before.pitch<-.19f?1:0;in.held=Brake;
  }
  else if(cave&&!alternate&&(tick==0||pan)){if(!pan)pan=1;in.x=pan>18&&pan<248?1:0;in.throttle=pan<=18?-1:pan>=248?1:0;in.held=Brake;if(++pan>265)pan=0;}
  else if(cave)in=cPilot.next(before,c.game().climbing());else in=sPilot.next(before);
  const auto tickStart=Clock::now();
  if(cave){keys(c,in);c.advance(tick%3==2?16666:16667);}else{keys(*e,in);e->advance(tick%3==2?16666:16667);}
  const double tickCost=micros(tickStart,Clock::now());const auto state=status();const float dx=state.x-before.x,dy=state.y-before.y,dz=state.z-before.z,travel=std::sqrt(dx*dx+dy*dy+dz*dz);ticks<<tick<<','<<tickCost<<','<<travel<<'\n';trace<<tick<<','<<in.x<<','<<in.y<<','<<in.throttle<<','<<in.held<<','<<in.pressed<<','<<std::setprecision(9)<<state.x<<','<<state.y<<','<<state.z<<','<<state.collected<<','<<state.complete<<'\n';
  const unsigned step=cave?cPilot.current:sPilot.current;
  const bool bridge=!cave&&!bridgeView&&state.collected==state.total&&state.x>249&&state.x<251&&state.y>43&&state.y<45;
  const bool basin=!cave&&!basinView&&state.x>131&&state.x<133&&state.y>83&&state.y<85;
  const bool changed=step!=lastStep;const bool snapshot=changed||tick==0||(pan&&pan%38==0)||(endingLook&&endingLook<120&&endingLook%30==0)||bridge||basin;bridgeView|=bridge;basinView|=basin;
  Phases cost;if(tick%4==0||snapshot||state.complete)cost=cave?draw(c,frame):draw(*e,frame);
  if(snapshot)still(frame,out/("view-"+std::to_string(shots++)+".ppm"));
  if(tick%4==0||state.complete){phases<<frameCount<<','<<state.ticks<<','<<cost.prepare<<','<<cost.rows<<','<<travel<<','<<(cave?c.game().frameSteps():0)<<','<<unsigned(cave?c.game().maxRaySteps():0)<<'\n';const auto bytes=rgb(frame);std::cout.write(bytes.data(),bytes.size());uint32_t hash=2166136261u;for(auto p:frame){hash^=p;hash*=16777619u;}frames<<"{\"frame\":"<<frameCount++<<",\"tick\":"<<state.ticks<<",\"rgb565_hash\":"<<hash<<",\"x\":"<<state.x<<",\"y\":"<<state.y<<",\"z\":"<<state.z<<",\"complete\":"<<(state.complete?"true":"false")<<"}\n";}
  if(cave&&!alternate&&changed&&(step==5||step==13||step==18||step==22)&&panSite!=step){panSite=step;pan=1;}
  lastStep=step;if(state.complete)break;
 }
 const auto final=status();std::ofstream result(out/"journey.json");result<<"{\"status\":\""<<(final.complete?"PASS":"FAIL")<<"\",\"app\":\""<<(cave?"cavern":"sideworld")<<"\",\"variant\":"<<variant<<",\"ticks\":"<<final.ticks<<",\"frames\":"<<frameCount<<",\"capture_fps\":15,\"simulation_hz\":60,\"ordinary_look_pans\":"<<(cave&&!alternate?"true":"false")<<",\"ordinary_camp_observation_ticks\":"<<endingLook<<",\"collected\":"<<final.collected<<",\"complete\":"<<(final.complete?"true":"false")<<",\"physical_operations\":[],\"authority\":\"production key dispatcher and fixed 60Hz C++ simulation\"}\n";
 std::cerr<<(cave?"cavern":"sideworld")<<" complete="<<final.complete<<" ticks="<<final.ticks<<" frames="<<frameCount<<'\n';return final.complete?0:1;
}
