#include "cavern/fixtures.hpp"
#include "cavern/session.hpp"
#ifndef ROOF_STRIP_REFERENCE_ONLY
#include "cavern/strip_projection.hpp"
#endif
#include "visions/display/pipeline.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <limits>
#include <thread>
using namespace tangents;
using namespace tangents::cavern;
using namespace visions::display;
using Image=std::array<uint16_t,Width*Height>;

struct Scene final:visions::Scene{
 Session& s;
 explicit Scene(Session& x):s(x){}
 const visions::SceneInfo& info()const override{static const visions::SceneInfo i{};return i;}
 bool init(visions::Arena&,uint32_t,unsigned)override{return true;}
 void update(const visions::FrameContext&)override{}
 void renderSpan(int x,int y,int n,uint16_t* out,const visions::RenderContext&)const override{s.renderRow(y,x,n,out);}
 uint64_t stateHash()const override{return s.game().stateHash();}
};

struct DmaModel final:Sink{
 Image image{};
 std::array<uint16_t,Width*16> borrowed{};
 Rect last{};
 uint16_t* pending=nullptr;
 uint16_t* prev=nullptr;
 unsigned next=0,submitted=0,waits=0,rejectSubmit=0,failWait=0;
 bool active=false;
 const std::thread::id owner=std::this_thread::get_id();
 bool beginFrame()override{assert(!active&&!pending&&std::this_thread::get_id()==owner);submitted=waits=0;next=0;prev=nullptr;active=true;return true;}
 bool submit(Rect r,uint16_t* p)override{
  assert(active&&!pending&&std::this_thread::get_id()==owner&&p!=prev&&r.x==0&&r.width==Width&&unsigned(r.y)==next);
  if(submitted+1==rejectSubmit)return false;
  last=r;pending=prev=p;
  const auto n=unsigned(r.width*r.height);
  std::copy_n(p,n,&image[r.y*Width]);
  // Model the real transport adapter's in-place byte-order conversion.
  for(unsigned i=0;i<n;++i)p[i]=uint16_t((p[i]>>8)|(p[i]<<8));
  std::copy_n(p,n,borrowed.begin());
  ++submitted;next+=r.height;return true;
 }
 void unmodified()const{if(pending) assert(std::equal(pending,pending+last.width*last.height,borrowed.begin()));}
 bool wait()override{assert(active&&pending&&std::this_thread::get_id()==owner);unmodified();pending=nullptr;return ++waits!=failWait;}
 void endFrame()override{assert(active&&!pending&&std::this_thread::get_id()==owner);active=false;}
};
struct CheckedRows final:RowExecutor{
 SerialRows rows;DmaModel& dma;
 explicit CheckedRows(DmaModel& d):dma(d){}
 RenderTimes render(const visions::Scene& s,const visions::RenderContext& c,Rect r,uint16_t* p,Clock clock)override{
  assert(p!=dma.pending);dma.unmodified();
  const auto t=rows.render(s,c,r,p,clock);dma.unmodified();return t;
 }
};

struct Parallel final:visions::ComputeExecutor{
 DmaModel* dma=nullptr;
 unsigned calls=0,ownershipOverlaps=0;
 bool actualThreads=true;
 void forRows(unsigned n,Function f,void* context)override{
  const auto split=(n+1)/2;
  ++calls;
  if(dma){dma->unmodified();ownershipOverlaps+=dma->pending!=nullptr;}
  if(actualThreads){std::thread t([=]{f(context,split,n);});f(context,0,split);t.join();}
  else{f(context,split,n);f(context,0,split);}
  if(dma)dma->unmodified();
 }
};

struct FenceProbe{
 Session& s;
 unsigned calls=0;
 DmaModel* dma;
 const std::thread::id owner=std::this_thread::get_id();
 static void run(void* ctx){
  auto& p=*static_cast<FenceProbe*>(ctx);
  ++p.calls;
  const auto before=p.s.game().stateHash();
  assert(p.s.frameActive()&&std::this_thread::get_id()==p.owner);
  if(p.dma)p.dma->unmodified();
  p.s.advance(160000);p.s.pointer(true,100,140);p.s.pointer(false,100,140);
  assert(!p.s.pause(true)&&!p.s.reset()&&!p.s.beginFrame(0)&&before==p.s.game().stateHash());
 }
};

