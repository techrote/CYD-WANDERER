#include "../cavern/session.hpp"
#include <array>
#include <cassert>
#include <atomic>
#include <cstdio>
#include <thread>
using namespace tangents::cavern;
using tangents::Width; using tangents::Height;
static std::atomic<uint32_t> counter{0xfffffff0u};
static uint32_t clockWrap(){return counter.fetch_add(5,std::memory_order_relaxed);}
using Image=std::array<uint16_t,Width*Height>;
struct Split:visions::ComputeExecutor{void forRows(unsigned n,Function fn,void* q)override{std::thread w([=]{fn(q,(n+1)/2,n);});fn(q,0,(n+1)/2);w.join();}};
static void draw(Session& s,Image& im,bool strip,Split* split){
 Cavern::Projection p;
 if(strip)assert(s.beginBandedFrame(p,1,nullptr,nullptr,false,split,true,true,4,Cavern::SurfaceAccent));
 else assert(s.beginFrame(1,nullptr,nullptr,false,split,true,true,4,Cavern::SurfaceAccent));
 for(int y=0;y<Height;++y){
  if(strip)assert(s.projectDisplayRowsThrough(y+1));
  s.renderRow(y,0,Width,im.data()+y*Width);
 }
 if(strip)assert(s.projectionComplete());s.endFrame();
}
int main(){
 Session s;Split workers;Image ref{},trial{};
 const auto h=s.game().stateHash();
 draw(s,ref,false,nullptr);const auto steps=s.game().frameSteps();
 assert(s.game().probeTotals().count==0);
 for(unsigned phase=0;phase<32;++phase){
  s.profileProjection(clockWrap,phase);draw(s,trial,phase&1,phase&2?&workers:nullptr);
  const auto t=s.game().probeTotals();
  assert(t.count==600&&t.rayCycles>=3000&&t.shadeCycles>=3000&&t.readCycles>=3000);
  // Every counter transition wraps in unsigned arithmetic; this excludes an underflow blowup.
  assert(t.rayCycles<60000&&t.shadeCycles<60000&&t.readCycles<60000);
  assert(ref==trial&&s.game().frameSteps()==steps&&s.game().stateHash()==h);
 }
 s.profileProjection(nullptr,0);draw(s,trial,true,&workers);
 assert(s.game().probeTotals().count==0&&trial==ref);
 std::puts("32 phases, 19,200 total sampled rays, exact RGB565/ray counts/state, wrapped clock, serial/split/full/strip and off restore.");
}
