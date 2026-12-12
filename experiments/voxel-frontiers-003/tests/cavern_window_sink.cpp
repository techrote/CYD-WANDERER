#include "cavern/field_rows.hpp"
#include "visions/display/esp32.h"
#include <array>
#include <cassert>
#include <cstdio>
using namespace tangents::cavern;
using namespace visions::display;
int main(){
 alignas(4) std::array<uint16_t,320*8> dma{};
 lgfx::LGFX_Device lcd;
 LovyanStreamSink stream(lcd);
 LovyanSink windowed(lcd);
 assert(stream.beginFrame());
 const auto even=fieldWindows(0);
 assert(stream.submit(even[0],dma.data()));
 assert(stream.wait()&&!stream.submit(even[1],dma.data()));
 stream.endFrame();
 assert(lcd.windows.size()==1&&lcd.streams==1);
 for(unsigned parity=0;parity<2;++parity){
  lcd.windows.clear();const int before=lcd.waits;
  assert(windowed.beginFrame());
  for(auto rect:fieldWindows(parity)){
   assert(windowed.submit(rect,dma.data()));
   assert(!windowed.submit(rect,dma.data())); // pending buffer must be drained
   assert(windowed.wait());
  }
  windowed.endFrame();
  assert(lcd.windows.size()==60&&lcd.waits-before==60&&!lcd.active&&!lcd.pending);
  for(unsigned i=0;i<60;++i){
   const auto r=lcd.windows[i];assert(r.x==0&&r.width==320&&r.y==int(i*4+parity*2)&&r.height==2);
  }
 }
 std::puts("Actual adapter code: continuous writer rejects gaps; rectangle writer accepts 120 correctly addressed DMA windows and releases each buffer.");
}
