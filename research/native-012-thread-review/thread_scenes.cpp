#include "visions/app.h"
#include "visions/display/native_rows.h"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <vector>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL thread witness line%d: %s\n",__LINE__,#x);std::abort();}}while(0)
using namespace visions;
struct Observed final:ComputeExecutor{
 display::NativeRows rows;std::atomic<unsigned> workerRanges{0};unsigned jobs=0;
 struct Call{Function function;void* context;std::thread::id owner;std::atomic<unsigned>* count;};
 static void dispatch(void* p,unsigned begin,unsigned end){auto& c=*static_cast<Call*>(p);if(std::this_thread::get_id()!=c.owner)c.count->fetch_add(1,std::memory_order_relaxed);c.function(c.context,begin,end);}
 void forRows(unsigned n,Function f,void* context)override{++jobs;Call c{f,context,std::this_thread::get_id(),&workerRanges};rows.forRows(n,dispatch,&c);}
};
int main(int argc,char** argv){
 CHECK(argc==2);std::fputs("NATIVE012_THREAD_RUNTIME_BEGIN\n",stderr);
 unsigned cases=0,frames=0,compared=0,jobs=0,ranges=0;
 for(unsigned life=0;life<4;++life){
  Observed executor;CHECK(executor.rows.begin());
  {
   std::vector<uint8_t> memory0(kSceneArenaCapacity),memory1(kSceneArenaCapacity);
   std::vector<uint16_t> image0(kWidth*kHeight),image1(kWidth*kHeight);
   App serial(memory0.data(),memory0.size()),parallel(memory1.data(),memory1.size());parallel.setComputeExecutor(&executor);
   for(unsigned route=0;route<4;++route)for(unsigned fix=0;fix<(route==1?2u:1u);++fix){
    CHECK(serial.selectTravel(route)&&parallel.selectTravel(route));
    for(App* a:{&serial,&parallel}){auto cfg=a->travelConfig();cfg.terrain_occlusion=fix;cfg.speed_percent=25;cfg.turn_units=49;cfg.sensitivity=50;a->configureTravel(cfg);}
    for(unsigned frame=0;frame<96;++frame){
     for(App* a:{&serial,&parallel}){
      if(frame%16==0){a->input({true,false,0,0,frame*16});a->input({true,true,frame<48?319:0,228,frame*16});a->input({true,false,0,0,frame*16});a->input({true,true,frame<48?169:119,120,frame*16});}
      if(frame%24==8){a->input({true,false,0,0,frame*16});a->input({true,true,310,50,frame*16});}
      if(frame%24==12)a->input({true,false,0,0,frame*16});
      if(frame==72)a->cancelInput();
      a->step();
     }
     CHECK(serial.frame()==parallel.frame()&&serial.arenaUsed()==parallel.arenaUsed());
     CHECK(serial.scene()->stateHash()==parallel.scene()->stateHash());
     CHECK(std::memcmp(memory0.data(),memory1.data(),serial.arenaUsed())==0);
     if(frame%4==0){
      const auto a=serial.renderContext(),b=parallel.renderContext();
      for(int row=0;row<kHeight;++row)serial.scene()->renderSpan(0,row,kWidth,image0.data()+row*kWidth,a);
      executor.rows.render(*parallel.scene(),b,{0,0,kWidth,kHeight},image1.data(),{});
      CHECK(image0==image1);++compared;
     }
     ++frames;
    }
    serial.cancelInput();parallel.cancelInput();++cases;
   }
   parallel.setComputeExecutor(nullptr);
  }
  jobs+=executor.jobs;ranges+=executor.workerRanges.load();executor.rows.end();CHECK(!executor.rows.ready());
 }
 CHECK(cases==20&&frames==1920&&compared==480&&jobs>0&&ranges>0);
 FILE* report=std::fopen(argv[1],"wb");CHECK(report);
 std::fprintf(report,"{\"status\":\"PASS\",\"runtime_started\":true,\"actual_worker_lifetimes\":4,\"cases\":%u,\"simulation_frames\":%u,\"exact_rendered_frames\":%u,\"compute_jobs\":%u,\"observed_non_main_compute_ranges\":%u,\"scope\":\"frozen012 production source, serial versus real joined worker across four routes and forest REF/FIX, plus parallel RGB565 rendering\",\"physical\":\"NOT-RUN\"}\n",cases,frames,compared,jobs,ranges);
 CHECK(std::fclose(report)==0);std::puts("PASS native012 threaded moving scenes, joined worker lifetimes, exact pixels/state and active worker observation.");
}
