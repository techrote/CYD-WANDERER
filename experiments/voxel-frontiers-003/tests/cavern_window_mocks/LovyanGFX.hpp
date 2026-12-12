#pragma once
#include <cassert>
#include <vector>
#include "visions/display/pipeline.h"
namespace lgfx {
using swap565_t=uint16_t;
inline bool heap_capable_dma(const void*){return true;}
struct LGFX_Device {
 bool active=false,pending=false; int waits=0,streams=0;
 std::vector<visions::display::Rect> windows;
 int width()const{return 320;}int height()const{return 240;}int getColorDepth()const{return 16;}
 void startWrite(){assert(!active);active=true;}
 void endWrite(){assert(active&&!pending);active=false;}
 void setAddrWindow(int x,int y,int w,int h){assert(active&&!pending);windows.push_back({x,y,w,h});}
 void writePixelsDMA(const swap565_t*,int){assert(active&&!pending);++streams;pending=true;}
 void pushImageDMA(int x,int y,int w,int h,const swap565_t*){setAddrWindow(x,y,w,h);pending=true;}
 void waitDMA(){assert(pending);pending=false;++waits;}
};
}
