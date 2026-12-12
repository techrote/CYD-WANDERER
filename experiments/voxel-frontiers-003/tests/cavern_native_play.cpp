#include "platform/cavern_esp32/native_input.hpp"
#define main interlace_test_main
#include "cavern_interlace.cpp"
#undef main
#include <vector>

struct Sample {int x=0,y=0;bool down=false,valid=true;};
using tangents::cavern_board::InputEdges;
using tangents::cavern_board::NativeDemand;
using tangents::cavern_board::InterruptibleSink;

int main(){
 InputEdges<Sample> edges;
 for(unsigned i=0;i<180;++i)assert(edges.offer({140,155,false,true})==(i==0));
 assert(edges.offer({140,155,true,true})&&edges.held());
 for(unsigned i=0;i<180;++i)assert(!edges.offer({140,155,true,true}));
 assert(edges.offer({143,135,true,true})&&edges.held());
 assert(edges.offer({143,135,false,true})&&!edges.held());
 assert(!edges.offer({143,135,false,true}));
 assert(edges.offer({143,135,false,false}));
 assert(!edges.offer({143,135,false,false}));
 assert(edges.offer({143,135,false,true}));
 edges.recover();assert(edges.offer({143,135,false,true}));
 NativeDemand demand;
 assert(!demand.wantsFast(0,false));
 demand.armed=true;demand.observe(20,true,true,true);
 assert(demand.cancelled&&demand.wantsFast(20,true));
 demand.observe(75,true,true,false);
 demand.observe(80,true,false,false);
 assert(demand.wantsFast(80,false)&&!demand.wantsFast(295,false));
 NativeDemand wrap;wrap.observe(0xfffffff0u,true,true,true);
 assert(wrap.wantsFast(0x20,false)&&!wrap.wantsFast(0x100,false));

 Run r;assert(r.session.bootControl());assert(r.session.forestView(6));
 const auto before=r.session.game().stateHash();
 const auto initialHeading=r.session.game().pose().heading;
 struct Interrupt {
  NativeDemand& d;unsigned callbacks=0;
  static void service(void* p){auto& m=*static_cast<Interrupt*>(p);if(++m.callbacks==7)m.d.observe(20,true,true,true);}
 };
 NativeDemand live;live.armed=true;Interrupt hook{live};FrameStats stats;
 InterruptibleSink sink(r.panel,live.cancelled);
 Cavern::Projection f;
 assert(r.session.beginBandedFrame(f,1,nullptr,nullptr,false,nullptr,true,true,4,Cavern::SurfaceReworked,-1,Cavern::Raster::Native));
 StripProjection pull(r.session,r.rows);
 assert(!r.pipe.present(r.scene,{visions::Palette{}, {}, -1},sink,pull,stats,{},nullptr,{Interrupt::service,&hook}));
 assert(live.cancelled&&!r.panel.active&&r.panel.count>0&&r.panel.count<30&&!r.session.projectionComplete());
 r.session.endFrame();assert(before==r.session.game().stateHash());
 r.session.pointer(true,120,160);r.session.pointer(true,155,103);
 for(int i=0;i<6;++i)r.session.advance(16667);
 const auto pose=r.session.game().pose();
 assert(pose.heading!=initialHeading&&pose.speed>0&&r.session.game().stateHash()!=before);
 assert(r.session.beginBandedFrame(f,1,nullptr,nullptr,false,nullptr,true,true,4,Cavern::SurfaceReworked,-1,Cavern::Raster::Half));
 StripProjection next(r.session,r.rows);
 assert(r.pipe.present(r.scene,{visions::Palette{}, {}, -1},r.panel,next,stats));
 assert(r.session.projectionComplete()&&!r.panel.active&&stats.submissions==30);
 r.session.endFrame();r.session.pointer(false,155,103);
 // A touch STOP in the normal HUD still brakes after returning from native.
 assert(r.session.bootControl());r.session.pointer(true,190,230);r.session.advance(16667);
 assert(r.session.game().pose().speed==0);
 std::printf("Repeated samples coalesced; input edges preserved; partial native DMA drained and fresh half-height steering/STOP passed.\n");
}
