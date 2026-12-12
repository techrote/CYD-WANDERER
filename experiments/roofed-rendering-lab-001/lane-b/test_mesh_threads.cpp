// Real host-thread qualification of the synchronous executor contract.
// This tests borrowed stripe ownership; it does not emulate an ESP32 scheduler.
#include "../shared/workloads.hpp"
#include "joined_executor.hpp"
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
using namespace rooflab;
struct Acquisition {
 Session* session; JoinedExecutor* worker;
 std::thread::id owner=std::this_thread::get_id(); unsigned calls=0;
 static void call(void* p){
  auto& a=*static_cast<Acquisition*>(p);
  require(std::this_thread::get_id()==a.owner,"touch acquisition on worker");
  require(a.worker->idle(),"unjoined job at acquisition");
  require(a.session->frameActive()&&!a.session->drawDistance(12),"scene mutation fence lost");
  ++a.calls;
 }
};
static uint64_t hitHash(const Cavern::RayHit& h){
 uint32_t bits;std::memcpy(&bits,&h.distance,4);
 const uint32_t words[]={h.hit,h.material,h.axis,uint32_t(int32_t(h.x)),uint32_t(int32_t(h.y)),uint32_t(int32_t(h.z)),bits,h.diagonal,h.triangulated};
 uint64_t out=14695981039346656037ull;fnv(out,words,sizeof(words));return out;
}
static bool frame(Session& s,JoinedExecutor& worker,bool parallel,float alpha,
                  std::vector<uint16_t>& pixels,std::vector<uint64_t>& hits,unsigned quantum){
 const auto state=s.game().stateHash(),jobs=worker.workerJobs();
 const auto scene=sceneHash(s.game()),save=saveHash(s.game());
 Cavern::Projection f;Acquisition acquisition{&s,&worker};
 require(s.beginBandedFrame(f,alpha,Acquisition::call,&acquisition,false,
  parallel?&worker:nullptr,true,true,quantum,Cavern::SurfaceReworked,-1,Cavern::Raster::Native),"frame begin");
 const bool active=s.game().meshActive(f);
 for(unsigned y=0;y<240;y+=8){
  require(s.projectDisplayRowsThrough(y+8),"strip render");
  require(worker.idle(),"worker retained strip after render");
  require(f.readyRows()==y+8&&f.readyDisplayRow(y)&&f.readyDisplayRow(y+7),"strip ownership");
  if(y)require(!f.readyDisplayRow(y-1),"retired stripe still available");
  for(unsigned row=y;row<y+8;++row){
   s.renderRow(row,0,320,pixels.data()+row*320);
   const float v=(120.f-row-.5f)/220.f,fw=f.cp_-v*f.sp_,dy=f.sp_+v*f.cp_;
   for(unsigned x=0;x<320;++x){
    const float u=(x+.5f-160.f)/220.f,dx=f.sh_*fw+f.ch_*u,dz=f.ch_*fw-f.sh_*u;
    // Actual raster winners when active. During whole-frame reference fallback
    // the hit witness is the public reference ray, separately labelled below.
    const auto hit=active?s.game_.meshPixelHit(f,x,row):s.game().ray(f.x_,f.eye_,f.z_,dx,dy,dz);
    hits[row*320+x]=hitHash(hit);
   }
  }
 }
 require(s.projectionComplete(),"frame incomplete");
 const auto m=s.game().meshStats();
 if(active){
  require(m.shaded==76800&&m.shadeBatches==240/quantum,"shared shader reduction");
  require(m.shadeWorkerBatches==(parallel?240/quantum:0),"worker batch count");
 }else require(m.fallback==1&&m.shaded==0&&m.shadeWorkerBatches==0,"fallback counters");
 require(worker.workerJobs()-jobs==(parallel?240/quantum:0),"actual worker job count");
 require(acquisition.calls>=240/quantum,"missing acquisition quantum");
 s.endFrame();
 require(s.game().stateHash()==state&&sceneHash(s.game())==scene&&saveHash(s.game())==save,"worker changed simulation/scene/save");
 return active;
}
int main(int argc,char** argv){try{
 bool smoke=false;std::filesystem::path out="/tmp/mesh-threads.csv";
 for(int i=1;i<argc;++i){if(std::string(argv[i])=="--smoke")smoke=true;else out=argv[i];}
 std::ofstream csv(out);
 csv<<"case,name,quantum,mesh_active,rgb_hash,hit_hash,worker_jobs,serial_thread_rgb_equal,serial_thread_hits_equal\n";
 JoinedExecutor worker(5);std::vector<uint16_t> a(76800),b(76800);
 std::vector<uint64_t> ha(76800),hb(76800);const auto tests=cases(smoke);unsigned frames=0,fallbacks=0;
 for(unsigned index=0;index<tests.size();++index){
  Session serial,parallel;configure(serial,tests[index]);configure(parallel,tests[index]);
  for(unsigned quantum:{4u,8u}){
   const bool activeA=frame(serial,worker,false,tests[index].alpha,a,ha,quantum);
   const bool activeB=frame(parallel,worker,true,tests[index].alpha,b,hb,quantum);
   require(activeA==activeB,"threading changed fallback decision");
   require(a==b,"threaded RGB565 differs");require(ha==hb,"threaded chosen hits differ");
   uint64_t rgb=14695981039346656037ull,hits=rgb;
   fnv(rgb,a.data(),a.size()*2);fnv(hits,ha.data(),ha.size()*8);
   csv<<index<<','<<tests[index].name<<','<<quantum<<','<<activeA<<','<<rgb<<','<<hits<<','<<worker.workerJobs()<<",1,1\n";
   ++frames;fallbacks+=!activeA;
  }
 }
 require(worker.distinctThread()&&worker.idle(),"no genuine joined worker");
 std::cout<<"{\"paired_frames\":"<<frames<<",\"rgb_samples_compared\":"<<uint64_t(frames)*76800
  <<",\"chosen_hit_or_fallback_oracle_samples_compared\":"<<uint64_t(frames)*76800
  <<",\"fallback_paired_frames\":"<<fallbacks<<",\"actual_worker_jobs\":"<<worker.workerJobs()
  <<",\"source_mutations\":0,\"retired_strip_violations\":0,\"worker_acquisition_calls\":0,\"physical_run\":false}\n";
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
