// Independent old/new final RGB565 and ownership witness.
// The same file is compiled against two untouched source snapshots.
#include "cavern/session.hpp"
#include "cavern/fixtures.hpp"
#include "visions/compute.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <thread>
using namespace tangents;
using namespace tangents::cavern;
using Image=std::array<uint16_t,Width*Height>;
using Journal=std::array<uint8_t,Cavern::SaveBytes>;
static uint64_t checks=0,frames=0,callbacks=0;
#define CHECK(x) do{++checks;if(!(x)){std::cerr<<"FAIL line "<<__LINE__<<": "<<#x<<"\n";std::abort();}}while(0)
struct Threads final:visions::ComputeExecutor{
 uint64_t jobs=0;
 void forRows(unsigned rows,Function fn,void* ctx)override{
  CHECK(rows>0&&rows<=4);++jobs;
  const unsigned split=(rows+1)/2;
  std::thread peer([=]{fn(ctx,split,rows);});
  fn(ctx,0,split);peer.join();
 }
};
struct Acquire{
 Session& session;std::thread::id owner;unsigned calls=0;
 static void poll(void* ptr){
  auto& a=*static_cast<Acquire*>(ptr);++a.calls;++callbacks;
  CHECK(std::this_thread::get_id()==a.owner);
  CHECK(a.session.frameActive());
  const auto state=a.session.game().stateHash();
  a.session.pointer(true,220,150);
  a.session.key(Key::Up,true);
  a.session.advance(50000);
  CHECK(!a.session.pause(true));
  CHECK(a.session.game().stateHash()==state);
 }
};
struct Witness{uint32_t steps;uint8_t maximum;Journal journal;};
Witness capture(Session& s,Image& image,unsigned mode,float alpha,Threads& worker){
 const auto state=s.game().stateHash();
 Journal before{},after{};CHECK(s.save(before.data(),before.size()));
 Acquire acquire{s,std::this_thread::get_id()};
#if CANDIDATE_PATH
 Cavern::Projection projection;
 if(mode>=2){
  CHECK(s.beginBandedFrame(projection,alpha,Acquire::poll,&acquire,mode==3?&worker:nullptr));
  CHECK(!s.projectionComplete());
  uint16_t sentinel=0xa55a;s.renderRow(239,0,1,&sentinel);CHECK(sentinel==0xa55a);
  int next=0;
  for(int end=1;next<Height;end=std::min(Height,end+31)){
   CHECK(s.projectDisplayRowsThrough(end));
   for(int row=next;row<end;++row)s.renderRow(row,0,Width,image.data()+row*Width);
   next=end;
  }
  CHECK(s.projectionComplete());
 }else{
  CHECK(s.beginFrame(alpha,Acquire::poll,&acquire,mode==1?&worker:nullptr));
  for(int row=0;row<Height;++row)s.renderRow(row,0,Width,image.data()+row*Width);
 }
#else
 (void)mode;(void)worker;
 CHECK(s.beginFrame(alpha,Acquire::poll,&acquire));
 for(int row=0;row<Height;++row)s.renderRow(row,0,Width,image.data()+row*Width);
#endif
 CHECK(acquire.calls==30);
 CHECK(!s.load(before.data(),before.size()));
 CHECK(s.save(after.data(),after.size())&&before==after);
 CHECK(s.game().stateHash()==state);
 Witness result{s.game().frameSteps(),s.game().maxRaySteps(),before};
 s.endFrame();CHECK(!s.frameActive());
 return result;
}
static void emit(Session& s,std::ofstream& output,Threads& worker,float alpha){
 Image original{},other{};
 auto a=capture(s,original,0,alpha,worker);
#if CANDIDATE_PATH
 for(unsigned mode=1;mode<4;++mode){
  auto b=capture(s,other,mode,alpha,worker);
  CHECK(original==other&&a.steps==b.steps&&a.maximum==b.maximum&&a.journal==b.journal);
 }
#endif
 output.write(reinterpret_cast<const char*>(original.data()),sizeof(original));
 output.write(reinterpret_cast<const char*>(&a.steps),sizeof(a.steps));
 output.write(reinterpret_cast<const char*>(&a.maximum),sizeof(a.maximum));
 output.write(reinterpret_cast<const char*>(a.journal.data()),a.journal.size());
 CHECK(bool(output));++frames;
 // Check the HUD-free core rows independently of the Session overlay.
 Image raw{};
 for(int row=0;row<Height;++row)s.game().renderRow(row,0,Width,raw.data()+row*Width);
 output.write(reinterpret_cast<const char*>(raw.data()),sizeof(raw));CHECK(bool(output));
}
int main(int argc,char** argv){
 CHECK(argc==2);std::ofstream out(argv[1],std::ios::binary);CHECK(bool(out));
 Threads worker;unsigned completed=0,restored=0,climbing=0;
 for(unsigned route=0;route<3;++route){
  Session s;fixtures::Pilot pilot;pilot.reset(route==0,route==1,route==2);
  for(unsigned tick=0;tick<18000;++tick){
   const auto status=s.game().status();
   if(tick%61==0||status.complete){
    emit(s,out,worker,tick%2?.3125f:.875f);
    restored+=s.game().restored()!=0;climbing+=s.game().climbing();
   }
   if(status.complete){++completed;break;}
   s.step(pilot.next(status,s.game().climbing()));
  }
 }
 CHECK(completed==3&&restored>0&&climbing>0);
 // Stationary yaw/pitch sweeps exercise grazing/near-zero directions and the
 // original HUD, paused menu, and restored-room import at mixed interpolation.
 Session sweep;
 for(unsigned tick=0;tick<768;++tick){
  Input input;input.x=tick%192<96?.73f:-.37f;input.throttle=tick%256<128?1.f:-1.f;
  sweep.step(input);
  if(tick%17==0)emit(sweep,out,worker,float(tick%9)/8.f);
 }
 CHECK(sweep.pause(true));emit(sweep,out,worker,0);
 CHECK(sweep.pause(false));Journal journal{};CHECK(sweep.save(journal.data(),journal.size()));
 Session imported;CHECK(imported.load(journal.data(),journal.size()));emit(imported,out,worker,1);
#if CANDIDATE_PATH
 Session cancelled;Cavern::Projection partial;
 CHECK(cancelled.beginBandedFrame(partial,1));
 CHECK(!cancelled.projectDisplayRowsThrough(-1));
 CHECK(!cancelled.projectDisplayRowsThrough(Height+1));
 CHECK(cancelled.projectDisplayRowsThrough(1)&&!cancelled.projectionComplete());
 cancelled.endFrame();CHECK(cancelled.beginFrame(1));cancelled.endFrame();
#endif
 out.close();CHECK(bool(out));
 std::cout<<"{\"result\":\"PASS\",\"frames\":"<<frames<<",\"checks\":"<<checks
 <<",\"caller_acquisition_callbacks\":"<<callbacks<<",\"concurrent_jobs\":"<<worker.jobs
 <<",\"routes\":3,\"restored_samples\":"<<restored<<",\"climbing_samples\":"<<climbing
 <<",\"classification\":\"native witness\",\"physical\":\"PHYSICAL NOT RUN\"}\n";
}

