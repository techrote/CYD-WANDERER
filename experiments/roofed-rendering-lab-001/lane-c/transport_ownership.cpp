#include "../shared/workloads.hpp"
#include "cavern/strip_projection.hpp"
#include "visions/display/esp32.h"
#include <array>
#include <iostream>
#include <memory>

using namespace rooflab;
using namespace visions::display;
using Session=tangents::cavern::Session;
using Cavern=tangents::cavern::Cavern;

struct GameScene final:visions::Scene {
 Session& game;bool wire;
 GameScene(Session& value,bool w):game(value),wire(w){}
 const visions::SceneInfo& info()const override {static const visions::SceneInfo i{};return i;}
 bool init(visions::Arena&,uint32_t,unsigned)override{return true;}
 void update(const visions::FrameContext&)override{}
 void renderSpan(int x,int y,int n,uint16_t* out,const visions::RenderContext&)const override{
  if(wire)game.renderWireRow(y,x,n,out);else game.renderRow(y,x,n,out);
 }
 uint64_t stateHash()const override{return game.game().stateHash();}
};
struct GuardRows final:RowExecutor {
 RowExecutor& rows;lgfx::LGFX_Device& lcd;
 GuardRows(RowExecutor& value,lgfx::LGFX_Device& device):rows(value),lcd(device){}
 RenderTimes render(const visions::Scene& scene,const visions::RenderContext& context,Rect rect,uint16_t* out,Clock clock)override{
  lcd.verifyBorrowed();require(!lcd.pending||out!=lcd.borrowed,"pipeline selected live DMA buffer");
  const auto result=rows.render(scene,context,rect,out,clock);lcd.verifyBorrowed();return result;
 }
};
struct FaultSink final:Sink {
 Sink& sink;int rejectedSubmit=-1,failedWait=-1;unsigned submissions=0,waits=0;
 FaultSink(Sink& s,int reject,int fail):sink(s),rejectedSubmit(reject),failedWait(fail){}
 bool beginFrame()override{return sink.beginFrame();}
 bool submit(Rect r,uint16_t* p)override{return int(submissions++)!=rejectedSubmit&&sink.submit(r,p);}
 bool wait()override{const bool released=sink.wait();return int(waits++)!=failedWait&&released;}
 void endFrame()override{sink.endFrame();}
};
struct Pattern final:visions::Scene {
 const visions::SceneInfo& info()const override{static const visions::SceneInfo i{};return i;}
 bool init(visions::Arena&,uint32_t,unsigned)override{return true;}
 void update(const visions::FrameContext&)override{}
 void renderSpan(int x,int y,int n,uint16_t* out,const visions::RenderContext&)const override{for(int i=0;i<n;++i)out[i]=uint16_t((x+i)*913+y*97);}
 uint64_t stateHash()const override{return 1;}
};
static auto render(const Case& test,bool wire,bool wrongSink=false){
 auto lcd=std::make_unique<lgfx::LGFX_Device>();
 Session s;configure(s,test);GameScene scene(s,wire);visions::Palette palette{};
 const auto state=s.game().stateHash();const auto save=saveHash(s.game());
 Cavern::Projection projection;
 require(s.beginBandedFrame(projection,test.alpha,nullptr,nullptr,false,nullptr,true,true,4,Cavern::SurfaceReworked,-1,Cavern::Raster::Native),"begin frame");
 SerialRows serial;tangents::cavern::StripProjection pull(s,serial);GuardRows rows(pull,*lcd);
 alignas(4) std::array<uint16_t,2560> a{},b{};Pipeline pipeline;Config config;
 require(pipeline.configure(config,a.data(),b.data(),a.size()),"configuration");
 LovyanStreamSink sink(*lcd,wire&&!wrongSink);FrameStats stats;
 require(pipeline.present(scene,{palette,{},-1},sink,rows,stats),"native present");
 require(stats.generated_pixels==76800&&stats.transmitted_pixels==76800&&stats.submissions==30,"not a fresh native present");
 require(s.projectionComplete()&&pull.successfulStrips==30&&pull.valid,"strip fence incomplete");
 require(!lcd->active&&!lcd->pending&&lcd->waits==30&&lcd->guards>=30,"DMA still owned");
 s.endFrame();require(state==s.game().stateHash()&&save==saveHash(s.game()),"state/save changed");
 return lcd;
}
int main(){try{
 unsigned pairs=0,negativeControls=0,faults=0;
 for(unsigned view:{0u,6u})for(unsigned geometry=0;geometry<4;++geometry)for(bool hud:{false,true}){
  Case c;c.view=view;c.geometry=geometry;c.range=128;c.hud=hud;
  const auto reference=render(c,false),candidate=render(c,true);
  require(reference->image==candidate->image,"actual sink wire stream mismatch");++pairs;
 }
 {Case c;c.range=64;const auto good=render(c,false),bad=render(c,true,true);require(good->image!=bad->image,"double-swap negative oracle did not fail");++negativeControls;}
 // Rejected configurations do not invalidate the previous admitted buffers.
 alignas(4) std::array<uint16_t,2560> a{},b{};Pipeline pipeline;Config config;
 require(pipeline.configure(config,a.data(),b.data(),a.size()),"initial configuration");
 require(!pipeline.configure(config,a.data(),a.data(),a.size()),"alias admitted");
 require(!pipeline.configure(config,a.data(),a.data()+2,a.size()-2),"partial overlap admitted");
 require(!pipeline.configure(config,a.data(),b.data(),2558),"undersize admitted");
 require(!pipeline.configure(config,a.data(),b.data(),2559),"odd DMA length admitted");
 Pattern pattern;visions::Palette palette{};SerialRows serial;
 // The real adapter plus pipeline must drain previously borrowed storage on
 // every declared submit failure and every wait failure that releases it.
 for(int fail=0;fail<30;++fail)for(bool onWait:{false,true}){
  lgfx::LGFX_Device lcd;LovyanStreamSink adapter(lcd);FaultSink sink(adapter,onWait?-1:fail,onWait?fail:-1);GuardRows rows(serial,lcd);FrameStats stats;
  require(!pipeline.present(pattern,{palette,{},-1},sink,rows,stats),"injected I/O failure missed");
  require(!lcd.active&&!lcd.pending&&!stats.completed,"failed frame retained a borrowed buffer");++faults;
 }
 {lgfx::LGFX_Device lcd;LovyanStreamSink sink(lcd);FrameStats stats;require(!pipeline.present(pattern,{palette,{},-1},sink,serial,stats,{},nullptr,{},nullptr,1025),"unbounded damage queue admitted");require(!lcd.active,"rejected queue entered display");}
 // Adverse borrowed-write oracle: deliberately touch the live transfer bytes.
 {lgfx::LGFX_Device lcd;LovyanStreamSink sink(lcd);require(sink.beginFrame()&&sink.submit({0,0,320,8},a.data()),"negative setup");
  require(!sink.submit({0,8,320,8},b.data()),"double submit admitted");
  a[0]^=1;bool caught=false;try{lcd.verifyBorrowed();}catch(const std::runtime_error&){caught=true;}
  require(caught,"live-DMA-write negative oracle missed");a[0]^=1;sink.wait();sink.endFrame();++negativeControls;
 }
 std::cout<<"{\"result\":\"PASS\",\"native_hud_pairs\":"<<pairs<<",\"rgb565_wire_bytes_per_pair\":153600,\"released_io_fault_cases\":"<<faults<<",\"negative_controls\":"<<negativeControls<<",\"bad_queue_and_buffer_sizes_rejected\":true,\"actual_Lovyan_adapter_code\":true,\"peripheral_model\":\"borrow-until-wait; no timing or hardware emulation\",\"hung_DMA_qualification\":\"NOT SATISFIED: inherited driver waits remain unbounded\"}\n";
 return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 2;}}
