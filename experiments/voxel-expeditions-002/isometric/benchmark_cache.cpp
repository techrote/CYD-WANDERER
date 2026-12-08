#include "isometric.hpp"
#include "expedition_fixture.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
using namespace tangents;
using tangents::isometric::Isometric;
namespace fixture=tangents::isometric::fixture;
int main(int argc,char** argv){
 const unsigned samples=argc>1?unsigned(std::strtoul(argv[1],nullptr,10)):32;
 std::puts("scene,pose,frame,prepare_us,raster_us,hash,storage");
 Isometric game;uint16_t row[Width];RenderSettings settings;
 for(unsigned scene=0;scene<4;++scene){game.reset(scene,103);const auto route=fixture::route(scene);
  for(unsigned pose=0;pose<3;++pose){
   if(pose)for(unsigned point=(pose-1)*route.count/3;point<pose*route.count/3;++point){unsigned guard=0;while(!fixture::arrived(game.status(),route.points[point])&&++guard<2000)game.tick(fixture::steer(game.status(),route.points[point]));if(guard>=2000)return 2;if(route.points[point].survey){Input i;i.pressed=Action;game.tick(i);}}
   for(unsigned f=0;f<samples+8;++f){
    const auto a=std::chrono::steady_clock::now();game.prepare(.5f,settings);const auto b=std::chrono::steady_clock::now();
    for(int y=0;y<Height;++y)game.renderRow(y,0,Width,row);
    const auto c=std::chrono::steady_clock::now();uint32_t hash=2166136261u;
    // Full image hashing is outside the timed preparation and row calls.
    for(int y=0;y<Height;++y){game.renderRow(y,0,Width,row);for(auto p:row){hash^=p;hash*=16777619u;}}
    if(f>=8)std::printf("%u,%u,%u,%.6f,%.6f,%u,%zu\n",scene,pose,f-8,std::chrono::duration<double,std::micro>(b-a).count(),std::chrono::duration<double,std::micro>(c-b).count(),hash,game.storageBytes());
   }
  }
 }
}
