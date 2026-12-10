#pragma once
#include "visions/display/pipeline.h"
#include "visions/compute.h"
#include <LovyanGFX.hpp>
#include <cassert>
namespace visions::display {
class LovyanStreamSink final:public Sink {
 lgfx::LGFX_Device& lcd_;bool active_=false;uint16_t* pending_=nullptr;int next_=0;
public:
 explicit LovyanStreamSink(lgfx::LGFX_Device& lcd):lcd_(lcd){}
 bool beginFrame()override{if(active_||lcd_.width()!=320||lcd_.height()!=240)return false;active_=true;next_=0;esp32_review::displayHash=2166136261u;return true;}
 bool submit(Rect rect,uint16_t* pixels)override{assert(active_&&!pending_);assert(rect.x==0&&rect.width==320&&rect.y==next_);pending_=pixels;next_+=rect.height;for(int i=0;i<rect.width*rect.height;++i){esp32_review::displayHash=(esp32_review::displayHash^uint8_t(pixels[i]))*16777619u;esp32_review::displayHash=(esp32_review::displayHash^uint8_t(pixels[i]>>8))*16777619u;}esp32_review::clockUs+=esp32_review::clockPerSubmit;return true;}
 bool wait()override{pending_=nullptr;return true;}
 void endFrame()override{assert(!pending_);active_=false;}
};
class Esp32Rows final:public RowExecutor,public ComputeExecutor {
 bool ready_=false;
public:
 bool begin(unsigned=4096,unsigned=1,int=0){ready_=esp32_review::workerBeginResult;return ready_;}
 void end(){ready_=false;}bool ready()const{return ready_;}
 unsigned stackHighWaterBytes()const{return ready_?3072:0;}
 RenderTimes render(const Scene& scene,const RenderContext& ctx,Rect rect,uint16_t* pixels,Clock clock)override{++esp32_review::rowJobs;SerialRows rows;return rows.render(scene,ctx,rect,pixels,clock);}
 void forRows(unsigned rows,Function fn,void* ctx)override{++esp32_review::projectionJobs;fn(ctx,0,rows);}
};
inline uint64_t esp32Micros(void*){return esp32_review::clockUs;}
}
