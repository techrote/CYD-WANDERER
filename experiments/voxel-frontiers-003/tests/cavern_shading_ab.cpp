#include "../cavern/fixtures.hpp"
#include "../cavern/session.hpp"
#include <array>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <vector>

using namespace tangents;
using namespace tangents::cavern;
namespace {
using Clock=std::chrono::steady_clock;
struct Captured {
 uint64_t hash=14695981039346656037ULL;
 uint32_t steps, callbacks;
 uint8_t maxSteps;
 double us;
};
using Pixels=std::array<uint16_t,Width*Height>;
Captured capture(Session& s,Pixels& pixels,bool flat) {
 uint32_t callbacks=0;
 const auto count=[](void* arg){++*static_cast<uint32_t*>(arg);};
 const auto start=Clock::now();
#ifdef ROOF_REFERENCE
 (void)flat;
 assert(s.beginFrame(.625f,count,&callbacks));
#else
 assert(s.beginFrame(.625f,count,&callbacks,flat));
#endif
 const auto end=Clock::now();
 Captured out{};out.us=std::chrono::duration<double,std::micro>(end-start).count();
 out.steps=s.game().frameSteps();out.maxSteps=s.game().maxRaySteps();out.callbacks=callbacks;
 for(int y=0;y<Height;++y)s.game().renderRow(y,0,Width,pixels.data()+y*Width);
 for(const auto v:pixels){out.hash^=v;out.hash*=1099511628211ULL;}
 s.endFrame();
 assert(out.callbacks==30);
 return out;
}
}
int main(){
 Pixels a{},b{};unsigned scenes=0,poses=0;
 std::puts("route,tick,state,grid_hash,flat_hash,ray_steps,max_steps,callbacks,changed_pixels,grid_us,flat_us,grid_repeat_us,flat_repeat_us");
 for(unsigned route=0;route<3;++route){
  Session s; fixtures::Pilot pilot;pilot.reset(route==0,route==1,route==2);
  for(unsigned tick=0;tick<11000;++tick){
   const auto status=s.game().status();
   if(tick%31==0||status.complete) {
    std::array<uint8_t,Cavern::SaveBytes> before{},after{};
    assert(s.save(before.data(),before.size()));
    const auto state=s.game().stateHash();
    Captured grid{},flat{},grid2{},flat2{};
    if(poses%2==0){
     grid=capture(s,a,false);flat=capture(s,b,true);
     flat2=capture(s,b,true);grid2=capture(s,a,false);
    }else{
     flat=capture(s,b,true);grid=capture(s,a,false);
     grid2=capture(s,a,false);flat2=capture(s,b,true);
    }
    assert(grid.hash==grid2.hash && flat.hash==flat2.hash);
    assert(grid.steps==flat.steps&&grid.maxSteps==flat.maxSteps&&grid.callbacks==flat.callbacks);
    assert(s.game().stateHash()==state);
    assert(s.save(after.data(),after.size())&&before==after);
    unsigned changed=0;for(size_t i=0;i<a.size();++i)changed+=a[i]!=b[i];
    std::printf("%u,%u,%u,%016llx,%016llx,%u,%u,%u,%u,%.3f,%.3f,%.3f,%.3f\n",route,tick,unsigned(state),
     (unsigned long long)grid.hash,(unsigned long long)flat.hash,grid.steps,unsigned(grid.maxSteps),grid.callbacks,
     changed,grid.us,flat.us,grid2.us,flat2.us);
    ++poses;
   }
   if(status.complete){++scenes;break;}
   s.step(pilot.next(status,s.game().climbing()));
  }
 }
 assert(scenes==3 && poses>150);
}
