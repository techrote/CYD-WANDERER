// Integer work accounting only; these are not device timings or cycles.
#include "../shared/workloads.hpp"
#include <array>
#include <iostream>
using namespace rooflab;
int main(){try{
 std::cout<<"case,name,state_hash,scene_hash,save_hash,rgb_hash,native_samples,dda_steps,max_dda_steps,shape_checks,mesh_active,mesh_faces,mesh_visible_faces,mesh_tested_faces,mesh_triangles,mesh_fragment_candidates,mesh_boundary_checks,mesh_depth_wins,mesh_shaded,mesh_build_cells,mesh_fallback\n";
 const auto tests=cases(true);std::array<uint16_t,76800> pixels{};
 for(unsigned id=0;id<tests.size();++id){Session s;configure(s,tests[id]);const auto state=s.game().stateHash();const auto scene=sceneHash(s.game()),save=saveHash(s.game());Cavern::Projection f;require(s.beginBandedFrame(f,tests[id].alpha,nullptr,nullptr,false,nullptr,true,true,4,Cavern::SurfaceReworked,-1,Cavern::Raster::Native),"frame");
  for(unsigned first=0;first<240;first+=8){require(s.projectDisplayRowsThrough(first+8),"strip");for(unsigned y=first;y<first+8;++y)s.renderRow(y,0,320,pixels.data()+y*320);}
  require(s.projectionComplete(),"completion");s.endFrame();require(state==s.game().stateHash()&&scene==sceneHash(s.game())&&save==saveHash(s.game()),"mutation");uint64_t hash=14695981039346656037ull;fnv(hash,pixels.data(),pixels.size()*2);
  std::cout<<id<<','<<tests[id].name<<','<<state<<','<<scene<<','<<save<<','<<hash<<",76800,"<<s.game().frameSteps()<<','<<unsigned(s.game().maxRaySteps())<<','<<s.game().shapeChecks();
#if defined(CAVERN_SURFACE_MESH)
  const auto&m=s.game().meshStats();std::cout<<','<<s.game().meshActive(f)<<','<<m.faces<<','<<m.visibleFaces<<','<<m.testedFaces<<','<<m.triangles<<','<<m.fragments<<','<<m.boundaryTests<<','<<m.depthWins<<','<<m.shaded<<','<<m.buildCells<<','<<m.fallback;
#else
  std::cout<<",0,0,0,0,0,0,0,0,0,0,0";
#endif
  std::cout<<'\n';
 }
}catch(const std::exception&e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
