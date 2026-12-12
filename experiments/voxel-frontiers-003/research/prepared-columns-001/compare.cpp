#include "reference/cavern/session.hpp"
#include "reference/cavern/fixtures.hpp"
#include "candidate/cavern/session.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <thread>
#include <vector>
namespace r=reference_tangents;
namespace c=candidate_tangents;
using Image=std::array<uint16_t,320*240>;
using Journal=std::array<uint8_t,64>;
static uint64_t checks=0,comparisons=0,hashAll=1469598103934665603ull;
#define CHECK(x) do{++checks;if(!(x)){std::cerr<<"FAIL "<<__LINE__<<": "<<#x<<"\n";std::abort();}}while(0)
struct Pair {r::cavern::Session a;c::cavern::Session b;};
struct Pose {Pair pair;std::string label;unsigned route,tick;float alpha;};
static void step(Pair& p,const r::Input& i){
 c::Input j;j.x=i.x;j.y=i.y;j.throttle=i.throttle;j.held=i.held;j.pressed=i.pressed;
 j.pointerDown=i.pointerDown;j.pointerPressed=i.pointerPressed;j.pointerX=i.pointerX;j.pointerY=i.pointerY;
 p.a.step(i);p.b.step(j);CHECK(p.a.game().stateHash()==p.b.game().stateHash());
}
static uint64_t hash(const Image& image){
 uint64_t h=1469598103934665603ull;
 for(auto pixel:image){h^=pixel&255;h*=1099511628211ull;h^=pixel>>8;h*=1099511628211ull;}
 return h;
}
struct Split final:visions::ComputeExecutor{
 void forRows(unsigned rows,Function fn,void* data) override{
  const unsigned n=(rows+1)/2;std::thread peer([=]{fn(data,n,rows);});fn(data,0,n);peer.join();
 }
};
struct Result{uint64_t projectionNs,rowsNs,frameHash;uint32_t steps;uint8_t maximum;};
template<class Session>
Result frame(Session& s,Image& image,float alpha,unsigned style,bool concurrent=false){
 const auto state=s.game().stateHash();Journal before{},after{};
 CHECK(s.save(before.data(),before.size()));
 Split split;
 const auto start=std::chrono::steady_clock::now();
 // style0 retains the original grid; style1 is uncached Gouraud;
 // style2 cached Gouraud; style3 cached Gouraud with both optional surfaces.
 CHECK(s.beginFrame(alpha,nullptr,nullptr,false,concurrent?&split:nullptr,style!=0,style!=1,4,style==3?3:0));
 const auto projected=std::chrono::steady_clock::now();
 for(int row=0;row<240;++row)s.renderRow(row,0,320,image.data()+row*320);
 const auto converted=std::chrono::steady_clock::now();
 const auto steps=s.game().frameSteps();const auto maximum=s.game().maxRaySteps();
 s.endFrame();CHECK(s.game().stateHash()==state);
 CHECK(s.save(after.data(),after.size())&&before==after);
 return {uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(projected-start).count()),
         uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(converted-projected).count()),
         hash(image),steps,maximum};
}
static void equal(const Image& a,const Image& b,const Result& x,const Result& y){
 CHECK(a==b&&x.steps==y.steps&&x.maximum==y.maximum);
 ++comparisons;hashAll^=x.frameHash;hashAll*=1099511628211ull;
}
int main(int argc,char** argv){
 CHECK(argc==3);const unsigned repeats=unsigned(std::stoul(argv[2]));
 std::ofstream poses(std::string(argv[1])+"/poses.csv"),trace(std::string(argv[1])+"/input-replay.csv");
 std::ofstream trials(std::string(argv[1])+"/trials.csv");
 CHECK(poses&&trace&&trials);
 poses<<"pose,label,route,tick,alpha,x,feet,z,heading,pitch,speed,restored,climbing,center_material,center_distance\n";
 trace<<"route,tick,x,y,throttle,held,pressed\n";
 trials<<"pose,repeat,order,variant,projection_ns,rows_rgb565_ns,frame_hash,ray_steps,hud_hidden\n";
 std::vector<Pose> samples;samples.reserve(300);
 bool closeWall=false,grazing=false,longView=false,ladder=false,restored=false;
 const auto capture=[&](Pair& p,const std::string& label,unsigned route,unsigned tick){
  CHECK(p.a.game().stateHash()==p.b.game().stateHash());
  auto status=p.a.game().status();const auto& pose=p.a.game().pose();
  auto center=p.a.game().ray(pose.x,pose.feet+1.35f,pose.z,std::sin(pose.heading),0,std::cos(pose.heading));
  const float alpha=.625f;
  poses<<std::setprecision(9)<<samples.size()<<","<<label<<","<<route<<","<<tick<<","<<alpha<<","
       <<pose.x<<","<<pose.feet<<","<<pose.z<<","<<pose.heading<<","<<pose.pitch<<","<<pose.speed<<","
       <<unsigned(p.a.game().restored())<<","<<p.a.game().climbing()<<","<<unsigned(center.material)<<","<<center.distance<<"\n";
  samples.push_back({p,label,route,tick,alpha});
 };
 for(unsigned route=0;route<3;++route){
  Pair p;r::cavern::fixtures::Pilot pilot;pilot.reset(route==0,route==1,route==2);
  uint8_t lastRestored=0;bool wasClimbing=false,complete=false;
  for(unsigned tick=0;tick<18000;++tick){
   auto status=p.a.game().status();const auto& pose=p.a.game().pose();
   auto hit=p.a.game().ray(pose.x,pose.feet+1.35f,pose.z,std::sin(pose.heading),0,std::cos(pose.heading));
   std::string named;
   if(!closeWall&&hit.hit&&hit.material==1&&hit.axis!=1&&hit.distance<1.5f){closeWall=true;named="close-blue-wall";}
   else if(!grazing&&hit.hit&&((hit.axis==0&&std::abs(std::sin(pose.heading))<.2f)||(hit.axis==2&&std::abs(std::cos(pose.heading))<.2f))){grazing=true;named="grazing-angle";}
   else if(!longView&&hit.distance>12){longView=true;named="long-view";}
   else if(!ladder&&p.a.game().climbing()){ladder=true;named="ladder-connector";}
   else if(p.a.game().restored()!=lastRestored){restored=true;named="restoring-room";}
   if(tick==0||tick%97==0||status.complete||!named.empty())
    capture(p,tick==0?"camp":!named.empty()?named:status.complete?"route-complete":"moving-route",route,tick);
   if(p.a.game().restored()!=lastRestored){
    Journal save{};CHECK(p.a.save(save.data(),save.size()));
    Pair imported;CHECK(imported.a.load(save.data(),save.size())&&imported.b.load(save.data(),save.size()));
    capture(imported,"restored-room-import",route,tick);
   }
   lastRestored=p.a.game().restored();wasClimbing=p.a.game().climbing();(void)wasClimbing;
   if(status.complete){complete=true;break;}
   auto input=pilot.next(status,p.a.game().climbing());
   trace<<route<<","<<tick<<","<<input.x<<","<<input.y<<","<<input.throttle<<","<<input.held<<","<<input.pressed<<"\n";
   step(p,input);
  }
  CHECK(complete);
 }
 // Deliberate ordinary-input wall approach and slow turn: no private pose writes.
 Pair wall;
 for(unsigned tick=0;tick<950;++tick){
  r::Input input;
  if(tick<800)input.y=1;else input.x=.45f;
  trace<<3<<","<<tick<<","<<input.x<<","<<input.y<<","<<input.throttle<<","<<input.held<<","<<input.pressed<<"\n";
  step(wall,input);
  if(tick==799||tick==900||tick==949)capture(wall,tick==799?"wall-approach":tick==900?"wall-grazing-turn":"moving-turn",3,tick);
 }
 Pair sweep;
 for(unsigned tick=0;tick<384;++tick){
  r::Input input;input.x=tick<192?.45f:-.6f;input.throttle=tick<192?1.f:-1.f;
  trace<<4<<","<<tick<<","<<input.x<<","<<input.y<<","<<input.throttle<<","<<input.held<<","<<input.pressed<<"\n";
  step(sweep,input);
  if(tick%23==0)capture(sweep,"pitch-yaw-sweep",4,tick);
 }
 CHECK(sweep.a.pause(true)&&sweep.b.pause(true));capture(sweep,"paused-menu",4,384);
 Image left{},right{};
 for(auto& pose:samples){
  for(unsigned style=0;style<4;++style){
   auto x=frame(pose.pair.a,left,pose.alpha,style),y=frame(pose.pair.b,right,pose.alpha,style);
   equal(left,right,x,y);
  }
 }
 // Four representative real worker splits compare independent final images.
 for(size_t i=0;i<samples.size();i+=std::max(size_t(1),samples.size()/4)){
  auto& p=samples[i];auto x=frame(p.pair.a,left,p.alpha,2,true),y=frame(p.pair.b,right,p.alpha,2,true);equal(left,right,x,y);
 }
 // Identical scene/alpha, alternating adjacent ABBA/BAAB. Timed work includes
 // prepare and row conversion in separate columns; correctness is never timed away.
 std::vector<size_t> measured;
 for(size_t i=0;i<samples.size();i+=std::max(size_t(1),samples.size()/32))measured.push_back(i);
 // Keep stratified route samples, and explicitly include every requested named
 // pose. Correctness coverage alone must not be described as timing coverage.
 const std::vector<std::string> requiredLabels={"camp","close-blue-wall","grazing-angle",
  "long-view","ladder-connector","restoring-room","restored-room-import",
  "moving-turn","wall-grazing-turn"};
 for(size_t i=0;i<samples.size();++i)
  if(std::find(requiredLabels.begin(),requiredLabels.end(),samples[i].label)!=requiredLabels.end())measured.push_back(i);
 std::sort(measured.begin(),measured.end());
 measured.erase(std::unique(measured.begin(),measured.end()),measured.end());
 for(size_t index:measured){
  for(unsigned hidden=0;hidden<2;++hidden){
   auto p=samples[index];
   if(p.pair.a.paused()){CHECK(p.pair.a.pause(false)&&p.pair.b.pause(false));}
   if(hidden){CHECK(p.pair.a.bootControl()&&p.pair.b.bootControl());}
   CHECK(p.pair.a.cleanView()==bool(hidden)&&p.pair.b.cleanView()==bool(hidden));
   for(unsigned warm=0;warm<2;++warm){frame(p.pair.a,left,p.alpha,2);frame(p.pair.b,right,p.alpha,2);}
   for(unsigned repeat=0;repeat<repeats;++repeat){
    const bool ba=(repeat+index)%2;
    for(unsigned n=0;n<4;++n){
     const bool opt=(n==0||n==3)?ba:!ba;
     const auto result=opt?frame(p.pair.b,right,p.alpha,2):frame(p.pair.a,left,p.alpha,2);
     trials<<index<<","<<repeat<<","<<(ba?"BAAB":"ABBA")<<","<<(opt?"candidate":"prepared-baseline")<<","
           <<result.projectionNs<<","<<result.rowsNs<<","<<result.frameHash<<","<<result.steps<<","<<hidden<<"\n";
    }
    CHECK(left==right);
   }
  }
 }
 std::cout<<"{\"result\":\"PASS\",\"poses\":"<<samples.size()<<",\"measured_poses\":"<<measured.size()
 <<",\"rgb565_comparisons\":"<<comparisons<<",\"compared_pixels\":"<<comparisons*76800
 <<",\"checks\":"<<checks<<",\"frame_identity\":"<<hashAll
 <<",\"host_projection_bytes\":{\"baseline\":"<<sizeof(r::cavern::Cavern::Projection)<<",\"candidate\":"<<sizeof(c::cavern::Cavern::Projection)<<"}"
 <<",\"named_route_witnesses\":{\"close_blue_wall\":"<<(closeWall?"true":"false")<<",\"grazing\":"<<(grazing?"true":"false")
 <<",\"long_view\":"<<(longView?"true":"false")<<",\"ladder\":"<<(ladder?"true":"false")<<",\"restoration\":"<<(restored?"true":"false")<<"}"
 <<",\"physical\":\"PHYSICAL NOT RUN\",\"scope\":\"actual prepared-ray production baseline; host elapsed projection and RGB565 rows, not CYD FPS\"}\n";
}

