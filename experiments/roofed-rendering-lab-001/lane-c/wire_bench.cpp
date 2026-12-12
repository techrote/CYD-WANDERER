#include "../shared/workloads.hpp"
#include <array>
#include <chrono>
#include <fstream>
#include <iostream>
using namespace rooflab;
using Clock=std::chrono::steady_clock;
static volatile uint64_t escaped=0;
static void nativeThenSwap(const Session& s,unsigned y,uint16_t* out){
 for(unsigned k=y;k<y+8;++k)s.renderRow(k,0,320,out+(k-y)*320);
 for(unsigned i=0;i<2560;++i)out[i]=uint16_t((out[i]<<8)|(out[i]>>8));
}
static void directWire(const Session& s,unsigned y,uint16_t* out){for(unsigned k=y;k<y+8;++k)s.renderWireRow(k,0,320,out+(k-y)*320);}
int main(int argc,char** argv){try{
 require(argc==2,"pass output CSV path");std::ofstream out(argv[1]);require(out.good(),"CSV unavailable");
 out<<"scene,view,geometry,hud,group,order,reference_conversion_swap_us,candidate_wire_conversion_us,ratio\n";
 constexpr unsigned warmup=8,groups=32,repetitions=32;
 std::array<uint16_t,2560> reference{},candidate{};
 unsigned casesRun=0;
 constexpr unsigned farView=Cavern::ShapeLab?6u:Cavern::LongForest?5u:3u;
 for(unsigned view:{0u,farView})
 for(unsigned geometry=0;geometry<(Cavern::CrystalRun?4u:Cavern::ShapeLab?3u:1u);++geometry)
 for(bool hud:{false,true}){
  Case c;c.view=view;c.geometry=geometry;c.hud=hud;c.range=Cavern::ShapeLab?128:Cavern::LongForest?96:48;
  Session s;configure(s,c);Cavern::Projection f;
  require(s.beginBandedFrame(f,1,nullptr,nullptr,false,nullptr,true,true,4,Cavern::SurfaceReworked,-1,Cavern::Raster::Native),"begin frame");
  std::array<double,groups> a{},b{};
  for(unsigned y=0;y<240;y+=8){
   require(s.projectDisplayRowsThrough(y+8),"projection failed");
   for(unsigned w=0;w<warmup;++w){nativeThenSwap(s,y,reference.data());directWire(s,y,candidate.data());}
   for(unsigned g=0;g<groups;++g){
    // Matched repeated ABBA, then BAAB; two executions of each implementation
    // per group share this exact prepared indexed strip and camera/scene.
    const unsigned order[2][4]={{0,1,1,0},{1,0,0,1}};
    for(unsigned step:order[g&1]){
     const auto start=Clock::now();
     // A ~1us strip is too short for a single host sample. Retain all groups,
     // but amortize clock overhead over a declared fixed 32-strip batch.
     for(unsigned repeat=0;repeat<repetitions;++repeat)
      if(step)directWire(s,y,candidate.data());else nativeThenSwap(s,y,reference.data());
     const auto elapsed=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
     (step?b[g]:a[g])+=elapsed*(.5/repetitions);
     require(reference==candidate,"wire mismatch in measured path");
     escaped=escaped+candidate[(g*37+y)%candidate.size()];
    }
   }
  }
  s.endFrame();
  for(unsigned g=0;g<groups;++g)out<<sceneName()<<','<<view<<','<<geometry<<','<<hud<<','<<g<<','<<(g&1?"BAAB":"ABBA")<<','<<a[g]<<','<<b[g]<<','<<b[g]/a[g]<<'\n';
  ++casesRun;
 }
 std::cout<<"{\"cases\":"<<casesRun<<",\"paired_groups_per_case\":"<<groups<<",\"warmup_per_strip\":"<<warmup<<",\"strip_repetitions_per_timed_batch\":"<<repetitions<<",\"scope\":\"host repeated conversion of identical prepared native strips; excludes projection and SPI\",\"physical_run\":false,\"escape\":"<<escaped<<"}\n";
 return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}}
