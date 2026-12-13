#pragma once
#include <cstdint>
#include "visions/display/pipeline.h"
namespace tangents::cavern_board {
// Only behaviorally identical acquisitions are suppressed; state transitions,
// changed coordinates, and the first invalid sample remain ordered.
template<class Sample> class InputEdges {
 Sample last_{};
 bool seen_=false;
public:
 bool offer(const Sample& s){
  const bool same=seen_&&last_.valid==s.valid&&last_.down==s.down&&
     ((!s.valid)||(!s.down)||(last_.x==s.x&&last_.y==s.y));
  if(!same){last_=s;seen_=true;}
  return !same;
 }
 void recover(){seen_=false;}
 bool held()const{return seen_&&last_.valid&&last_.down;}
};
struct NativeDemand {
 bool armed=false,cancelled=false,active=false;
 uint32_t last=0;
 bool wantsFast(uint32_t now,bool held)const{return held||(active&&uint32_t(now-last)<220);}
 void observeAtlasEdge(uint32_t now){
  last=now;active=true;
  if(armed)cancelled=true;
 }
 // A release starts the idle lease; a fresh press lets the caller cut the
 // current stationary native render after the next safely drained strip.
 void observe(uint32_t now,bool valid,bool down,bool changed){
  if(valid&&(down||changed)){
   last=now;active=true;
   if(armed&&down)cancelled=true;
  }
 }
};
struct InterruptibleSink final: visions::display::Sink {
 visions::display::Sink& out;
 bool& abort;
 InterruptibleSink(visions::display::Sink& output,bool& cancelled):out(output),abort(cancelled){}
 bool beginFrame()override{return out.beginFrame();}
 bool submit(visions::display::Rect r,uint16_t* pixels)override{return !abort&&out.submit(r,pixels);}
 bool wait()override{return out.wait();}
 void endFrame()override{out.endFrame();}
};
}
