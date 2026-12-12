// Host-only actual-thread parity for the frozen native renderer and new counters.
// This checks joined row ownership. It models neither DMA nor ESP32 timing.
#include "../shared/workloads.hpp"
#include <array>
#include <atomic>
#include <iostream>
#include <thread>
using namespace rooflab;

struct Split final : visions::ComputeExecutor {
 unsigned jobs=0;
 std::atomic<unsigned> workerJobs{0}, active{0}, maximumActive{0};
 std::atomic<bool> differentThread{false};
 const std::thread::id owner=std::this_thread::get_id();
 void execute(Function function,void* context,unsigned begin,unsigned end,bool worker){
  const unsigned now=active.fetch_add(1)+1;
  unsigned previous=maximumActive.load();
  while(previous<now&&!maximumActive.compare_exchange_weak(previous,now)){}
  if(worker){++workerJobs;differentThread=std::this_thread::get_id()!=owner;}
  function(context,begin,end);
  --active;
 }
 void forRows(unsigned rows,Function function,void* context)override{
  require(std::this_thread::get_id()==owner,"dispatch moved off owner");
  require(rows==4||rows==8,"unexpected work quantum");
  ++jobs;
  const unsigned half=rows/2;
  std::thread worker([=]{execute(function,context,half,rows,true);});
  execute(function,context,0,half,false);
  worker.join();
  require(active==0,"work remained after join");
 }
};
struct Service {
 Session& session;
 const std::thread::id owner=std::this_thread::get_id();
 unsigned calls=0;
 static void poll(void* context){
  auto& self=*static_cast<Service*>(context);
  require(std::this_thread::get_id()==self.owner&&self.session.frameActive(),"service escaped owner/fence");
  require(!self.session.reset()&&!self.session.pause(true),"service mutated frame");
  ++self.calls;
 }
};
using Image=std::array<uint16_t,320*240>;
struct Counts {
 uint32_t steps,shapes,skips,boxQueries,boxCells;
 bool operator==(const Counts& other)const{
  return steps==other.steps&&shapes==other.shapes&&skips==other.skips&&boxQueries==other.boxQueries&&boxCells==other.boxCells;
 }
};
Counts capture(Session& session,const Case& test,Image& image,Split* worker,unsigned quantum){
 const auto state=session.game().stateHash();
 const auto scene=sceneHash(session.game()),save=saveHash(session.game());
 Service service{session};
 Cavern::Projection frame;
 require(session.beginBandedFrame(frame,test.alpha,Service::poll,&service,false,worker,true,true,quantum,Cavern::SurfaceReworked,-1,Cavern::Raster::Native),"native frame rejected");
 for(unsigned y=0;y<240;y+=8){
  require(session.projectDisplayRowsThrough(y+8),"strip incomplete");
  require(frame.readyRows()==y+8&&frame.readyDisplayRow(y)&&frame.readyDisplayRow(y+7),"live strip ownership");
  if(y)require(!frame.readyDisplayRow(y-1),"retired strip ownership");
  for(unsigned row=y;row<y+8;++row)session.renderRow(row,0,320,image.data()+row*320);
 }
 require(session.projectionComplete()&&service.calls==240/quantum,"completion/service count mismatch");
 const auto& c=session.game();
 const Counts result{c.frameSteps(),c.shapeChecks(),c.emptySkipped(),c.emptyBoxChecks(),c.emptyBoxCells()};
 session.endFrame();
 require(c.stateHash()==state&&sceneHash(c)==scene&&saveHash(c)==save,"threaded render changed world/state/save");
 return result;
}
int main(int argc,char**){try{
 const auto population=cases(argc<2);
 Image serial{},parallel{};Split worker;
 unsigned frames=0;uint64_t digest=14695981039346656037ull,skipEvents=0;
 for(const auto& test:population){
  Session session;configure(session,test);
  const auto expected=capture(session,test,serial,nullptr,4);
  for(unsigned quantum:{4u,8u}){
   const auto actual=capture(session,test,parallel,&worker,quantum);
   require(serial==parallel&&expected==actual,"serial/threaded pixels or counters differ");
   fnv(digest,parallel.data(),parallel.size()*sizeof(uint16_t));
   skipEvents+=actual.skips;++frames;
  }
 }
 require(worker.jobs==worker.workerJobs&&worker.differentThread,"actual worker not witnessed");
 require(worker.maximumActive==2,"overlapping host execution not witnessed");
 std::cout<<"{\"host_only\":true,\"physical_run\":false,\"scene\":\""<<sceneName()<<"\",\"native_frame_pairs\":"<<frames<<",\"joined_jobs\":"<<worker.jobs<<",\"worker_jobs\":"<<worker.workerJobs<<",\"maximum_active_lanes\":"<<worker.maximumActive<<",\"checked_prefix_events\":"<<skipEvents<<",\"rgb565_digest\":"<<digest<<",\"scope\":\"actual std::thread; native RGB565/counter/state/save parity, 4/8-row quanta and service/strip fences; no DMA model\"}\n";
 return 0;
}catch(const std::exception& error){std::cerr<<"FAIL: "<<error.what()<<'\n';return 1;}}
