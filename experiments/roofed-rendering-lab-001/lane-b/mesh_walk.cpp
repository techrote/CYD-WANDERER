// A registered HOST projection capture; 60 Hz original simulation ticks.
// This is not an emulator, board present cadence, or input-to-photon test.
#include "../shared/workloads.hpp"
#include "joined_executor.hpp"
#include <memory>
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
using namespace rooflab;
static Input route(unsigned t){
 Input i{};
 if(t<180)i.y=1;
 else if(t<300){i.y=1;i.x=.65f;}
 else if(t<420){i.y=1;i.x=-1;}
 else if(t<480){i.y=-1;i.x=.7f;}
 else {i.held=tangents::Brake;return i;}
 i.throttle=t<90?1:t<270?-1:t<450?1:-1;return i;
}
static bool edge(const Cavern::RayHit&a,const Cavern::RayHit&b){return a.hit!=b.hit||a.material!=b.material||a.axis!=b.axis||a.diagonal!=b.diagonal||(a.hit&&b.hit&&std::abs(a.distance-b.distance)>.1f);}
int main(int argc,char**argv){try{require(argc>=2,"output directory required");const std::filesystem::path out=argv[1];std::filesystem::create_directories(out);bool worst=false,threaded=false;unsigned poseCase=734;for(int i=2;i<argc;++i){const std::string arg=argv[i];if(arg=="--worst")worst=true;else if(arg=="--threaded")threaded=true;else if(arg=="--case"&&i+1<argc){poseCase=unsigned(std::stoul(argv[++i]));worst=true;}else throw std::runtime_error("unknown argument");}const unsigned frames=worst?1:96;std::unique_ptr<JoinedExecutor> worker;if(threaded)worker=std::make_unique<JoinedExecutor>(5);
 Session s;Case c{};c.geometry=3;c.range=128;c.speed=12;if(worst)c=cases(false).at(poseCase);configure(s,c);
 std::ofstream csv(out/"frames.csv"),rgb(out/"frames.rgb565",std::ios::binary),depth;
 if(worst)depth.open(out/"depth.f32",std::ios::binary);
 csv<<"frame,tick,x,feet,z,heading,pitch,speed,state_hash,scene_hash,save_hash,rgb_hash,samples,collisions,mesh_active,holes,false_hits,interior_occlusion_errors,hit_material_errors,max_depth_error,capture_tick,configured_ticks,actual_hit_hash,oracle_hit_hash\n";
 std::array<uint16_t,76800> pixels{};std::vector<Cavern::RayHit> actual(76800),oracle(76800);std::array<float,76800> depths{};unsigned tick=0;uint64_t totalHoles=0,totalFalse=0,totalInterior=0;
 for(unsigned frame=0;frame<frames;++frame){
  if(frame&&!worst)for(unsigned i=0;i<6;++i)s.step(route(tick++));
  const auto state=s.game().stateHash();const auto scene=sceneHash(s.game()),save=saveHash(s.game());Cavern::Projection f;require(s.beginBandedFrame(f,worst?c.alpha:1,nullptr,nullptr,false,worker.get(),true,true,4,Cavern::SurfaceReworked,-1,Cavern::Raster::Native),"frame");bool active=false;
#if defined(CAVERN_SURFACE_MESH)
  active=s.game().meshActive(f);
#endif
  for(unsigned first=0;first<240;first+=8){require(s.projectDisplayRowsThrough(first+8),"strip");for(unsigned y=first;y<first+8;++y){s.renderRow(y,0,320,pixels.data()+y*320);const float v=(120.f-y-.5f)/220.f,fw=f.cp_-v*f.sp_,dy=f.sp_+v*f.cp_;for(unsigned x=0;x<320;++x){const float u=(x+.5f-160.f)/220.f,dx=f.sh_*fw+f.ch_*u,dz=f.ch_*fw-f.sh_*u;const auto i=y*320+x;oracle[i]=s.game().ray(f.x_,f.eye_,f.z_,dx,dy,dz);
#if defined(CAVERN_SURFACE_MESH)
   actual[i]=active?s.game().meshPixelHit(f,x,y):oracle[i];
#else
   actual[i]=oracle[i];
#endif
   depths[i]=actual[i].hit?actual[i].distance:0;
  }}}
  require(s.projectionComplete(),"incomplete");s.endFrame();require(s.game().stateHash()==state&&sceneHash(s.game())==scene&&saveHash(s.game())==save,"render mutation");unsigned holes=0,falseHits=0,interior=0,material=0;float maxDepth=0;
  for(unsigned i=0;i<76800;++i){const auto&a=actual[i];const auto&o=oracle[i];holes+=!a.hit&&o.hit;falseHits+=a.hit&&!o.hit;material+=a.material!=o.material;const float d=a.hit&&o.hit?std::abs(a.distance-o.distance):0;maxDepth=std::max(maxDepth,d);if(a.hit!=o.hit||d>.1f){bool boundary=false;const unsigned x=i%320,y=i/320;for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){const int xx=int(x)+dx,yy=int(y)+dy;if(xx>=0&&xx<320&&yy>=0&&yy<240)boundary|=edge(o,oracle[unsigned(yy)*320+unsigned(xx)]);}interior+=!boundary;}}
  uint64_t hash=14695981039346656037ull,actualHash=hash,oracleHash=hash;fnv(hash,pixels.data(),pixels.size()*2);const auto hashHit=[](uint64_t& out,const Cavern::RayHit& h){uint32_t bits;std::memcpy(&bits,&h.distance,4);const uint32_t fields[]={h.hit,h.material,h.axis,uint32_t(int32_t(h.x)),uint32_t(int32_t(h.y)),uint32_t(int32_t(h.z)),bits,h.diagonal,h.triangulated};fnv(out,fields,sizeof(fields));};for(unsigned i=0;i<76800;++i){hashHit(actualHash,actual[i]);hashHit(oracleHash,oracle[i]);}rgb.write(reinterpret_cast<const char*>(pixels.data()),pixels.size()*2);if(worst)depth.write(reinterpret_cast<const char*>(depths.data()),depths.size()*4);
  const auto&p=s.game().pose();csv<<frame<<','<<s.game().status().ticks<<','<<p.x<<','<<p.feet<<','<<p.z<<','<<p.heading<<','<<p.pitch<<','<<p.speed<<','<<state<<','<<scene<<','<<save<<','<<hash<<",76800,"<<s.game().status().collisions<<','<<active<<','<<holes<<','<<falseHits<<','<<interior<<','<<material<<','<<maxDepth<<','<<tick<<','<<c.ticks<<','<<actualHash<<','<<oracleHash<<'\n';totalHoles+=holes;totalFalse+=falseHits;totalInterior+=interior;
 }
 std::cout<<"{\"frames\":"<<frames<<",\"simulation_hz\":60,\"ticks_per_capture\":6,\"preview_hz\":10,\"samples\":"<<uint64_t(frames)*76800<<",\"holes\":"<<totalHoles<<",\"false_hits\":"<<totalFalse<<",\"interior_occlusion_errors\":"<<totalInterior<<",\"physical_run\":false,\"emulated_hardware\":false,\"host_compute_threads\":"<<(threaded?2:1)<<",\"actual_worker_jobs\":"<<(worker?worker->workerJobs():0)<<"}\n";
}catch(const std::exception&e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
