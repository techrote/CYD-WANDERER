#include "../cavern/fixtures.hpp"
#include "../cavern/session.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <thread>
using namespace tangents;
using namespace tangents::cavern;

struct Split final:visions::ComputeExecutor{
 unsigned calls=0;
 bool concurrent=true;
 void forRows(unsigned rows,Function f,void* context) override{
  assert(rows==4);++calls;
  if(concurrent){
   std::thread worker([=]{f(context,2,4);});
   f(context,0,2);worker.join();
  }else {f(context,2,4);f(context,0,2);}
 }
};

struct Service{
 Session& s;std::thread::id owner;unsigned calls=0;
 static void poll(void* data){
  auto& self=*static_cast<Service*>(data);
  assert(std::this_thread::get_id()==self.owner&&self.s.frameActive());
  ++self.calls;
  // This models an invalid attempt to dispatch input from service. The
  // production service only acquires; a frame must fence mutation anyway.
  self.s.advance(100000);
  self.s.pointer(true,150,100);self.s.pointer(false,150,100);
  assert(!self.s.pause(true));
 }
};

using Image=std::array<uint16_t,Width*Height>;
struct Witness {uint32_t steps;uint8_t maximum;};
Witness get(Session& s,Image& image,bool flat,float alpha,Split* split){
 Service service{s,std::this_thread::get_id()};
 const auto oldCalls=split?split->calls:0;
 const auto oldHash=s.game().stateHash();
 assert(s.beginFrame(alpha,Service::poll,&service,flat,split));
 assert(service.calls==30);
 if(split)assert(split->calls-oldCalls==30);
 for(int y=0;y<Height;++y)s.renderRow(y,0,Width,image.data()+y*Width);
 const Witness w{s.game().frameSteps(),s.game().maxRaySteps()};
 assert(w.steps<=1843200&&w.maximum<=96);
 s.endFrame();
 assert(s.game().stateHash()==oldHash);
 return w;
}
int main(){
 Image a{},b{};
 Split split;
 unsigned count=0,completed=0;
 for(unsigned route=0;route<3;++route){
  Session s;fixtures::Pilot pilot;pilot.reset(route==0,route==1,route==2);
  for(unsigned tick=0;tick<11000;++tick){
   const auto status=s.game().status();
   if(tick%31==0||status.complete){
    std::array<uint8_t,Cavern::SaveBytes> before{},after{};
    assert(s.save(before.data(),before.size()));
    for(unsigned flat=0;flat<2;++flat){
     const float alpha=tick%2?.625f:.25f;
     const auto x=get(s,a,flat,alpha,nullptr);
     split.concurrent=true;const auto y=get(s,b,flat,alpha,&split);
     assert(a==b&&x.steps==y.steps&&x.maximum==y.maximum);
     if(tick%2==0){split.concurrent=false;const auto z=get(s,b,flat,alpha,&split);
      assert(a==b&&x.steps==z.steps&&x.maximum==z.maximum);}
     ++count;
    }
    assert(s.save(after.data(),after.size())&&before==after);
   }
   if(status.complete){++completed;break;}
   s.step(pilot.next(status,s.game().climbing()));
  }
 }
 assert(completed==3&&count>300);
 std::printf("Exact RGB565, ray counts, 30 caller service points and unchanged journal/state: %u serial/concurrent cases; 3 completed routes; %u four-row jobs total.\n",count,split.calls);
}
