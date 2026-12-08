#include "cave.hpp"
#include "../../common/input.hpp"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
using namespace tangents;
using tangents::volumetric::Cave;
// Host-only recording. Replay actual binary key transitions; never change pose,
// geometry, progress, or ticks except through the real fixed-step controller.
int main(int argc,char** argv){
 if(argc!=3){std::fprintf(stderr,"usage: capture_cave keyboard.csv frames.jsonl\n");return 2;}
 std::ifstream inputs(argv[1]);std::ofstream frames(argv[2]);if(!inputs||!frames)return 2;
 Cave game;game.reset();InputRouter router;router.mode(Mode::Aviator);
 unsigned frame=0,ticks=0,lastFrameTick=0;uint16_t row[Width];unsigned char rgb[Width*3];
 auto emit=[&](){
  game.prepare(1);uint32_t hash=2166136261u;
  for(int y=0;y<Height;++y){game.renderRow(y,0,Width,row);
   for(int x=0;x<Width;++x){const uint16_t p=row[x];hash^=p;hash*=16777619u;
    rgb[3*x]=static_cast<unsigned char>(((p>>11)&31)*255/31);
    rgb[3*x+1]=static_cast<unsigned char>(((p>>5)&63)*255/63);
    rgb[3*x+2]=static_cast<unsigned char>((p&31)*255/31);}
   if(std::fwrite(rgb,1,sizeof(rgb),stdout)!=sizeof(rgb))return false;
  }
  frames<<"{\"frame\":"<<frame++<<",\"tick\":"<<ticks<<",\"rgb565_fnv32\":"<<hash
        <<",\"state_fnv32\":"<<game.stateHash()<<",\"dda_steps\":"<<game.frameSteps()
        <<",\"max_ray_steps\":"<<unsigned(game.maxRaySteps())<<"}\n";
  lastFrameTick=ticks;return true;
 };
 if(!emit())return 6;
 std::string line;std::getline(inputs,line);
 while(std::getline(inputs,line)){
  unsigned tick=0,held=0,pressed=0,relays=0,complete=0;
  float ix=0,iy=0,x=0,z=0,heading=0,pitch=0,speed=0;
  if(std::sscanf(line.c_str(),"%u,%f,%f,%u,%u,%f,%f,%f,%f,%f,%u,%u",
     &tick,&ix,&iy,&held,&pressed,&x,&z,&heading,&pitch,&speed,&relays,&complete)!=12)return 3;
  router.key(Key::Left,ix<0);router.key(Key::Right,ix>0);
  router.key(Key::Up,iy>0);router.key(Key::Down,iy<0);
  router.key(Key::Action,(held&Action)!=0);router.key(Key::Alternate,(held&Alternate)!=0);
  router.key(Key::Brake,(held&Brake)!=0);router.key(Key::Faster,false);router.key(Key::Slower,false);
  const Input input=router.consume();
  if(input.x!=ix||input.y!=iy||input.throttle!=0||input.held!=held||input.pressed!=pressed)return 4;
  game.tick(input);const auto state=game.status();++ticks;
  if(state.ticks!=tick||state.x!=x||state.z!=z||state.heading!=heading||
     state.pitch!=pitch||state.speed!=speed||state.collected!=relays||state.complete!=bool(complete)){
   std::fprintf(stderr,"actual cave key replay differs at tick%u\n",tick);return 5;
  }
  if(ticks%6==0&&!emit())return 6;
 }
 if(!game.status().complete||ticks==0||game.status().collisions!=0)return 7;
 if(lastFrameTick!=ticks&&!emit())return 6;
 std::fprintf(stderr,"{\"result\":\"PASS\",\"frames\":%u,\"ticks\":%u,\"sample_hz\":10,"
                     "\"beacons\":%u,\"complete\":true,\"collisions\":%u,\"mode_bytes\":%zu,"
                     "\"source\":\"actual-C++17-ordinary-InputRouter-keys\",\"physical_timing\":\"NOT RUN\"}\n",
              frame,ticks,game.status().collected,game.status().collisions,sizeof(Cave));
 return frames.good()?0:8;
}
