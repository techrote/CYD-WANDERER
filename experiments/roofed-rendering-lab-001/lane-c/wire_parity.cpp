#include "../shared/workloads.hpp"
#include <array>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iostream>

using namespace rooflab;
using Clock=std::chrono::steady_clock;
static uint16_t swap565(uint16_t value){return uint16_t((value<<8)|(value>>8));}

int main(int argc,char** argv){try{
 bool smoke=false,negative=false;
 std::string csvPath;
 for(int i=1;i<argc;++i){const std::string a=argv[i];
  if(a=="--smoke")smoke=true;
  else if(a=="--negative-double-swap")negative=true;
  else if(a=="--csv"&&i+1<argc)csvPath=argv[++i];
  else throw std::runtime_error("unknown option");
 }
 std::ofstream csv;
 if(!csvPath.empty()){csv.open(csvPath);require(csv.good(),"CSV unavailable");csv<<"case,hud,geometry,range,state,scene,save,native_hash,wire_hash,samples\n";}
 std::array<uint16_t,320> native{},wire{};
 uint64_t pixels=0,frames=0,invalidGuards=0;
 for(const auto& test:cases(smoke)){
  Session s;configure(s,test);
  const auto state=s.game().stateHash();const auto scene=sceneHash(s.game()),save=saveHash(s.game());
  Cavern::Projection f;
  require(s.beginBandedFrame(f,test.alpha,nullptr,nullptr,false,nullptr,true,true,4,Cavern::SurfaceReworked,-1,Cavern::Raster::Native),"frame rejected");
  require(f.width_==320&&f.height_==240&&f.repeat_==1,"not native");
  uint64_t nh=14695981039346656037ull,wh=nh;
  for(unsigned top=0;top<240;top+=8){
   require(s.projectDisplayRowsThrough(int(top+8)),"projection failed");
   if(top){
    wire.fill(0x1234);s.renderWireRow(int(top-1),0,320,wire.data());
    for(auto value:wire)require(value==0x1234,"retired strip was modified");++invalidGuards;
   }
   for(unsigned y=top;y<top+8;++y){
    s.renderRow(int(y),0,320,native.data());s.renderWireRow(int(y),0,320,wire.data());
    if(negative&&frames==0&&y==0)for(auto& value:wire)value=swap565(value);
    for(unsigned x=0;x<320;++x)require(wire[x]==swap565(native[x]),"wire bytes differ from reference native RGB565");
    fnv(nh,native.data(),640);fnv(wh,wire.data(),640);pixels+=320;
    // Odd/clipped spans exercise the nonduplicating palette branch and HUD.
    if(y%31==0){
     std::array<uint16_t,19> clipped{};s.renderWireRow(int(y),7,int(clipped.size()),clipped.data());
     for(unsigned x=0;x<clipped.size();++x)require(clipped[x]==wire[x+7],"clipped wire span mismatch");
    }
   }
  }
  require(s.projectionComplete()&&s.game().edgeRays()==0,"frame freshness failed");
  s.endFrame();wire.fill(0x1234);s.renderWireRow(0,0,320,wire.data());
  for(auto value:wire)require(value==0x1234,"ended frame was modified");++invalidGuards;
  require(state==s.game().stateHash()&&scene==sceneHash(s.game())&&save==saveHash(s.game()),"render mutated state/scene/save");
  if(csv)csv<<test.name<<','<<test.hud<<','<<test.geometry<<','<<test.range<<','<<state<<','<<scene<<','<<save<<','<<nh<<','<<wh<<",76800\n";
  ++frames;
 }
 // Menu dimming, portrait panels and all alternate presentations use explicit
 // native composition + one swap. They are parity guards, not native timings.
 for(auto raster:{Cavern::Raster::Full,Cavern::Raster::Half,Cavern::Raster::PortraitNative,Cavern::Raster::Portrait})
 for(bool paused:{false,true}){
  Session s;s.portrait(Cavern::portraitRaster(raster));if(paused)s.pause(true);
  Cavern::Projection f;require(s.beginBandedFrame(f,1,nullptr,nullptr,false,nullptr,true,true,4,Cavern::SurfaceReworked,-1,raster),"presentation frame rejected");
  for(unsigned top=0;top<240;top+=8){
   require(s.projectDisplayRowsThrough(top+8),"alternate projection failed");
   for(unsigned y=top;y<top+8;++y){s.renderRow(y,0,320,native.data());s.renderWireRow(y,0,320,wire.data());
    for(unsigned x=0;x<320;++x)require(wire[x]==swap565(native[x]),"HUD/menu/portrait wire mismatch");pixels+=320;}
  }
  s.endFrame();++frames;
 }
 std::cout<<"{\"result\":\"PASS\",\"frames\":"<<frames<<",\"wire_pixels_compared\":"<<pixels<<",\"retired_and_ended_strip_guards\":"<<invalidGuards<<",\"sizeof_session\":"<<sizeof(Session)<<",\"native_hud_and_menu_parity\":true,\"negative_control_requested\":"<<(negative?"true":"false")<<",\"physical_run\":false}\n";
 return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 2;}}
