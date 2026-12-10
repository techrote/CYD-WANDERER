#include "isometric.hpp"
#include "../common/input.hpp"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <limits>
#include <string>
using namespace tangents;
using tangents::isometric::Isometric;
// Host-only: consume a trace generated through actual InputRouter key edges,
// replay those key edges, verify every state, and stream actual RGB565-derived
// RGB24 frames. ffmpeg/host buffers never become on-device game allocations.
int main(int argc,char** argv) {
 if(argc!=4){std::fprintf(stderr,"usage: capture_expedition scene keyboard.csv frames.jsonl\n");return 2;}
 const unsigned scene=unsigned(std::strtoul(argv[1],nullptr,10));
 if(scene>=Isometric::SceneCount)return 2;
 std::ifstream inputs(argv[2]);std::ofstream frames(argv[3]);if(!inputs||!frames)return 2;
 Isometric game;game.reset(scene,103);InputRouter router;router.mode(Mode::Isometric);
 std::string line;std::getline(inputs,line);unsigned frame=0,ticks=0;uint16_t row[Width];unsigned char rgb[Width*3];
 while(std::getline(inputs,line)){
  unsigned tick=0,held=0,pressed=0,relays=0,archives=0,gates=0,complete=0;float ix=0,iy=0,x=0,z=0,h=0;
  if(std::sscanf(line.c_str(),"%u,%f,%f,%u,%u,%f,%f,%f,%u,%u,%u,%u",&tick,&ix,&iy,&held,&pressed,&x,&z,&h,&relays,&archives,&gates,&complete)!=12)return 3;
  router.key(Key::Left,ix<0);router.key(Key::Right,ix>0);router.key(Key::Up,iy>0);router.key(Key::Down,iy<0);
  router.key(Key::Action,(held&Action)!=0);router.key(Key::Brake,(held&Brake)!=0);
  router.key(Key::Alternate,(held&Alternate)!=0);router.key(Key::Recenter,(held&Recenter)!=0);
  const auto input=router.consume();
  if(input.x!=ix||input.y!=iy||input.held!=held||input.pressed!=pressed)return 4;
  game.tick(input);const auto state=game.status();++ticks;
  if(state.ticks!=tick||state.x!=x||state.z!=z||state.y!=h||state.collected!=relays||game.discoveryMask()!=archives||game.openGateMask()!=gates||state.complete!=bool(complete)){
   std::fprintf(stderr,"replay differs scene%u tick%u\n",scene,tick);return 5;
  }
  if((ticks-1)%6)continue;
  game.prepare(1,RenderSettings{});uint32_t hash=2166136261u;
  for(int y=0;y<Height;++y){game.renderRow(y,0,Width,row);for(int x=0;x<Width;++x){
    const uint16_t p=row[x];hash^=p;hash*=16777619u;
    rgb[3*x]=static_cast<unsigned char>(((p>>11)&31)*255/31);
    rgb[3*x+1]=static_cast<unsigned char>(((p>>5)&63)*255/63);
    rgb[3*x+2]=static_cast<unsigned char>((p&31)*255/31);
   }if(std::fwrite(rgb,1,sizeof(rgb),stdout)!=sizeof(rgb))return 6;}
  frames<<"{\"scene\":"<<scene<<",\"frame\":"<<frame++<<",\"tick\":"<<tick<<",\"rgb565_fnv32\":"<<hash<<"}\n";
 }
 if(!game.status().complete||ticks==0)return 7;
 std::fprintf(stderr,"scene=%u frames=%u ticks=%u source=actual-C++17 sample_hz=10 relays=%u archive_mask=%u complete=1\n",scene,frame,ticks,game.status().collected,unsigned(game.discoveryMask()));
 return frames.good()?0:8;
}
