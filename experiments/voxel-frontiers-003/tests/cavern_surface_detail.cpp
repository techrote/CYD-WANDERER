#include "../cavern/fixtures.hpp"
#include "../cavern/session.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <thread>
using namespace tangents;
using namespace tangents::cavern;
using Image=std::array<uint16_t,Width*Height>;
struct Split final:visions::ComputeExecutor{
 void forRows(unsigned n,Function f,void* p)override{
  std::thread w([=]{f(p,n/2,n);});f(p,0,n/2);w.join();
 }
};
static uint64_t resetLightingKey=0xcbf29ce484222325ULL;
void grab(Session& s,Image& img,unsigned mode,bool vertex=true,visions::ComputeExecutor* c=nullptr,unsigned rows=4){
#if defined(SURFACE_BASELINE)
 assert(mode==0);
 assert(s.beginFrame(1,nullptr,nullptr,false,c,vertex,true,rows));
#else
 assert(s.beginFrame(1,nullptr,nullptr,false,c,vertex,true,rows,uint8_t(mode)));
#endif
 for(int y=0;y<Height;++y)s.game().renderRow(y,0,Width,img.data()+y*Width);
 s.endFrame();
}
void hash(const Image& img){
 for(auto rgb:img) {resetLightingKey=(resetLightingKey^uint8_t(rgb))*1099511628211ULL;resetLightingKey=(resetLightingKey^(rgb>>8))*1099511628211ULL;}
}
void write(const char* path,const std::array<std::array<Image,4>,3>& samples){
 if(!path)return;
 auto* f=std::fopen(path,"wb");assert(f);
 std::fprintf(f,"P6\n%d %d\n255\n",Width*4,Height*3);
 for(const auto& scene:samples)for(int y=0;y<Height;++y)for(const auto& img:scene)for(int x=0;x<Width;++x){
  const auto v=img[y*Width+x];const unsigned char rgb[]={uint8_t((v>>11)*255/31),uint8_t(((v>>5)&63)*255/63),uint8_t((v&31)*255/31)};
  std::fwrite(rgb,1,3,f);
 }
 std::fclose(f);
}
int main(int argc,char** argv){
 Image base{},grid{},test{},other{};
 unsigned frames=0,complete=0,ladderSamples=0,marks[4]{},capture=0;
 static std::array<std::array<Image,4>,3> samples;
 Split split;
 for(unsigned route=0;route<3;++route){
  Session s;fixtures::Pilot pilot;pilot.reset(route==0,route==1,route==2);
  for(unsigned tick=0;tick<11000;++tick){
   const auto status=s.game().status();
   if(tick%93==0||status.complete){
    std::array<uint8_t,Cavern::SaveBytes> before{},after{};
    assert(s.save(before.data(),before.size()));
    const auto h=s.game().stateHash();
    grab(s,base,0);hash(base);const auto steps=s.game().frameSteps();const auto max=s.game().maxRaySteps();
    grab(s,grid,0,false);hash(grid);
#if !defined(SURFACE_BASELINE)
    if(route==0 && capture<3 &&
       ((capture==0&&tick==0)||(capture==1&&status.x>18&&status.y>=5)||
        (capture==2&&status.x>22&&status.z>21&&status.y<2))){
      for(unsigned mode=0;mode<4;++mode)grab(s,samples[capture][mode],mode);
      ++capture;
    }
    for(unsigned mode=1;mode<4;++mode){
     grab(s,test,mode);
     assert(s.game().frameSteps()==steps&&s.game().maxRaySteps()==max);
     marks[mode]+=test!=base;
     if(mode==3){
      grab(s,other,mode,true,&split,8);assert(other==test);
      // Independent 005 DDA witness for unchanged pixels on every first-hit
      // ladder/instrument cell. Compare with the exact same rendered pose.
      const auto p=s.game().pose();
      const float sh=std::sin(p.heading),ch=std::cos(p.heading),sp=std::sin(p.pitch),cp=std::cos(p.pitch);
      for(int y=0;y<Cavern::RenderHeight;++y)for(int x=0;x<Cavern::RenderWidth;++x){
       const float v=(Cavern::RenderHeight*.5f-y-.5f)/110.f,u=(x+.5f-Cavern::RenderWidth*.5f)/110.f;
       const float f=cp-v*sp,dy=sp+v*cp;
       const auto hit=s.game().ray(p.x,p.feet+1.35f,p.z,sh*f+ch*u,dy,ch*f-sh*u);
       if(hit.hit&&hit.material==6){assert(test[y*2*Width+x*2]==base[y*2*Width+x*2]);++ladderSamples;}
      }
     }
    }
    grab(s,test,3,false);assert(test==grid);
    grab(s,test,0);assert(test==base);
#endif
    assert(s.save(after.data(),after.size())&&before==after&&s.game().stateHash()==h);
    ++frames;
   }
   if(status.complete){++complete;break;}
   s.step(pilot.next(status,s.game().climbing()));
  }
 }
 assert(complete==3);
 std::printf("%u route poses; stock grid/vertex RGB565 sequence %016llx; Cavern %zu bytes.\n",frames,(unsigned long long)resetLightingKey,sizeof(Cavern));
#if !defined(SURFACE_BASELINE)
 assert(capture==3&&ladderSamples>1000&&marks[1]>100&&marks[2]>100&&marks[3]>100);
 std::printf("Changed poses masks/lighting/combined %u/%u/%u; %u preserved material-6 hits; combined split exact; geometry/save/ray counters unchanged.\n",marks[1],marks[2],marks[3],ladderSamples);
 write(argc>1?argv[1]:nullptr,samples);
 using Clock=std::chrono::steady_clock;
 Session s;std::array<std::array<double,7>,4> us{};
 for(unsigned mode=0;mode<4;++mode)grab(s,test,mode);
 for(unsigned run=0;run<7;++run)for(unsigned i=0;i<4;++i){
  const unsigned mode=(i+run)%4;
  const auto start=Clock::now();
  for(unsigned j=0;j<32;++j){assert(s.beginFrame(1,nullptr,nullptr,false,nullptr,true,true,4,uint8_t(mode)));s.endFrame();}
  us[mode][run]=std::chrono::duration<double,std::micro>(Clock::now()-start).count()/32.;
 }
 for(auto& mode:us){std::sort(mode.begin(),mode.end());std::printf("%.1f ",mode[3]);}
 std::puts("median native µs/frame (005-style, masks, lights, combined; one static camp pose; no LCD).");
#endif
}
