#include "../common/engine.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <vector>
using namespace tangents;
namespace fs=std::filesystem;
using Clock=std::chrono::steady_clock;
double micros(Clock::time_point a,Clock::time_point b){return std::chrono::duration<double,std::micro>(b-a).count();}
double quantile(std::vector<double> a,double q){std::sort(a.begin(),a.end());return a[std::min(a.size()-1,size_t(q*a.size()))];}
uint32_t raster(Engine& e,std::ofstream* ppm=nullptr){
 uint16_t row[320];uint32_t hash=2166136261u;
 for(int y=0;y<240;++y){e.renderRow(y,0,320,row);for(const auto p:row){hash=(hash^uint8_t(p))*16777619u;hash=(hash^uint8_t(p>>8))*16777619u;if(ppm){const char rgb[3]={char(((p>>11)*255+15)/31),char((((p>>5)&63)*255+31)/63),char(((p&31)*255+15)/31)};ppm->write(rgb,3);}}}return hash;
}
int main(int argc,char** argv){
 const fs::path out=argc>1?argv[1]:"build/native/lab";fs::create_directories(out);
 auto game=std::make_unique<Engine>();std::ofstream report(out/"benchmark.json");report<<"{\"scope\":\"host C++ computation; no LCD transfer; no physical FPS claim\",\"samples_per_case\":80,\"cases\":[\n";bool first=true;
 for(unsigned mode=0;mode<3;++mode){game->select(Mode(mode),0,0x12345678u);const unsigned scenes=game->sceneCount();for(unsigned scene=0;scene<scenes;++scene){
  for(unsigned quality=0;quality<3;++quality){game->select(Mode(mode),uint8_t(scene),0x12345678u);game->quality(Quality(quality));
   std::vector<double> preparation,rows,total;uint32_t hash=0;
   for(int frame=0;frame<88;++frame){
    Input input;if(frame>16){input.x=.22f;if(mode==0)input.y=.1f;}
    for(int tick=0;tick<2;++tick)game->step(input);
    const auto a=Clock::now();game->beginFrame(.5f);const auto b=Clock::now();hash=raster(*game);const auto c=Clock::now();game->endFrame();
    if(frame>=8){preparation.push_back(micros(a,b));rows.push_back(micros(b,c));total.push_back(micros(a,c));}
   }
   const auto w=game->counters();if(!first)report<<",\n";first=false;
   report<<"{\"mode\":"<<mode<<",\"scene\":"<<scene<<",\"seed\":305419896,\"quality\":"<<quality<<",\"arena_bytes\":"<<game->arenaBytes()<<",\"prepare_p50_us\":"<<quantile(preparation,.5)<<",\"rows_p50_us\":"<<quantile(rows,.5)<<",\"total_p50_us\":"<<quantile(total,.5)<<",\"total_p95_us\":"<<quantile(total,.95)<<",\"total_p99_us\":"<<quantile(total,.99)<<",\"samples\":"<<w.terrainSamples<<",\"faces\":"<<w.faces<<",\"hash\":"<<hash<<"}";
  }
  game->select(Mode(mode),uint8_t(scene),0x12345678u);game->quality(Quality::Balanced);game->beginFrame(1);
  const std::string name="mode"+std::to_string(mode)+"-scene"+std::to_string(scene);std::ofstream frame(out/(name+".ppm"),std::ios::binary);frame<<"P6\n320 240\n255\n";const auto hash=raster(*game,&frame);game->endFrame();std::cout<<name<<" opening hash="<<hash<<" storage="<<game->arenaBytes()<<'\n';
 }}report<<"\n]}\n";
 std::cout<<"Native comparative lab completed. Engine storage="<<sizeof(Engine)<<" bytes.\n";
}
