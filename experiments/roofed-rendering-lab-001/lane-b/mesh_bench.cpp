// Source-matched host benchmark and independent selected-surface witness.
// Compile with -fno-access-control only for this executable, never firmware.
#include "../shared/workloads.hpp"
#include "joined_executor.hpp"
#include <memory>
#include <algorithm>
#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
using namespace rooflab;
using Clock=std::chrono::steady_clock;
static double elapsed(Clock::time_point a){return std::chrono::duration<double,std::micro>(Clock::now()-a).count();}
struct Services {unsigned calls=0;double gap=0;Clock::time_point last=Clock::now();static void call(void* p){auto& s=*static_cast<Services*>(p);s.gap=std::max(s.gap,elapsed(s.last));s.last=Clock::now();++s.calls;}};
struct Differences {uint64_t hits=0,holes=0,falseHits=0,material=0,axis=0,cell=0,diagonal=0,depth=0,interior=0,all=0;float maxDepth=0;};
static bool geometricEdge(const Cavern::RayHit& a,const Cavern::RayHit& b){return a.hit!=b.hit||a.material!=b.material||a.axis!=b.axis||a.diagonal!=b.diagonal||(a.hit&&b.hit&&std::abs(a.distance-b.distance)>.1f);}
static void hashHit(uint64_t& h,const Cavern::RayHit& hit){uint32_t bits;std::memcpy(&bits,&hit.distance,4);const uint32_t v[]={hit.hit,hit.material,hit.axis,uint32_t(int32_t(hit.x)),uint32_t(int32_t(hit.y)),uint32_t(int32_t(hit.z)),bits,hit.diagonal,hit.triangulated};fnv(h,v,sizeof(v));}
int main(int argc,char**argv){try{
 std::filesystem::path out;bool smoke=false,dump=false,witness=false,negativePixel=false,negativeHit=false,threaded=false;int only=-1;unsigned repeats=1,warmup=0;
 for(int i=1;i<argc;++i){std::string a=argv[i];if(a=="--out"&&i+1<argc)out=argv[++i];else if(a=="--smoke")smoke=true;else if(a=="--threaded")threaded=true;else if(a=="--dump")dump=true;else if(a=="--witness")witness=true;else if(a=="--negative-pixel")negativePixel=true;else if(a=="--negative-hit")negativeHit=true;else if(a=="--case"&&i+1<argc)only=std::stoi(argv[++i]);else if(a=="--repeats"&&i+1<argc)repeats=unsigned(std::stoul(argv[++i]));else if(a=="--warmup"&&i+1<argc)warmup=unsigned(std::stoul(argv[++i]));else throw std::runtime_error("invalid option");}
 require(!out.empty(),"--out required");std::filesystem::create_directories(out);std::ofstream csv(out/"frames.csv"),raw;if(dump)raw.open(out/"frames.rgb565",std::ios::binary);
 csv<<"case,name,scene,fixture,geometry,range,hud,ticks,repeat,state,scene_hash,save_hash,rgb_hash,samples,services,host_service_gap_us,projection_us,conversion_us,cold_setup_us,mesh_active,mesh_faces,mesh_visible_faces,mesh_triangles,mesh_fragments,mesh_depth_wins,mesh_shaded,mesh_build_cells,mesh_build_us,mesh_clip_us,mesh_raster_us,mesh_shade_us,mesh_overflow,mesh_fallback,actual_hit_hash,oracle_hit_hash,hit_mismatches,holes,false_hits,material_mismatches,axis_mismatches,cell_mismatches,diagonal_mismatches,depth_mismatches,interior_occlusion_mismatches,max_depth_error,host_worker_jobs,host_worker_main_us,host_worker_run_us,host_worker_join_us,mesh_shade_batches,mesh_shade_worker_batches\n";
 std::unique_ptr<JoinedExecutor> worker;if(threaded)worker=std::make_unique<JoinedExecutor>(5);
 auto population=cases(smoke);std::array<uint16_t,320*240> pixels{};std::vector<Cavern::RayHit> actual(pixels.size()),oracle(pixels.size());unsigned frames=0,failures=0;
 for(unsigned index=0;index<population.size();++index){if(only>=0&&unsigned(only)!=index)continue;auto t=Clock::now();Session s;configure(s,population[index]);const auto setup=elapsed(t);const auto state=s.game().stateHash();const auto scene=sceneHash(s.game()),save=saveHash(s.game());
  for(unsigned rep=0;rep<warmup+repeats;++rep){Cavern::Projection f;Services services;double projection=0,conversion=0;bool active=false;const auto workBefore=worker?worker->counters():JoinedExecutor::Counters{};t=Clock::now();
   require(s.beginBandedFrame(f,population[index].alpha,Services::call,&services,false,worker.get(),true,true,4,Cavern::SurfaceReworked,-1,Cavern::Raster::Native),"frame rejected");projection+=elapsed(t);
   require(f.width_==320&&f.height_==240&&f.repeat_==1,"not full native");
#if defined(CAVERN_SURFACE_MESH)
   active=s.game().meshActive(f);
#endif
   for(unsigned y=0;y<240;y+=8){t=Clock::now();require(s.projectDisplayRowsThrough(y+8),"strip projection failed");projection+=elapsed(t);require(f.readyRows()==y+8&&f.readyDisplayRow(y)&&f.readyDisplayRow(y+7),"stripe ownership");if(y)require(!f.readyDisplayRow(y-1),"retired stripe ownership");t=Clock::now();for(unsigned row=y;row<y+8;++row)s.renderRow(row,0,320,pixels.data()+row*320);conversion+=elapsed(t);
    // Witness work is deliberately outside measured projection/conversion.
    if(witness&&rep>=warmup)for(unsigned row=y;row<y+8;++row){const float v=(120.f-row-.5f)/220.f,fw=f.cp_-v*f.sp_,dy=f.sp_+v*f.cp_;for(unsigned x=0;x<320;++x){const float u=(x+.5f-160.f)/220.f,dx=f.sh_*fw+f.ch_*u,dz=f.ch_*fw-f.sh_*u;const auto i=row*320+x;oracle[i]=s.game().ray(f.x_,f.eye_,f.z_,dx,dy,dz);
#if defined(CAVERN_SURFACE_MESH)
      actual[i]=active?s.game().meshPixelHit(f,x,row):oracle[i];
#else
      actual[i]=oracle[i];
#endif
    }}
   }
   require(s.projectionComplete(),"frame incomplete");require(services.calls>=60,"touch service starved");s.endFrame();require(s.game().stateHash()==state&&sceneHash(s.game())==scene&&saveHash(s.game())==save,"render mutated state");if(rep<warmup)continue;
   uint64_t rgbHash=14695981039346656037ull,hitHash=rgbHash,oracleHash=rgbHash;Differences d;
   if(negativePixel&&frames==0)pixels[0]^=1;fnv(rgbHash,pixels.data(),pixels.size()*2);if(dump)raw.write(reinterpret_cast<const char*>(pixels.data()),pixels.size()*2);
   if(witness){if(negativeHit&&frames==0)actual[0].material^=1;
    for(unsigned i=0;i<pixels.size();++i){const auto&a=actual[i];const auto&o=oracle[i];hashHit(hitHash,a);hashHit(oracleHash,o);const bool hit=a.hit!=o.hit,mat=a.material!=o.material,axis=a.hit&&o.hit&&a.axis!=o.axis,cell=a.hit&&o.hit&&(a.x!=o.x||a.y!=o.y||a.z!=o.z),diag=a.hit&&o.hit&&(a.diagonal!=o.diagonal||a.triangulated!=o.triangulated);const float depth=a.hit&&o.hit?std::abs(a.distance-o.distance):0;const bool wrongDepth=depth>.0005f;d.hits+=hit;d.holes+=!a.hit&&o.hit;d.falseHits+=a.hit&&!o.hit;d.material+=mat;d.axis+=axis;d.cell+=cell;d.diagonal+=diag;d.depth+=wrongDepth;d.maxDepth=std::max(d.maxDepth,depth);d.all+=hit||mat||axis||cell||diag||wrongDepth;
     if(hit||depth>.1f){bool edge=false;const unsigned x=i%320,y=i/320;for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){const int xx=int(x)+dx,yy=int(y)+dy;if(xx>=0&&xx<320&&yy>=0&&yy<240)edge|=geometricEdge(o,oracle[unsigned(yy)*320+unsigned(xx)]);}if(!edge)++d.interior;}
    }
   }
   csv<<index<<','<<population[index].name<<','<<sceneName()<<','<<population[index].fixture<<','<<population[index].geometry<<','<<population[index].range<<','<<population[index].hud<<','<<population[index].ticks<<','<<rep-warmup<<','<<state<<','<<scene<<','<<save<<','<<rgbHash<<",76800,"<<services.calls<<','<<std::fixed<<std::setprecision(3)<<services.gap<<','<<projection<<','<<conversion<<','<<setup<<','<<active;
#if defined(CAVERN_SURFACE_MESH)
   const auto&m=s.game().meshStats();csv<<','<<m.faces<<','<<m.visibleFaces<<','<<m.triangles<<','<<m.fragments<<','<<m.depthWins<<','<<m.shaded<<','<<m.buildCells<<','<<m.buildUs<<','<<m.clipUs<<','<<m.rasterUs<<','<<m.shadeUs<<','<<m.overflow<<','<<m.fallback;
#else
   csv<<",0,0,0,0,0,0,0,0,0,0,0,0,0";
#endif
   csv<<','<<hitHash<<','<<oracleHash<<','<<d.all<<','<<d.holes<<','<<d.falseHits<<','<<d.material<<','<<d.axis<<','<<d.cell<<','<<d.diagonal<<','<<d.depth<<','<<d.interior<<','<<std::setprecision(9)<<d.maxDepth;const auto workAfter=worker?worker->counters():JoinedExecutor::Counters{};csv<<','<<workAfter.jobs-workBefore.jobs<<','<<(workAfter.callerNs-workBefore.callerNs)/1000.<<','<<(workAfter.workerNs-workBefore.workerNs)/1000.<<','<<(workAfter.joinNs-workBefore.joinNs)/1000.;
#if defined(CAVERN_SURFACE_MESH)
   csv<<','<<m.shadeBatches<<','<<m.shadeWorkerBatches;
#else
   csv<<",0,0";
#endif
   csv<<'\n';++frames;failures+=d.interior>0;
  }
 }
 require(frames>0,"no selected cases");std::cout<<"{\"frames\":"<<frames<<",\"samples\":"<<uint64_t(frames)*76800<<",\"sizeof_cavern\":"<<sizeof(Cavern)<<",\"sizeof_session\":"<<sizeof(Session)<<",\"interior_occlusion_failure_frames\":"<<failures<<",\"witness\":"<<(witness?"true":"false")<<",\"physical_run\":false,\"host_compute_threads\":"<<(threaded?2:1)<<",\"actual_worker_jobs\":"<<(worker?worker->workerJobs():0)<<"}\n";
 return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
