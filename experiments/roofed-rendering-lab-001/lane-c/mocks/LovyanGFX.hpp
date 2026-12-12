#pragma once
// Host ownership oracle, not a timing model or ESP32 emulator. The peripheral
// borrows the actual source pointer until waitDMA; any intervening write fails.
#include <algorithm>
#include <array>
#include <cstring>
#include <stdexcept>
#include <vector>
#include "visions/display/pipeline.h"
namespace lgfx {
using swap565_t=uint16_t;
inline bool heap_capable_dma(const void*){return true;}
struct LGFX_Device {
 bool active=false,pending=false;unsigned waits=0,streams=0,guards=0;
 visions::display::Rect window{};unsigned cursor=0,borrowedCursor=0,borrowedCount=0;
 const uint16_t* borrowed=nullptr;
 std::vector<uint16_t> snapshot;
 std::array<uint16_t,320*240> image{};
 static void need(bool value,const char* text){if(!value)throw std::runtime_error(text);}
 int width()const{return 320;}int height()const{return 240;}int getColorDepth()const{return 16;}
 void verifyBorrowed(){if(pending){need(std::memcmp(borrowed,snapshot.data(),borrowedCount*2)==0,"live DMA buffer changed");++guards;}}
 void startWrite(){need(!active&&!pending,"nested display transaction");active=true;}
 void endWrite(){need(active&&!pending,"endWrite while borrowed");active=false;}
 void setAddrWindow(int x,int y,int w,int h){need(active&&!pending,"window changed during DMA");window={x,y,w,h};cursor=0;}
 void writePixelsDMA(const swap565_t* pixels,int count){
  need(active&&!pending&&pixels&&count>0,"bad DMA submit");
  need(cursor+unsigned(count)<=unsigned(window.width*window.height),"DMA exceeds window");
  borrowed=pixels;borrowedCount=unsigned(count);borrowedCursor=cursor;
  snapshot.assign(pixels,pixels+count);pending=true;cursor+=unsigned(count);++streams;
 }
 void pushImageDMA(int x,int y,int w,int h,const swap565_t* pixels){setAddrWindow(x,y,w,h);writePixelsDMA(pixels,w*h);}
 void waitDMA(){
  need(pending,"wait without a pending transfer");verifyBorrowed();
  for(unsigned i=0;i<borrowedCount;++i){const auto position=borrowedCursor+i;
   const auto x=window.x+position%unsigned(window.width),y=window.y+position/unsigned(window.width);
   need(x<320&&y<240,"GRAM addressing outside display");image[y*320+x]=borrowed[i];
  }
  pending=false;borrowed=nullptr;borrowedCount=0;++waits;
 }
};
}
