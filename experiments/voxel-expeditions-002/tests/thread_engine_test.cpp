#include "../common/engine.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <thread>
using namespace tangents;
namespace {
unsigned checks=0;
void check(bool value,const char* expression,int line){++checks;if(!value){
 std::fprintf(stderr,"THREAD ENGINE FAIL line%d: %s\n",line,expression);std::abort();}}
#define CHECK(v) check(bool(v),#v,__LINE__)
// Host-only bounded worker. Production cores and Engine are unchanged. A small
// rendezvous guarantees both actual threads enter each dispatched operation.
class JoinedWorker final:public visions::ComputeExecutor {
 struct Rendezvous {Function function;void* context;std::atomic<unsigned> entered{0};};
 static void invoke(void* opaque,unsigned begin,unsigned end){
  auto& job=*static_cast<Rendezvous*>(opaque);
  job.entered.fetch_add(1,std::memory_order_acq_rel);
  while(job.entered.load(std::memory_order_acquire)<2)std::this_thread::yield();
  job.function(job.context,begin,end);
 }
 const std::thread::id owner_=std::this_thread::get_id();
 std::mutex mutex_;std::condition_variable ready_,done_;
 Function function_=nullptr;void* context_=nullptr;unsigned begin_=0,end_=0;
 bool pending_=false,finished_=true,stop_=false;
 std::atomic<bool> busy_{false},differentThread_{false};
 std::atomic<unsigned> jobs_{0};
 std::thread worker_;
 public:
 unsigned calls=0;
 JoinedWorker():worker_([this]{
  for(;;){
   std::unique_lock<std::mutex> lock(mutex_);
   ready_.wait(lock,[this]{return pending_||stop_;});
   if(stop_)return;
   const auto function=function_;void* context=context_;const auto begin=begin_,end=end_;
   pending_=false;busy_=true;differentThread_=std::this_thread::get_id()!=owner_;
   lock.unlock();function(context,begin,end);++jobs_;
   lock.lock();busy_=false;finished_=true;done_.notify_one();
  }
 }){}
 ~JoinedWorker()override{
  {std::lock_guard<std::mutex> lock(mutex_);stop_=true;ready_.notify_one();}
  worker_.join();
 }
 void forRows(unsigned rows,Function function,void* context)override{
  CHECK(std::this_thread::get_id()==owner_);
  if(rows<2){if(rows&&function)function(context,0,rows);return;}
  CHECK(function);Rendezvous dispatch{function,context};const unsigned split=rows/2;
  {
   std::lock_guard<std::mutex> lock(mutex_);CHECK(finished_&&!pending_&&!busy_);
   function_=&invoke;context_=&dispatch;begin_=split;end_=rows;
   finished_=false;pending_=true;ready_.notify_one();
  }
  invoke(&dispatch,0,split);
  std::unique_lock<std::mutex> lock(mutex_);done_.wait(lock,[this]{return finished_;});
  CHECK(!busy_&&dispatch.entered.load()==2);function_=nullptr;context_=nullptr;++calls;
 }
 bool idle()const{return !busy_.load();}
 unsigned jobs()const{return jobs_.load();}
 bool distinctThread()const{return differentThread_.load();}
};
constexpr unsigned Pixels=Width*Height;
using Frame=std::array<uint16_t,Pixels+4>;
struct Rows {Engine* engine;uint16_t* pixels;std::atomic<unsigned> covered{0};};
void renderRows(void* opaque,unsigned begin,unsigned end){
 auto& rows=*static_cast<Rows*>(opaque);
 for(unsigned y=begin;y<end;++y)rows.engine->renderRow(int(y),0,Width,rows.pixels+y*Width);
 rows.covered.fetch_add(end-begin,std::memory_order_relaxed);
}
void sameState(const Status& a,const Status& b){
 CHECK(a.ticks==b.ticks&&a.seed==b.seed&&a.scene==b.scene);
 CHECK(a.x==b.x&&a.y==b.y&&a.z==b.z&&a.heading==b.heading&&a.pitch==b.pitch&&a.speed==b.speed);
 CHECK(a.clearance==b.clearance&&a.grounded==b.grounded);
 CHECK(a.collected==b.collected&&a.total==b.total&&a.complete==b.complete&&a.collisions==b.collisions);
}
}
int main(){
 std::puts("THREAD_ENGINE_BEGIN");std::fflush(stdout);
 auto serial=std::make_unique<Engine>(),parallel=std::make_unique<Engine>();
 auto expected=std::make_unique<Frame>(),actual=std::make_unique<Frame>();
 JoinedWorker worker;parallel->computeExecutor(&worker);
 unsigned frames=0,scenes=0;uint32_t rolling=2166136261u;
 for(unsigned mode=0;mode<3;++mode)for(unsigned scene=0;scene<Engine::sceneCountFor(Mode(mode));++scene){
  ++scenes;const uint32_t seed=0x31415926u+scene+mode*31;
  CHECK(worker.idle());CHECK(serial->select(Mode(mode),uint8_t(scene),seed));
  CHECK(parallel->select(Mode(mode),uint8_t(scene),seed));
  for(auto* game:{serial.get(),parallel.get()}){
   game->key(Key::Right,true);game->key(Key::Up,true);game->key(Key::Action,true);
   game->advance(16667);game->key(Key::Action,false);
   for(unsigned tick=1;tick<24;++tick)game->advance(16667);
   game->key(Key::Right,false);game->key(Key::Up,false);
   game->calm((scene&1)==0);
  }
  sameState(serial->status(),parallel->status());
  for(unsigned quality=0;quality<3;++quality)for(float alpha:{0.f,.375f,1.f}){
   serial->quality(Quality(quality));parallel->quality(Quality(quality));
   const auto state=parallel->status();
   expected->fill(0xbeef);actual->fill(0xbeef);
   CHECK(serial->beginFrame(alpha));CHECK(parallel->beginFrame(alpha));CHECK(worker.idle());
   CHECK(!parallel->nextScene());CHECK(!parallel->pause(true));
   parallel->advance(100000);parallel->step(Input{});sameState(state,parallel->status());
   Rows reference{serial.get(),expected->data()+2};renderRows(&reference,0,Height);
   Rows joined{parallel.get(),actual->data()+2};worker.forRows(Height,renderRows,&joined);
   CHECK(joined.covered.load()==Height&&reference.covered.load()==Height);
   CHECK(*expected==*actual);CHECK((*actual)[0]==0xbeef&&(*actual)[1]==0xbeef&&
                                (*actual)[Pixels+2]==0xbeef&&(*actual)[Pixels+3]==0xbeef);
   sameState(state,parallel->status());sameState(serial->status(),parallel->status());
   const auto a=serial->counters(),b=parallel->counters();
   CHECK(a.terrainSamples==b.terrainSamples&&a.spans==b.spans&&a.pixels==b.pixels&&a.faces==b.faces);
   for(unsigned pixel=2;pixel<Pixels+2;++pixel){rolling^=(*actual)[pixel];rolling*=16777619u;}
   serial->endFrame();parallel->endFrame();CHECK(worker.idle());++frames;
  }
  CHECK(parallel->restart()&&serial->restart());sameState(serial->status(),parallel->status());
 }
 CHECK(frames==scenes*9&&worker.calls>=frames&&worker.jobs()==worker.calls&&worker.distinctThread());
 parallel->computeExecutor(nullptr);
 std::printf("{\"result\":\"PASS\",\"checks\":%u,\"scenes\":%u,\"frame_pairs\":%u,"
             "\"joined_jobs\":%u,\"second_thread_jobs\":%u,\"pixel_hash\":%u,"
             "\"scope\":\"actual Engine, one persistent native std::thread, joined projection and disjoint row spans\","
             "\"physical_FreeRTOS_DMA\":\"NOT RUN\"}\n",
             checks,scenes,frames,worker.calls,worker.jobs(),rolling);
}
