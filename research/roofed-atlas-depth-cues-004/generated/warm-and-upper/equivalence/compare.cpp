#include "reference/cavern.hpp"
#include "candidate/cavern.hpp"
#include "fixtures.hpp"
#include <array>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <cmath>
#include <memory>
using namespace tangents;
using Reference=reference_tangents::cavern_reference::Cavern;
using Candidate=cavern_candidate::Cavern;
using Frame=std::array<uint16_t,Width*Height>;
using Clock=std::chrono::steady_clock;
unsigned frames=0,ticks=0,callbacks=0;uint64_t pixels=0,changedPixels=0;unsigned changedFrames=0;
reference_tangents::Input referenceInput(const Input& value){
 reference_tangents::Input out;out.x=value.x;out.y=value.y;out.throttle=value.throttle;
 out.held=value.held;out.pressed=value.pressed;return out;
}
void check(bool v,const char* m){if(!v){std::cerr<<"FAIL "<<m<<'\n';std::exit(1);}}
void service(void* p){++*static_cast<unsigned*>(p);}
template<class Game> void draw(Game& g,Frame& frame){for(int y=0;y<Height;++y)g.renderRow(y,0,Width,frame.data()+y*Width);}
template<class Game> double timed(Game& g,float alpha){auto start=Clock::now();g.prepare(alpha);return std::chrono::duration<double,std::micro>(Clock::now()-start).count();}
void frame(Reference& r,Candidate& c,float alpha,std::ofstream& csv,int route,unsigned tick){
 Frame a{},b{};unsigned first=0,second=0;const auto authority=r.stateHash();
 r.prepare(alpha,service,&first);c.prepare(alpha,service,&second);draw(r,a);draw(c,b);
 unsigned differences=0;for(size_t i=0;i<a.size();++i)differences+=a[i]!=b[i];changedPixels+=differences;changedFrames+=differences!=0;check(r.stateHash()==authority&&c.stateHash()==authority,"simulation authority unchanged");
 check(r.frameSteps()==c.frameSteps()&&r.maxRaySteps()==c.maxRaySteps(),"exact ray-work population");
 check(first==30&&second==30,"same bounded callback population");
 callbacks+=first+second;pixels+=a.size();++frames;
 // Alternate ABBA/BAAB in adjacent blocks at the exact same pose and alpha.
 if(frames%3==0){double value[4];const bool reverse=(frames/3)&1;
  for(unsigned n=0;n<4;++n){const bool reference=(n==0||n==3)^reverse;value[n]=reference?timed(r,alpha):timed(c,alpha);}
  const double ref=reverse?(value[1]+value[2])*.5:(value[0]+value[3])*.5;
  const double cand=reverse?(value[0]+value[3])*.5:(value[1]+value[2])*.5;
  const auto s=r.status();csv<<frames<<','<<route<<','<<tick<<','<<alpha<<','<<s.x<<','<<s.y<<','<<s.z<<','<<s.heading<<','<<s.pitch<<','<<r.frameSteps()<<','<<unsigned(r.maxRaySteps())<<','<<reverse<<','<<ref<<','<<cand<<','<<cand/ref<<'\n';
 }
}
int main(int argc,char**argv){check(sizeof(Reference)==sizeof(Candidate),"no persistent mode growth");std::ofstream csv(argc>1?argv[1]:"trials.csv");csv<<std::setprecision(10)<<"frame,route,tick,alpha,x,y,z,heading,pitch,ray_steps,max_ray_steps,baab,reference_us,candidate_us,ratio\n";
 for(unsigned route=0;route<3;++route){auto r=std::make_unique<Reference>();auto c=std::make_unique<Candidate>();r->reset();c->reset();cavern::fixtures::Pilot pilot;pilot.reset(true,route==1,route==2);unsigned tick=0;
  for(;tick<15000&&!r->status().complete;++tick){const auto in=pilot.next(c->status(),c->climbing());r->tick(referenceInput(in));c->tick(in);++ticks;check(r->stateHash()==c->stateHash(),"matched ordinary route state");
   if(tick%32==0||r->status().complete)for(float alpha:{0.f,.37f,1.f})frame(*r,*c,alpha,csv,route,tick);
  }
  check(r->status().complete&&c->status().complete,"ordinary route completes");
  std::cerr<<"route "<<route<<" ticks "<<tick<<'\n';
  // Full turns and both pitch limits through ordinary braked controls.
  for(unsigned n=0;n<960;++n){Input in;in.x=n<480?1:-1;in.throttle=(n/240)%2?1:-1;in.held=Brake;r->tick(referenceInput(in));c->tick(in);++ticks;
   if(n%16==0)for(float alpha:{0.f,.37f,1.f})frame(*r,*c,alpha,csv,route+3,n);
  }
 }
 std::cout<<"{\"result\":\"PASS\",\"compared_frames\":"<<frames<<",\"compared_pixels\":"<<pixels<<",\"changed_pixels\":"<<changedPixels<<",\"changed_frames\":"<<changedFrames<<",\"ordinary_ticks\":"<<ticks<<",\"service_callbacks\":"<<callbacks<<",\"reference_bytes\":"<<sizeof(Reference)<<",\"candidate_bytes\":"<<sizeof(Candidate)<<",\"physical_fps\":\"NOT MEASURED\"}\n";
}
