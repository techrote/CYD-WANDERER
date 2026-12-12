// Host-only cold extraction and geometry-change cost, no display/board claims.
#include "../shared/workloads.hpp"
#include "joined_executor.hpp"
#include <array>
#include <chrono>
#include <fstream>
#include <iostream>
#include <memory>
using namespace rooflab;
using Clock=std::chrono::steady_clock;
struct Service {
 unsigned calls=0;double gap=0;Clock::time_point last=Clock::now();
 static void call(void* data){auto&s=*static_cast<Service*>(data);const auto now=Clock::now();s.gap=std::max(s.gap,std::chrono::duration<double,std::micro>(now-s.last).count());s.last=now;++s.calls;}
};
int main(int argc,char**argv){try{
 require(argc>1,"CSV path required");const bool threaded=argc>2&&std::string(argv[2])=="--threaded";
 std::unique_ptr<JoinedExecutor> worker;if(threaded)worker=std::make_unique<JoinedExecutor>(5);
 std::ofstream out(argv[1]);out<<"cycle,transition,geometry,repeat,scene_hash,state_hash,save_hash,rgb_hash,builds,build_cells,faces,build_us,clip_us,raster_us,shade_us,projection_us,conversion_us,services,max_service_gap_us,worker_jobs\n";
 unsigned frames=0,builds=0;const std::vector<unsigned> modes=Cavern::CrystalRun?std::vector<unsigned>{0,1,2,3,0}:Cavern::ShapeLab?std::vector<unsigned>{0,1,2,0}:std::vector<unsigned>{0};
 for(unsigned cycle=0;cycle<10;++cycle){Session session;Case c{};c.range=Cavern::ShapeLab||Cavern::LongForest?64:48;configure(session,c);
  for(unsigned transition=0;transition<modes.size();++transition){
   if(Cavern::ShapeLab)require(session.geometryMode(modes[transition]),"geometry transition refused");
   const auto scene=sceneHash(session.game()),save=saveHash(session.game());const auto state=session.game().stateHash();uint64_t firstHash=0;
   for(unsigned repeat=0;repeat<3;++repeat){
    Service service;Cavern::Projection f;double projection=0,conversion=0;
    auto started=Clock::now();require(session.beginBandedFrame(f,1,Service::call,&service,false,worker.get(),true,true,4,Cavern::SurfaceReworked,-1,Cavern::Raster::Native),"frame");projection+=std::chrono::duration<double,std::micro>(Clock::now()-started).count();
    require(session.game().meshActive(f),"unexpected spawn fallback");
    std::array<uint16_t,76800> pixels;
    for(unsigned row=0;row<240;row+=8){started=Clock::now();require(session.projectDisplayRowsThrough(row+8),"stripe");projection+=std::chrono::duration<double,std::micro>(Clock::now()-started).count();started=Clock::now();for(unsigned y=row;y<row+8;++y)session.renderRow(y,0,320,pixels.data()+y*320);conversion+=std::chrono::duration<double,std::micro>(Clock::now()-started).count();}
    require(session.projectionComplete(),"completion");session.endFrame();
    require(state==session.game().stateHash()&&scene==sceneHash(session.game())&&save==saveHash(session.game()),"render mutation");
    const auto& m=session.game().meshStats();require(m.builds==(repeat==0?1u:0u),"extraction cache lifecycle");
    uint64_t hash=14695981039346656037ull;fnv(hash,pixels.data(),pixels.size()*2);if(!repeat)firstHash=hash;else require(hash==firstHash,"warm rebuild changed pixels");
    out<<cycle<<','<<transition<<','<<modes[transition]<<','<<repeat<<','<<scene<<','<<state<<','<<save<<','<<hash<<','<<m.builds<<','<<m.buildCells<<','<<m.faces<<','<<m.buildUs<<','<<m.clipUs<<','<<m.rasterUs<<','<<m.shadeUs<<','<<projection<<','<<conversion<<','<<service.calls<<','<<service.gap<<','<<(worker?worker->workerJobs():0)<<'\n';++frames;builds+=m.builds;
   }
  }
 }
 std::cout<<"{\"frames\":"<<frames<<",\"extractions\":"<<builds<<",\"repeated_pixels_equal\":true,\"source_mutations\":0,\"physical_run\":false}\n";
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
