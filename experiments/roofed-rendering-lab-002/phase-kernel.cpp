// Host-only whole-batch phase probes and actual scalar-suffix material trace.
// Never claim these isolated memory/compute timings sum to device wall time.
#include "../roofed-rendering-lab-001/shared/workloads.hpp"
#include "cavern/ray_setup_lab.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
using namespace rooflab;
using Clock=std::chrono::steady_clock;
namespace fs=std::filesystem;
using tangents::clamp;
using tangents::cavern::raylab::axis;
constexpr unsigned W=320,H=240,N=W*H;
#if defined(CAVERN_LAB_HOST_TRACE)
namespace tangents::cavern::raylab {
static std::vector<uint32_t>* trace=nullptr;
void traceMaterial(unsigned index,int y){
 if(trace){
  if(index>=65536||y<0||y>=Cavern::SizeY)throw std::runtime_error("trace address outside packed volume");
  trace->push_back(index|(unsigned(y)<<16));
 }
}
}
#endif
static volatile uint64_t sink=0;
struct Dir{float dx,dy,dz;};
struct Setup{float tx,nx,tz,nz;};
struct Hit{Cavern::RayHit value;unsigned checks;};
struct Data{
 std::array<Cavern::RayY,H> rows{};
 std::vector<Dir> dirs=std::vector<Dir>(N);
 std::vector<Setup> setup=std::vector<Setup>(N);
 std::vector<Hit> hits=std::vector<Hit>(N);
 std::vector<uint8_t> colors=std::vector<uint8_t>(N),oracle=std::vector<uint8_t>(N);
 std::vector<uint32_t> trace;
};
static void directions(Data& a,const Cavern::Projection& f){
 for(unsigned y=0;y<H;++y){
  const float v=(120.f-y-.5f)/220.f,fw=f.cp_-v*f.sp_,dy=f.sp_+v*f.cp_;
  for(unsigned x=0;x<W;++x){const float u=(x+.5f-160.f)/220.f;a.dirs[y*W+x]={f.sh_*fw+f.ch_*u,dy,f.ch_*fw-f.sh_*u};}
 }
}
static void rows(Data& a,const Cavern::Projection& f){
 for(unsigned y=0;y<H;++y){
  const float v=(120.f-y-.5f)/220.f,dy=f.sp_+v*f.cp_;auto& row=a.rows[y];
  row.dy=dy;row.step=dy>=0?1:-1;axis(dy,f.origin_.low[1],f.origin_.high[1],row.delta,row.next);
 }
}
static void reciprocals(Data& a,const Cavern::Projection& f){
 for(unsigned i=0;i<N;++i){
  const auto& d=a.dirs[i];auto& h=a.setup[i];
  axis(d.dx,f.origin_.low[0],f.origin_.high[0],h.tx,h.nx);
  axis(d.dz,f.origin_.low[2],f.origin_.high[2],h.tz,h.nz);
 }
}
static void traversal(Data& a,const Cavern& c,const Cavern::Projection& f){
 for(unsigned y=0;y<H;++y)for(unsigned x=0;x<W;++x){
  const unsigned i=y*W+x;const auto& d=a.dirs[i];unsigned checks=0;
  const auto h=c.rayPrepared(f.origin_,a.rows[y],d.dx,d.dz,float(f.limit_),f.geometry_,checks);
  a.hits[i]={h,checks};
 }
}
static void shading(Data& a,const Cavern& c,const Cavern::Projection& f){
 for(unsigned i=0;i<N;++i){
  const auto& h=a.hits[i].value;const auto& d=a.dirs[i];
  const bool gouraud=h.hit&&(h.material!=6||Cavern::LongForest)&&h.steps;
  uint8_t color=gouraud?c.shadeSurfaceVertexLit(h,f.x_,f.eye_,f.z_,d.dx,d.dy,d.dz,true,Cavern::SurfaceReworked):c.rayColor(h,f.x_,f.eye_,f.z_,d.dx,d.dy,d.dz);
  if constexpr(Cavern::ShapeLab)if(h.diagonal&&(color&7)<7)++color;
  if constexpr(Cavern::NightForest){
   constexpr int fade=5;
   if(!h.hit){
    color=uint8_t(clamp(int(6-d.dy*7.f),0,7));
    if(d.dx>0&&!Cavern::CrystalRun){
     const float m=d.dz-.22f*d.dx,n=d.dy-.41f*d.dx,rad=m*m+n*n,scale=d.dx*d.dx;
     if(rad<.0013f*scale)color=16;else if(rad<.0026f*scale)color=17;
    }
   }else if(h.distance>float(f.limit_-fade))color=uint8_t(8+clamp(int((h.distance-(f.limit_-fade))*8.f/fade),0,7));
  }
  a.colors[i]=color;
 }
}
static uint64_t materialReplay(const Data& a,const Cavern& c){
 uint64_t sum=0;
 for(uint32_t packed:a.trace){
  const unsigned index=packed&65535u;const int y=int(packed>>16);
  if constexpr(Cavern::LongForest)sum+=c.columnMaterial(index,y);
  else sum+=uint8_t((c.cells_[index/2]>>((index&1)*4))&15);
 }
 return sum;
}
static void validateTrace(const Data& a){
 for(uint32_t v:a.trace){
  const unsigned index=v&65535u,y=v>>16;
  require(y<Cavern::SizeY&&index<unsigned(Cavern::LongForest?Cavern::SizeX*Cavern::SizeZ:Cavern::SizeX*Cavern::SizeY*Cavern::SizeZ),"invalid trace read");
 }
}
static void writeTrace(const fs::path& p,const std::vector<uint32_t>& trace){
 std::ofstream f(p,std::ios::binary);f.write(reinterpret_cast<const char*>(trace.data()),std::streamsize(trace.size()*4));require(f.good(),"trace write");
}
static void readTrace(const fs::path& p,std::vector<uint32_t>& trace){
 const auto bytes=fs::file_size(p);require(bytes%4==0&&bytes<=uint64_t(N)*Cavern::MaxSteps*4,"trace size");
 trace.resize(bytes/4);std::ifstream f(p,std::ios::binary);f.read(reinterpret_cast<char*>(trace.data()),std::streamsize(bytes));require(f.good(),"trace read");
}
static uint64_t traceHash(const Data& d){uint64_t hash=14695981039346656037ull;fnv(hash,d.trace.data(),d.trace.size()*4);return hash;}
int main(int argc,char** argv){try{
 fs::path out,traceDir;unsigned which=0,warmup=2,repeats=3;
 for(int i=1;i<argc;++i){const std::string arg=argv[i];require(i+1<argc,"incomplete argument");
  if(arg=="--out")out=argv[++i];else if(arg=="--trace-dir")traceDir=argv[++i];else if(arg=="--case")which=unsigned(std::stoul(argv[++i]));else if(arg=="--warmup")warmup=unsigned(std::stoul(argv[++i]));else if(arg=="--repeats")repeats=unsigned(std::stoul(argv[++i]));else throw std::runtime_error("unknown option");
 }
 require(!out.empty()&&!traceDir.empty()&&repeats>0,"output and trace directories required");fs::create_directories(out);fs::create_directories(traceDir);
 const auto population=cases(true);require(which<population.size(),"case outside smoke population");
 const auto& test=population[which];Session s;configure(s,test);auto& c=s.game_;Data a;
 const auto state=c.stateHash();const auto scene=sceneHash(c),save=saveHash(c);Cavern::Projection f;
 require(s.beginBandedFrame(f,test.alpha,nullptr,nullptr,false,nullptr,true,true,4,Cavern::SurfaceReworked,-1,Cavern::Raster::Native),"native frame rejected");
 require(f.valid_&&f.width_==W&&f.height_==H,"bad frame");
#if defined(CAVERN_LAB_HOST_TRACE)
 a.trace.reserve(N*20);tangents::cavern::raylab::trace=&a.trace;
#endif
 for(unsigned y=0;y<H;y+=8){
  require(s.projectDisplayRowsThrough(y+8),"strip incomplete");
  for(unsigned row=y;row<y+8;++row)std::copy(c.image_+(row%8)*W,c.image_+(row%8+1)*W,a.oracle.data()+row*W);
 }
#if defined(CAVERN_LAB_HOST_TRACE)
 tangents::cavern::raylab::trace=nullptr;
#endif
 const auto steps=c.frameSteps(),checks=c.shapeChecks(),skips=c.emptySkipped();
 require(s.projectionComplete(),"incomplete frame");s.endFrame();
 require(c.stateHash()==state&&sceneHash(c)==scene&&saveHash(c)==save,"frame mutated state");
 const auto tracePath=traceDir/("case-"+std::to_string(which)+".u32");
#if defined(CAVERN_LAB_HOST_TRACE)
 validateTrace(a);require(a.trace.size()<=steps-skips,"too many suffix reads");
 writeTrace(tracePath,a.trace);
 std::cout<<"{\"trace_only\":true,\"case\":"<<which<<",\"name\":\""<<test.name<<"\",\"reads\":"<<a.trace.size()<<",\"logical_steps\":"<<steps<<",\"prefix_events\":"<<skips<<",\"trace_fnv64\":"<<traceHash(a)<<"}\n";
 return 0;
#else
 readTrace(tracePath,a.trace);validateTrace(a);require(a.trace.size()<=steps-skips,"trace mismatch");
 directions(a,f);rows(a,f);reciprocals(a,f);traversal(a,c,f);shading(a,c,f);
 require(a.colors==a.oracle,"batch shade differs from actual native indexed projection");
 uint64_t gotSteps=0,gotChecks=0;
 for(const auto& h:a.hits){gotSteps+=h.value.steps;gotChecks+=h.checks;}
 require(gotSteps==steps&&gotChecks==checks,"batch traversal differs from real projection");
 const auto materialSum=materialReplay(a,c);
 std::ofstream csv(out/"phase.csv");
 csv<<"case,name,repeat,phase,elapsed_ns,operations,logical_steps,prefix_events,shape_checks,material_reads,trace_fnv64,material_sum\n";
 constexpr const char* phases[]={"direction","row_setup","reciprocal","traversal_including_setup","shading","material_trace_replay"};
 for(unsigned rep=0;rep<warmup+repeats;++rep)for(unsigned order=0;order<6;++order){
  const unsigned phase=(order+rep)%6;uint64_t consume=0,operations=N;
  std::atomic_signal_fence(std::memory_order_seq_cst);const auto start=Clock::now();
  switch(phase){
   case 0:directions(a,f);break;
   case 1:rows(a,f);operations=H;break;
   case 2:reciprocals(a,f);operations=2*N;break;
   case 3:traversal(a,c,f);break;
   case 4:shading(a,c,f);break;
   case 5:consume=materialReplay(a,c);operations=a.trace.size();break;
  }
  std::atomic_signal_fence(std::memory_order_seq_cst);
  const auto ns=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count();
  // Consume after the timer: do not charge full-buffer hashing to kernels.
  if(phase==0)consume=uint64_t(std::abs(a.dirs[(rep*137)%N].dx)*1000000);
  if(phase==1)consume=uint64_t(a.rows[(rep*13)%H].step+1);
  if(phase==2)consume=uint64_t(std::isfinite(a.setup[(rep*137)%N].nx));
  if(phase==3)consume=a.hits[(rep*137)%N].value.steps;
  if(phase==4)consume=a.colors[(rep*137)%N];
  if(phase==5)require(consume==materialSum,"material replay nondeterminism");
  sink^=consume;
  if(rep>=warmup)csv<<which<<','<<test.name<<','<<rep-warmup<<','<<phases[phase]<<','<<ns<<','<<operations<<','<<steps<<','<<skips<<','<<checks<<','<<a.trace.size()<<','<<traceHash(a)<<','<<materialSum<<'\n';
 }
 require(csv.good()&&a.colors==a.oracle,"batch kernel output changed");
 std::cout<<"{\"host_only\":true,\"case\":"<<which<<",\"scene\":\""<<sceneName()<<"\",\"indexed_pixels\":76800,\"logical_steps\":"<<steps<<",\"prefix_events\":"<<skips<<",\"material_reads\":"<<a.trace.size()<<",\"material_sum\":"<<materialSum<<",\"trace_fnv64\":"<<traceHash(a)<<"}\n";
 return 0;
#endif
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
