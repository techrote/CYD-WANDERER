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
 explicit Scene(Session& session):s(session){}
 const visions::SceneInfo& info()const override { static const visions::SceneInfo i{};return i; }
 bool init(visions::Arena&,uint32_t,unsigned)override{return true;}
 void update(const visions::FrameContext&)override{}
 void renderSpan(int x,int y,int n,uint16_t* out,const visions::RenderContext&)const override{s.renderRow(y,x,n,out);}
 uint64_t stateHash()const override{return s.game().stateHash();}
};
struct Panel final:Sink {
 Image image{};
 std::array<uint16_t,Width*8> borrowed{};
 uint16_t* active=nullptr;
 unsigned size=0;
 int field=-1;
 unsigned count=0;
 bool beginFrame()override{assert(!active);count=0;return true;}
 bool submit(Rect r,uint16_t* p)override{
  assert(!active&&r.x==0&&r.width==Width);
  assert(field<0?(r.height==8&&r.y==int(count*8)):(r.height==2&&r.y==int(count*4+field*2)));
  ++count;active=p;size=r.width*r.height;
  std::copy_n(p,size,image.begin()+r.y*Width);
  for(unsigned i=0;i<size;++i)p[i]=uint16_t((p[i]>>8)|(p[i]<<8)); // borrowed DMA buffer
  std::copy_n(p,size,borrowed.begin());return true;
 }
 bool wait()override{assert(active&&std::equal(active,active+size,borrowed.begin()));active=nullptr;return true;}
 void endFrame()override{assert(!active);}
};
struct Jobs final:visions::ComputeExecutor {
 unsigned tasks=0;
 void forRows(unsigned n,Function f,void* p)override{tasks+=n;f(p,n/2,n);f(p,0,n/2);}
};
struct Run {
 Session session; Scene scene{session}; Panel panel; SerialRows rows; Pipeline pipe;
 std::array<uint16_t,Width*8> one{},two{};
 Run(){Config c;c.mode=visions::display::Mode::Damage;c.strip_rows=8;assert(pipe.configure(c,one.data(),two.data(),one.size()));}
 uint32_t draw(int field,unsigned quantum){
  panel.field=field;
  Cavern::Projection f;
  Jobs jobs;
  constexpr auto surface=Cavern::SurfaceReworked;
  assert(session.beginBandedFrame(f,1,nullptr,nullptr,false,&jobs,true,true,quantum,surface,field));
  StripProjection pull(session,rows);FrameStats stats;
  const auto damage=fieldWindows(field<0?0:unsigned(field));
  assert(pipe.present(scene,{visions::Palette{}, {}, -1},panel,pull,stats,{},nullptr,{},field<0?nullptr:damage.data(),field<0?0:damage.size()));
  if(field==0)assert(session.projectDisplayRowsThrough(Height));
  assert(session.projectionComplete()&&pull.valid&&!panel.active);
  if(field>=0){
   std::array<uint16_t,Width> untouched{};untouched.fill(0x3f1c);
   session.renderRow(field==0?2:0,0,Width,untouched.data());
   assert(std::all_of(untouched.begin(),untouched.end(),[](uint16_t v){return v==0x3f1c;}));
  }
  session.endFrame();
  assert(stats.transmitted_pixels==(field<0?76800u:38400u));
  assert(stats.submissions==(field<0?30u:60u));
  assert(jobs.tasks==(field<0?120u:60u));
  return session.game().frameSteps();
 }
};
int main(){
 static_assert(Cavern::CrystalRun);
 Run r;
 unsigned pairs=0;
 for(unsigned quantum:{4u,8u})for(unsigned clean=0;clean<2;++clean){
  if(clean==1)assert(r.session.bootControl());
  for(unsigned view=0;view<7;++view){
   assert(r.session.forestView(view));
   const auto full=r.draw(-1,quantum);
   const Image ref=r.panel.image;
   r.panel.image.fill(0x53d1);
   auto w=r.draw(0,quantum);
   for(unsigned y=0;y<Height;++y)for(unsigned x=0;x<Width;++x)
    assert(r.panel.image[y*Width+x]==((y&2u)?0x53d1:ref[y*Width+x]));
   w+=r.draw(1,quantum);
   assert(w==full&&r.panel.image==ref);
   ++pairs;
  }
  if(clean==1)assert(r.session.bootControl());
 }
 // A changed camera may update only the selected rows. The following full
 // frame must recover all rows immediately after the A/B switch is disabled.
 assert(r.session.forestView(0));r.draw(-1,4);const Image a=r.panel.image;
 assert(r.session.forestView(2));r.draw(-1,4);const Image b=r.panel.image;
 assert(a!=b);
 r.panel.image=a;r.draw(1,4);
 for(unsigned y=0;y<Height;++y)for(unsigned x=0;x<Width;++x)
  assert(r.panel.image[y*Width+x]==((y&2u)?b[y*Width+x]:a[y*Width+x]));
 r.draw(-1,4);assert(r.panel.image==b);
 std::printf("%u exact field pairs, 60 raster rows and 38400 panel pixels per field; moving-pose weave and full refresh pass\n",pairs);
  return 0;
}