#ifndef ROOF_STRIP_REFERENCE_ONLY
void banded(Session& s,const Image& ref,unsigned workRows,unsigned stripRows,float alpha,unsigned mode,bool cache,bool threaded,uint8_t surface=Cavern::SurfaceNone){
 Scene scene(s);DmaModel dma;Parallel cpu;cpu.dma=&dma;cpu.actualThreads=threaded;FenceProbe service{s,0,&dma};
 constexpr unsigned maxPixels=Width*16;
 std::array<uint16_t,maxPixels> one{},two{};
 Pipeline pipe;Config conf;conf.strip_rows=stripRows;assert(pipe.configure(conf,one.data(),two.data(),maxPixels));
 CheckedRows convert(dma);StripProjection projected(s,convert);
 FrameStats stats;visions::Palette pal;
 Cavern::Projection f;
 assert(s.beginBandedFrame(f,alpha,FenceProbe::run,&service,mode==1,&cpu,mode==2,cache,workRows,surface));
 assert(!s.projectionComplete()&&f.readyRows()==0);
 std::array<uint16_t,Width> premature{};premature.fill(0xa51e);
 s.renderRow(Height-1,0,Width,premature.data());
 assert(premature[0]==0xa51e&&premature[Width-1]==0xa51e);
 assert(pipe.present(scene,{pal,{},-1},dma,projected,stats));
 assert(!dma.active&&!dma.pending&&dma.image==ref);
 assert(projected.valid&&s.projectionComplete()&&f.readyRows()==Cavern::RenderHeight);
 assert(stats.transmitted_pixels==Width*Height&&stats.submissions==(Height+stripRows-1)/stripRows);
 assert(projected.successfulStrips==stats.submissions);
 assert(cpu.calls==Cavern::RenderHeight/workRows&&cpu.calls==service.calls);
 if(stripRows==8)assert(cpu.ownershipOverlaps==cpu.calls-1);
 s.endFrame();
}
void aborted(bool reject){
 Session s;Scene scene(s);DmaModel dma;auto old=s.game().stateHash();
 std::array<uint16_t,Width*8> a{},b{};
 Pipeline pipe;assert(pipe.configure({},a.data(),b.data(),a.size()));
 CheckedRows rows(dma);
 Cavern::Projection f;
 auto interrupted=[&]{
  StripProjection projected(s,rows);FrameStats stats;visions::Palette pal;
  assert(s.beginBandedFrame(f,1));
  assert(!pipe.present(scene,{pal,{},-1},dma,projected,stats));
  assert(!dma.active&&!dma.pending&&!s.projectionComplete());
  s.endFrame();assert(s.game().stateHash()==old);
 };
 if(reject)dma.rejectSubmit=6;else dma.failWait=3;
 interrupted();
 dma.rejectSubmit=dma.failWait=0;
 StripProjection projected(s,rows);FrameStats stats;visions::Palette pal;
 assert(s.beginBandedFrame(f,1)&&f.readyRows()==0);
 assert(pipe.present(scene,{pal,{},-1},dma,projected,stats));
 assert(!dma.active&&!dma.pending&&s.projectionComplete());
 s.endFrame();
}
#endif
int main(){
 Image image{};unsigned frames=0,completed=0;
#ifndef ROOF_STRIP_REFERENCE_ONLY
 unsigned surfaceFrames=0;
#endif
 uint64_t digest=14695981039346656037ull;
 auto hash=[&](uint32_t n){digest=(digest^n)*1099511628211ull;};
 for(unsigned route=0;route<3;++route){
  Session session;fixtures::Pilot pilot;pilot.reset(route==0,route==1,route==2);
  for(unsigned tick=0;tick<11000;++tick){
   const auto state=session.game().status();
   if(tick%149==0||state.complete){
    if(tick/149%2!=unsigned(session.cleanView()))assert(session.bootControl());
    const auto alpha=tick%3==0?.375f:tick%3==1?.625f:std::numeric_limits<float>::quiet_NaN();
    const auto old=session.game().stateHash();
    std::array<uint8_t,Cavern::SaveBytes> journal{},after{};
    assert(session.save(journal.data(),journal.size()));
    for(unsigned mode=0;mode<3;++mode)for(unsigned q:{4u,8u}){
     const bool cache=(tick/149)%2;
     assert(session.beginFrame(alpha,nullptr,nullptr,mode==1,nullptr,mode==2,cache,q));
     for(int y=0;y<Height;++y)session.renderRow(y,0,Width,&image[y*Width]);
     auto steps=session.game().frameSteps();auto maximum=session.game().maxRaySteps();
     session.endFrame();assert(steps<=1843200&&maximum<=96);
     hash(steps);hash(maximum);for(auto pixel:image)hash(pixel);
     for(auto byte:journal)hash(byte);
#ifndef ROOF_STRIP_REFERENCE_ONLY
     banded(session,image,q,8,alpha,mode,cache,true);
     assert(steps==session.game().frameSteps()&&maximum==session.game().maxRaySteps());
     if(tick==0){
      for(unsigned strip:{1u,7u,16u})banded(session,image,q,strip,alpha,mode,cache,false);
     }
#endif
     assert(old==session.game().stateHash());++frames;
    }
#ifndef ROOF_STRIP_REFERENCE_ONLY
    // Optional effects must survive conversion/overlap and keep route state and steps unchanged.
    for(uint8_t mask:{1,2,3}){
     const unsigned q=tick%2?8:4;
     assert(session.beginFrame(alpha,nullptr,nullptr,false,nullptr,true,true,q,mask));
     for(int y=0;y<Height;++y)session.renderRow(y,0,Width,&image[y*Width]);
     const auto steps=session.game().frameSteps();const auto maximum=session.game().maxRaySteps();
     session.endFrame();
     banded(session,image,q,8,alpha,2,true,true,mask);
     assert(steps==session.game().frameSteps()&&maximum==session.game().maxRaySteps());
     assert(old==session.game().stateHash());++surfaceFrames;
    }
#endif
    assert(session.save(after.data(),after.size())&&after==journal);
   }
   if(state.complete){++completed;break;}
   session.step(pilot.next(state,session.game().climbing()));
  }
 }
 assert(completed==3&&frames>300);
#ifndef ROOF_STRIP_REFERENCE_ONLY
 aborted(false);aborted(true);
 std::printf("Banded RGB565/counters/journal equal; two-worker overlap and borrowed-buffer integrity witnessed; odd/edge strips, HUD, cleanup and fresh frame passed.\n");
 std::printf("Surface/banded exact witnesses: %u additional frames (3 modes).\n",surfaceFrames);
#endif
 std::printf("Reference witness: %u frames across %u completed routes, RGB565/rays/journal digest %016llx.\n",frames,completed,(unsigned long long)digest);
}
