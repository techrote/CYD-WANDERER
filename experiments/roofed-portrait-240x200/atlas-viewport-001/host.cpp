#include "cavern/field_rows.hpp"
#include "cavern/strip_projection.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
using namespace tangents;
using namespace tangents::cavern;
using namespace visions::display;
using Image=std::array<uint16_t,Width*Height>;
struct Scene final:visions::Scene {
 Session& s;
 explicit Scene(Session& t):s(t){}
 const visions::SceneInfo& info()const override {static const visions::SceneInfo i{};return i;}
 bool init(visions::Arena&,uint32_t,unsigned)override{return true;}
 void update(const visions::FrameContext&)override{}
 void renderSpan(int x,int y,int n,uint16_t* out,const visions::RenderContext&)const override{s.renderRow(y,x,n,out);}
 uint64_t stateHash()const override{return s.game().stateHash();}
};
struct Panel final:Sink {
 Image image{};
 bool waiting=false;
 bool beginFrame()override{assert(!waiting);return true;}
 bool submit(Rect r,uint16_t* p)override{
  assert(!waiting&&r.x==0&&r.width==Width&&r.height>0&&r.y+r.height<=Height);
  std::copy_n(p,r.width*r.height,image.begin()+r.y*Width);
  waiting=true;return true;
 }
 bool wait()override{assert(waiting);waiting=false;return true;}
 void endFrame()override{assert(!waiting);}
};
struct Jobs final:visions::ComputeExecutor {
 unsigned tasks=0;
 void forRows(unsigned n,Function f,void* p)override{tasks+=n;f(p,n/2,n);f(p,0,n/2);}
};
struct Run {
 Session session; Scene scene{session}; Panel panel; SerialRows rows; Pipeline pipe;
 std::array<uint16_t,Width*8> one{},two{};
 Run(){Config c;c.mode=visions::display::Mode::Damage;c.strip_rows=8;assert(pipe.configure(c,one.data(),two.data(),one.size())); session.portrait(true);}
 uint32_t draw(Cavern::Raster r,int field,unsigned height){
  Cavern::Projection f; Jobs j;
  const auto surface=uint8_t(Cavern::SurfaceReworked|Cavern::SurfaceLamps|Cavern::SurfaceAccent);
  assert(session.beginBandedFrame(f,1,nullptr,nullptr,false,&j,true,true,4,surface,field,r));
  assert(!session.atlasView(222));
  StripProjection pull(session,rows);FrameStats stats;
  const auto single=portraitFieldWindows<1>(field&1);
  const auto pair=portraitFieldWindows<2>(field&1);
  const auto grouped=portraitFieldWindows<4>(field&1);
  auto ptr=field<0?nullptr:fieldGroup(field)==1?single.data():fieldGroup(field)==2?pair.data():grouped.data();
  const auto windows=field<0?0u:120u/fieldGroup(field);
  assert(pipe.present(scene,{visions::Palette{}, {}, -1},panel,pull,stats,{},nullptr,{},ptr,windows));
  if(field>=0)assert(session.projectDisplayRowsThrough(Height));
  assert(session.projectionComplete()&&pull.valid&&!panel.waiting);
  session.endFrame();
  assert(stats.transmitted_pixels==(field<0?76800u:38400u));
  assert(stats.submissions==(field<0?30u:windows));
  const unsigned wantRows=field>=0?120u:Cavern::atlasFixed(r)?Cavern::scaledAxis(Height,Cavern::atlasDivisor(r)):r==Cavern::Raster::PortraitNative?240u:120u;
  assert(j.tasks==wantRows);
  const auto steps=session.game().frameSteps(); assert(steps>0);
  if(Cavern::atlasFixed(r)){
   const unsigned d=Cavern::atlasDivisor(r), start=Width-height;
   for(unsigned y=0;y<Height;++y)for(unsigned x=start;x<Width;++x){
    if(x==start)continue; // session paints its single viewport separator here
    const unsigned x0=std::max(start+1u,start+(x-start)/d*d);
    assert(panel.image[y*Width+x]==panel.image[(y/d*d)*Width+x0]);
   }
  }
  return steps;
 }
};
int main(){
 using R=Cavern::Raster;
 Run q;
 Image ref180{};
 for(unsigned h:{180u,160u,120u}){
  if(q.session.game().portraitView()!=h)assert(q.session.atlasView(h));
  const auto work=q.draw(R::PortraitNative,-1,h);
  const Image full=q.panel.image;
  if(h==180)ref180=full;
  else for(unsigned y=0;y<Height;++y)for(unsigned x=Width-h+1u;x<Width;++x)
   assert(full[y*Width+x]==ref180[y*Width+x-(180-h)/2]); // viewport is physically right-aligned on LCD
  std::printf("height=%u rays=%u steps=%u steps_per_ray=%.4f\n",h,h*240,work,double(work)/(h*240));
  for(int f:{0,2,4}){
   q.panel.image.fill(0x53d1);
   auto s=q.draw(R::PortraitNative,f,h);
   for(unsigned y=0;y<Height;++y)for(unsigned x=0;x<Width;++x)
    assert(q.panel.image[y*Width+x]==(fieldSelects(f,y)?full[y*Width+x]:0x53d1));
   s+=q.draw(R::PortraitNative,f+1,h);
   assert(s==work&&q.panel.image==full);
  }
  for(auto r:{R::AtlasFixedHalf,R::AtlasFixedThird,R::AtlasFixedQuarter})q.draw(r,-1,h);
 }
 assert(Cavern::scaledAxis(160,3)==54&&Cavern::atlasSample(53,160,3)==79.5f/220.f);
 std::puts("9 exact complementary field pairs, 9 fixed-resolution frames with exact replica blocks, and pixel-exact shared native FOV crop.");
}
