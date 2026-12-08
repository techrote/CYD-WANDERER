#include "isometric.hpp"
#include "fixture.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <limits>
#include <string>

using namespace tangents;
using tangents::isometric::Isometric;
namespace fixture=tangents::isometric::fixture;

// Host-only exporter: actual C++ core RGB565 rows are streamed as RGB24 to
// stdout, normally piped directly into ffmpeg. No images accumulate in RAM.
// The sidecar records every ordinary Input tick and post-tick player state.
int main(int argc,char** argv) {
  if(argc!=3) {std::fprintf(stderr,"usage: capture-sequence route|slow|idle trace.jsonl\n");return 2;}
  const std::string mode=argv[1];std::ofstream trace(argv[2]);
  if(!trace.good()||(mode!="route"&&mode!="slow"&&mode!="idle"))return 2;
  trace<<std::setprecision(std::numeric_limits<float>::max_digits10);
  Isometric game;game.reset(0,103);unsigned waypoint=0,frames=0;
  uint16_t row[Width];unsigned char rgb[Width*3];
  const unsigned maximumTicks=mode=="route"?10000:(mode=="slow"?480:120);
  for(unsigned tick=0;tick<maximumTicks;++tick) {
    Input input;
    if(mode=="route") {
      if(waypoint>=fixture::RouteCount)break;
      if(fixture::arrived(game.status(),fixture::Route[waypoint])) {
        if(fixture::Route[waypoint].survey)input.pressed=Action;
        ++waypoint;
      } else input=fixture::steer(game.status(),fixture::Route[waypoint]);
    } else if(mode=="slow") {input.x=0.075f;input.y=0.075f;}
    game.tick(input);
    const Status status=game.status();
    const bool captureFrame=tick%6==0;
    uint32_t hash=2166136261u;
    if(captureFrame) {
    game.prepare(1,RenderSettings{});
    for(int y=0;y<Height;++y) {
      game.renderRow(y,0,Width,row);
      for(int x=0;x<Width;++x) {
        hash^=row[x];hash*=16777619u;
        rgb[3*x]=static_cast<unsigned char>(((row[x]>>11)&31)*255/31);
        rgb[3*x+1]=static_cast<unsigned char>(((row[x]>>5)&63)*255/63);
        rgb[3*x+2]=static_cast<unsigned char>((row[x]&31)*255/31);
      }
      if(std::fwrite(rgb,1,sizeof(rgb),stdout)!=sizeof(rgb))return 3;
    }
    ++frames;
    }
    trace<<"{\"tick\":"<<status.ticks<<",\"input_x\":"<<input.x
      <<",\"input_y\":"<<input.y<<",\"held\":"<<input.held<<",\"pressed\":"<<input.pressed
      <<",\"x\":"<<status.x<<",\"z\":"<<status.z<<",\"height\":"<<status.y
      <<",\"collected\":"<<status.collected<<",\"complete\":"<<(status.complete?"true":"false")
      <<",\"capture_frame\":"<<(captureFrame?std::to_string(frames-1):"null")
      <<",\"rgb565_fnv32\":"<<(captureFrame?std::to_string(hash):"null")<<"}\n";
  }
  if(mode=="route"&&!game.status().complete)return 4;
  std::fprintf(stderr,"mode=%s frames=%u ticks=%u relays=%u complete=%u source=C++17 seed=103 sample_hz=10\n",
    mode.c_str(),frames,game.status().ticks,game.status().collected,game.status().complete);
  return trace.good()?0:5;
}
