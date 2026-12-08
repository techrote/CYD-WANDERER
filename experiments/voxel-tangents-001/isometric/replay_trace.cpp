#include "isometric.hpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
using namespace tangents;
using tangents::isometric::Isometric;
namespace {
const char* value(const std::string& line,const char* key) {
  const std::string token=std::string("\"")+key+"\":";
  const auto at=line.find(token);assert(at!=std::string::npos);
  return line.c_str()+at+token.size();
}
uint32_t u32(const std::string& line,const char* key) {return static_cast<uint32_t>(std::strtoul(value(line,key),nullptr,10));}
float f32(const std::string& line,const char* key) {return std::strtof(value(line,key),nullptr);}
uint32_t hashFrame(Isometric& game) {
  game.prepare(1,RenderSettings{});uint16_t row[Width];uint32_t hash=2166136261u;
  for(int y=0;y<Height;++y) {
    game.renderRow(y,0,Width,row);
    for(uint16_t pixel:row) {hash^=pixel;hash*=16777619u;}
  }
  return hash;
}
}
int main(int argc,char** argv) {
  if(argc!=2)return 2;
  std::ifstream input(argv[1]);if(!input.good())return 2;
  Isometric game;game.reset(0,103);std::string line;unsigned frames=0,ticks=0;
  while(std::getline(input,line)) {
    Input state;state.x=f32(line,"input_x");state.y=f32(line,"input_y");
    state.held=u32(line,"held");state.pressed=u32(line,"pressed");game.tick(state);
    const auto result=game.status();
    assert(result.ticks==u32(line,"tick"));
    assert(result.x==f32(line,"x")&&result.z==f32(line,"z")&&result.y==f32(line,"height"));
    assert(result.collected==u32(line,"collected"));
    assert(result.complete==(*value(line,"complete")=='t'));
    if(*value(line,"capture_frame")!='n') {
      assert(u32(line,"capture_frame")==frames);
      assert(hashFrame(game)==u32(line,"rgb565_fnv32"));++frames;
    }
    ++ticks;
  }
  std::printf("TRACE REPLAY PASS ticks=%u pixel_exact_frames=%u complete=%u relays=%u\n",ticks,frames,game.status().complete,game.status().collected);
  return ticks?0:3;
}
