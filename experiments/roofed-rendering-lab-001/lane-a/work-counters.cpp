#include "../shared/workloads.hpp"
#include <chrono>
#include <iostream>
using namespace rooflab;using Clock=std::chrono::steady_clock;
int main(int argc,char**){try{
 const auto tests=cases(argc<2);
 std::cout<<"case,name,logical_steps,scalar_loop_steps,empty_skipped,material_lookups_removed,fp_additions_removed,box_build_material_queries,box_cells,box_build_us,low_x,high_x,low_y,high_y,low_z,high_z,shape_checks\n";
 for(unsigned i=0;i<tests.size();++i){Session s;configure(s,tests[i]);Cavern::Projection f;auto t=Clock::now();
  require(s.beginBandedFrame(f,tests[i].alpha,nullptr,nullptr,false,nullptr,true,true,4,Cavern::SurfaceReworked,-1,Cavern::Raster::Native),"frame start");
  const auto build=std::chrono::duration<double,std::micro>(Clock::now()-t).count();
  for(unsigned y=0;y<240;y+=8)require(s.projectDisplayRowsThrough(y+8),"project strip");s.endFrame();
  const auto& c=s.game();
  std::cout<<i<<','<<tests[i].name<<','<<c.frameSteps()<<','<<c.frameSteps()-c.emptySkipped()<<','<<c.emptySkipped()<<','<<c.emptySkipped()<<",0,"<<c.emptyBoxChecks()<<','<<c.emptyBoxCells()<<','<<build;
#if defined(CAVERN_EMPTY_BRICKS)
  for(unsigned a=0;a<3;++a)std::cout<<','<<f.origin_.emptyLow[a]<<','<<f.origin_.emptyHigh[a];
#else
  std::cout<<",0,0,0,0,0,0";
#endif
  std::cout<<','<<c.shapeChecks()<<'\n';
 }
 return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
