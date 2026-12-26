#include "cavern/session.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace tangents;
using namespace tangents::cavern;
static void tap(Session& s,int x,int y){
 s.pointer(true,x,y);s.pointer(false,x,y);
}
static void check(const uint16_t* image,int l,int r,int top,int bottom,const char* label,int shift=0){
 const int x=(l+r-int(std::strlen(label))*12+2)/2;
 const int y=(top+bottom-14)/2+shift;
 for(int k=0;label[k];k++)for(int v=0;v<14;v++)for(int u=0;u<10;u++){
  const bool ink=overlay::glyph(label[k],v/2)&(16u>>(u/2));
  assert(image[(y+v)*320+x+12*k+u]==(ink?rgb565(215,234,230):rgb565(5,11,18)));
 }
}
int main(int argc,char**){
 static Session s;
 static std::array<uint16_t,320*240> pixels;
 s.portrait(true);s.pause(true);
 const char* modes[]={"NATIVE","AUTO 3 SETTLE","FIXED HALF","FIXED THIRD","FIXED QUARTER"};
 for(unsigned mode=0;mode<5;++mode){
  s.atlasPresentation(mode);
  tap(s,15,150);assert(s.atlasTakeRotate());s.portrait(false);
  assert(s.beginFrame(1));
  for(int y=120;y<240;y++){
   auto row=pixels.data()+320*y;
   s.renderRow(y,0,320,row);
   for(int x=0;x<320;x+=17){
    uint16_t part[17];int count=std::min(17,320-x);
    s.renderRow(y,x,count,part);
    assert(!std::memcmp(row+x,part,count*sizeof(uint16_t)));
   }
  }
  s.endFrame();
  if(argc>1){char name[32];std::snprintf(name,sizeof(name),"menu%u.raw",mode);
   auto file=std::fopen(name,"wb");assert(file);std::fwrite(pixels.data()+320*120,2,320*120,file);std::fclose(file);}
  auto p=pixels.data();
  check(p,0,107,120,170,"RESUME");check(p,107,214,120,170,"INSPECT");
  check(p,214,320,120,170,"RANGE",-6);
  check(p,0,107,170,219,"RETURN");check(p,107,214,170,219,"LEVEL");
  check(p,214,320,170,219,"CRUISE");
  check(p,0,174,219,240,modes[mode]);check(p,174,248,219,240,"ROTATE");check(p,248,320,219,240,"DEMO");
  tap(s,248,230);assert(s.atlasTakeDemo());
  tap(s,173,230);assert(s.atlasPresentation()==(mode+1)%5);
  tap(s,174,230);assert(s.atlasTakeRotate());s.portrait(true);
 }
 puts("Five modes, glyphs, fragmented rows and rotation controls passed");
}
