#include "workloads.hpp"
#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>

using Clock=std::chrono::steady_clock;
using namespace rooflab;
static double us(Clock::time_point t){return std::chrono::duration<double,std::micro>(Clock::now()-t).count();}
static uint32_t bits(float v){uint32_t q;std::memcpy(&q,&v,4);return q;}
struct Service {
 unsigned calls=0;double maxGap=0;Clock::time_point last=Clock::now();
 static void call(void* p){auto& s=*static_cast<Service*>(p);s.maxGap=std::max(s.maxGap,us(s.last));s.last=Clock::now();++s.calls;}
};
int main(int argc,char** argv){try{
 std::filesystem::path output;bool smoke=false,dump=false,hits=false,negative=false,negativeHit=false,motion=false;
 int only=-1;unsigned repeats=1,warmup=0;
 for(int i=1;i<argc;++i){const std::string a=argv[i];
  if(a=="--out"&&i+1<argc)output=argv[++i];
  else if(a=="--smoke")smoke=true;
  else if(a=="--motion")motion=true;
  else if(a=="--dump")dump=true;
  else if(a=="--hits")hits=true;
  else if(a=="--negative-pixel")negative=true;
  else if(a=="--negative-hit")negativeHit=true;
  else if(a=="--case"&&i+1<argc)only=std::stoi(argv[++i]);
  else if(a=="--repeats"&&i+1<argc)repeats=unsigned(std::stoul(argv[++i]));
  else if(a=="--warmup"&&i+1<argc)warmup=unsigned(std::stoul(argv[++i]));
  else throw std::runtime_error("unknown or incomplete option");
 }
 require(!output.empty(),"--out is required");std::filesystem::create_directories(output);
 std::ofstream csv(output/"frames.csv"),raw,hitraw;
#if defined(CAVERN_LAB_COST)
 std::ofstream costCsv(output/"cost.csv");
 costCsv<<"case,repeat,rays,dda_rays,material_reads,shaped_calls,logical,prefix_events,rows,jobs,direction_ns,reciprocal_ns,prefix_ns,suffix_inclusive_ns,shape_nested_ns,shade_ns,row_setup_ns,frame_setup_ns,job_wall_ns,clock_pair_32_ns\n";
#endif
#if defined(CAVERN_LAB_LEAN_COST)
 std::ofstream leanCsv(output/"lean-cost.csv");
 leanCsv<<"case,repeat,phase,samples,probes,phase_ns,clock_pair_32_ns,job_wall_ns,rows,jobs\n";
#endif
 if(dump)raw.open(output/"frames.rgb565",std::ios::binary);
 if(hits)hitraw.open(output/"hits.u32le",std::ios::binary);
 require(csv.good()&&(!dump||raw.good())&&(!hits||hitraw.good()),"output unavailable");
 csv<<"case,name,scene,fixture,geometry,range,hud,ticks,repeat,state,scene_hash,save_hash,rgb_hash,hit_hash,samples,services,logical_steps,max_steps,shape_checks,projection_us,conversion_us,host_service_gap_us,setup_us,x,feet,z,heading,pitch,speed\n";
 auto population=cases(smoke);
 if(motion){
  require(!smoke,"motion and smoke selectors are independent");
  population.clear();
  for(unsigned tick=0;tick<240;++tick){
   Case c{};c.name="motion-t"+std::to_string(tick);c.ticks=tick;c.view=0;
   c.geometry=Cavern::ShapeLab?(Cavern::CrystalRun?3:2):0;
   c.range=Cavern::ShapeLab?128:Cavern::LongForest?96:48;c.speed=Cavern::CrystalRun?12.f:2.1f;
   population.push_back(c);
  }
 }
 unsigned frames=0;uint64_t pixelTotal=0,hitTotal=0;
 std::array<uint16_t,320*240> pixels{};
 for(unsigned index=0;index<population.size();++index){
  if(only>=0&&unsigned(only)!=index)continue;
  const auto& test=population[index];
  for(unsigned rep=0;rep<warmup+repeats;++rep){
   auto setup=Clock::now();Session s;configure(s,test);const double setupTime=us(setup);
   const auto state=s.game().stateHash();const auto scene=sceneHash(s.game()),save=saveHash(s.game());
   Cavern::Projection f;Service service;double project=0,convert=0;
   auto t=Clock::now();
   require(s.beginBandedFrame(f,test.alpha,Service::call,&service,false,nullptr,true,true,4,Cavern::SurfaceReworked,-1,Cavern::Raster::Native),"frame rejected");
   project+=us(t);require(f.width_==320&&f.height_==240&&f.repeat_==1,"not native 320x240");
   for(unsigned y=0;y<240;y+=8){
    t=Clock::now();require(s.projectDisplayRowsThrough(int(y+8)),"projection incomplete");project+=us(t);
    require(f.readyRows()==y+8&&f.readyDisplayRow(y)&&f.readyDisplayRow(y+7),"strip not owned");
    if(y)require(!f.readyDisplayRow(y-1),"retired strip still owned");
    t=Clock::now();for(unsigned k=y;k<y+8;++k)s.renderRow(int(k),0,320,pixels.data()+k*320);convert+=us(t);
   }
   require(s.projectionComplete()&&s.game().edgeRays()==0,"not a fresh full frame");
   require(service.calls==60,"service quantum changed");s.endFrame();
   require(s.game().stateHash()==state&&sceneHash(s.game())==scene&&saveHash(s.game())==save,"render mutated simulation/scene/save");
   if(rep<warmup)continue;
   uint64_t pixelHash=14695981039346656037ull,hitHash=pixelHash;
   if(negative&&frames==0)pixels[0]^=1;
   fnv(pixelHash,pixels.data(),pixels.size()*sizeof(uint16_t));
   if(dump)raw.write(reinterpret_cast<const char*>(pixels.data()),pixels.size()*sizeof(uint16_t));
   if(hits){
    for(unsigned y=0;y<240;++y){
     const float v=(120.f-y-.5f)/220.f,fw=f.cp_-v*f.sp_,dy=f.sp_+v*f.cp_;
     Cavern::RayY ry{};ry.dy=dy;ry.step=dy>=0?1:-1;
     if(std::abs(dy)<1e-7f)ry.delta=ry.next=1e30f;
     else {ry.delta=std::abs(1.f/dy);ry.next=(dy>0?f.origin_.high[1]:f.origin_.low[1])*ry.delta;}
#if defined(CAVERN_LAB_SHARED_Y)
     if(f.valid_)Cavern::prepareLabY(ry,&f.origin_);
#endif
     for(unsigned x=0;x<320;++x){
#if defined(CAVERN_LAB_NATIVE_U_TABLE)
      const float u=tangents::cavern::raylab::NativeU[x];
#else
      const float u=(x+.5f-160.f)/220.f;
#endif
#if defined(CAVERN_LAB_ROW_BASE)
      const float baseX=f.sh_*fw,baseZ=f.ch_*fw;
      float dx=baseX+f.ch_*u,dz=baseZ-f.sh_*u;
#else
      float dx=f.sh_*fw+f.ch_*u,dz=f.ch_*fw-f.sh_*u;
#endif
#if defined(CAVERN_LAB_U_PRODUCTS)
      if(f.uProductsReady_){
       const auto product=tangents::cavern::raylab::readUProduct(f.uProducts_,x);
       dx=f.sh_*fw+product.x;dz=f.ch_*fw-product.z;
      }
#endif
#if defined(CAVERN_LAB_XZ_CACHE)
      tangents::cavern::raylab::XZ horizontal{};
      if(f.xzCached_){horizontal=s.game_.readLabXZ(x);dx=horizontal.dx;dz=horizontal.dz;}
#endif
      unsigned checks=0;const auto h=s.game_.rayPrepared(f.origin_,ry,dx,dz,float(f.limit_),f.geometry_,checks
#if defined(CAVERN_LAB_XZ_CACHE)
       ,f.xzCached_?&horizontal:nullptr
#endif
       );
      // This is the prepared-ray witness. For mesh contenders it is an oracle
      // source only, NOT a witness for the independently rasterized mesh hits.
      uint32_t fields[]={unsigned(h.hit),unsigned(h.material)^unsigned(negativeHit&&frames==0&&x==0&&y==0),h.axis,
       uint32_t(int32_t(h.x)),uint32_t(int32_t(h.y)),uint32_t(int32_t(h.z)),bits(h.distance),unsigned(h.diagonal),unsigned(h.triangulated),h.steps,checks};
      fnv(hitHash,fields,sizeof(fields));hitraw.write(reinterpret_cast<const char*>(fields),sizeof(fields));++hitTotal;
     }
    }
   }
   const auto& p=s.game().pose();
   csv<<index<<','<<test.name<<','<<sceneName()<<','<<test.fixture<<','<<test.geometry<<','<<test.range<<','<<test.hud<<','<<test.ticks<<','<<rep-warmup<<','<<state<<','<<scene<<','<<save<<','<<pixelHash<<','<<hitHash<<",76800,"<<service.calls<<','<<s.game().frameSteps()<<','<<unsigned(s.game().maxRaySteps())<<','<<s.game().shapeChecks()<<','<<std::fixed<<std::setprecision(3)<<project<<','<<convert<<','<<service.maxGap<<','<<setupTime<<','<<std::setprecision(9)<<p.x<<','<<p.feet<<','<<p.z<<','<<p.heading<<','<<p.pitch<<','<<p.speed<<'\n';
#if defined(CAVERN_LAB_COST)
   const auto& cost=s.game().labCost();
   costCsv<<index<<','<<rep-warmup<<','<<cost.rays<<','<<cost.ddaRays<<','<<cost.materialReads<<','<<cost.shapedCalls<<','<<cost.logical<<','<<cost.skipped<<','<<cost.rows<<','<<cost.jobs;
   for(unsigned k=0;k<tangents::cavern::raylab::Phases;++k)costCsv<<','<<cost.ticks[k];
   costCsv<<'\n';
#endif
#if defined(CAVERN_LAB_LEAN_COST)
   const auto& lean=s.game().leanCost();
   leanCsv<<index<<','<<rep-warmup<<','<<CAVERN_LAB_LEAN_COST<<','<<lean.samples<<','<<lean.probes<<','<<lean.ticks<<','<<lean.clockPair<<','<<lean.jobWall<<','<<lean.rows<<','<<lean.jobs<<'\n';
#endif
   ++frames;pixelTotal+=76800;
  }
 }
 require(frames>0,"no selected cases");
 std::cout<<"{\"frames\":"<<frames<<",\"samples\":"<<pixelTotal<<",\"prepared_ray_witnesses\":"<<hitTotal<<",\"sizeof_cavern\":"<<sizeof(Cavern)<<",\"sizeof_session\":"<<sizeof(Session)<<",\"physical_run\":false,\"host_only\":true}\n";
 return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
