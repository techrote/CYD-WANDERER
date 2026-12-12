// Host witness for actual 320x240 strip renderer and every unshaded ray hit.
// Compile with -fno-access-control for the internal oracle, never for firmware.
#include "cavern.hpp"
#include "../common/progress.hpp"
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string_view>
#include <fstream>
static std::ofstream rowOutput;
static unsigned viewIndex;
using namespace tangents;
using cavern::Cavern;
using Clock=std::chrono::steady_clock;
static unsigned frames, samples, services, collisions;
static uint64_t image=14695981039346656037ull, hits=image, states=image;
static void check(bool v,const char* msg){if(!v){std::cerr<<msg<<'\n';std::exit(1);}}
static void hash(uint64_t& h,uint32_t v){h=(h^v)*1099511628211ull;}
static void service(void* ptr){++*static_cast<unsigned*>(ptr);}
static void frame(Cavern& c, float alpha, unsigned rows, bool bench, bool negative, bool badHit, bool certify){
 Cavern::Projection f;
 const auto state=c.stateHash();unsigned callbacks=0;
 auto t=Clock::now();
 c.startProjection(f,alpha,service,&callbacks,false,nullptr,true,true,rows,
   uint8_t(Cavern::SurfaceReworked|(certify?Cavern::SurfaceScanline:0)),
   -1,Cavern::Raster::Native);
 check(f.width_==320&&f.height_==240&&f.repeat_==1&&f.valid_,"not a valid 320x240 strict native frame");
 std::array<uint16_t,320> row{};
 for(unsigned y=0;y<240;y+=8){
  c.projectThrough(f,y+8);
  check(f.readyRows()==y+8&&f.readyDisplayRow(y)&&f.readyDisplayRow(y+7),"native strip ownership");
  if(y)check(!f.readyDisplayRow(y-1),"retired native strip still addressable");
  if(!bench)
   for(unsigned k=y;k<y+8;++k){
    c.renderRow(k,0,320,row.data());
    for(unsigned x=0;x<320;++x)hash(image,row[x]^unsigned(negative&&frames==0&&k==0&&x==0));
   }
 }
 check(f.displayComplete()&&c.edgeRays()==0,"strict native completed with no edge rays");
 if(bench){std::cout<<std::chrono::duration<double,std::micro>(Clock::now()-t).count()<<'\n';return;}
 if(!certify)check(c.scanReused()==0,"unexpected certified ray reuse");
 check(c.stateHash()==state,"projection mutated simulation");
 check(callbacks==240/rows,"changed projection service spacing");
 services+=callbacks;samples+=76800;++frames;
 hash(states,state);hash(states,c.frameSteps());hash(states,c.maxRaySteps());
 hash(states,c.shapeChecks());hash(states,c.scanReused());
 // Regenerate exact viewport directions from the frozen projection, using the
 // same arithmetic/order as the regular non-field landscape renderer.
 for(unsigned y=0;y<240;++y){
  const float v=(120.f-y-.5f)/220.f,fw=f.cp_-v*f.sp_,dy=f.sp_+v*f.cp_;
  Cavern::RayY ry{};ry.dy=dy;ry.step=dy>=0?1:-1;
  if(std::abs(dy)<1e-7f)ry.delta=ry.next=1e30f;
  else{ry.delta=std::abs(1.f/dy);ry.next=(dy>0?f.origin_.high[1]:f.origin_.low[1])*ry.delta;}
  unsigned steps=0,shape=0;
  for(unsigned x=0;x<320;++x){
   const float u=(x+.5f-160.f)/220.f,dx=f.sh_*fw+f.ch_*u,dz=f.ch_*fw-f.sh_*u;
   unsigned checks=0;auto h=c.rayPrepared(f.origin_,ry,dx,dz,float(f.limit_),f.geometry_,checks);
   hash(hits,unsigned(h.hit));hash(hits,h.material^unsigned(badHit&&frames==1&&y==0&&x==0));hash(hits,h.axis);hash(hits,h.steps);
   hash(hits,uint32_t(h.x));hash(hits,uint32_t(h.y));hash(hits,uint32_t(h.z));
   uint32_t bits;std::memcpy(&bits,&h.distance,4);hash(hits,bits);
   steps+=h.steps;shape+=checks;
   hash(hits,unsigned(h.diagonal));hash(hits,unsigned(h.triangulated));hash(hits,checks);
  }
  rowOutput<<frames<<','<<viewIndex<<','<<f.geometry_+0<<','<<f.limit_+0<<','<<y<<','<<steps<<','<<shape<<'\n';
 }
}
int main(int argc,char**argv){
 if(argc!=2)return 64;rowOutput.open(argv[1]);if(!rowOutput)return 65;
 rowOutput<<"frame,view,geometry,range,row,steps,shapes\n";
 const std::string_view arg="";
 const bool bench=arg=="bench",negative=arg=="negative",badHit=arg=="negative-hit";
 Cavern c;
 for(unsigned view=0;view<7;++view)
 for(unsigned geo=0;geo<4;++geo)
 for(unsigned range:{12u,32u,64u,128u}){
  viewIndex=view; c.reset();check(c.forestView(view),"view unreachable");
  c.geometryMode(geo);check(c.geometryMode()==geo,"geometry not selected");
  c.drawDistance(range);check(c.drawDistance()==range,"range not selected");
  for(unsigned n=0;n<60;++n){
   if(n==0||n==23||n==59)frame(c,n==23?.37f:1.f,n==23?4:8,bench,negative,badHit,n==59);
   Input input;input.x=n<30?.72f:-.58f;input.y=.9f;input.throttle=n<30?.32f:-.22f;
   c.tick(input);
   if(c.collisionLast_)++collisions;
  }
  if(!bench){
   uint8_t save[Cavern::SaveBytes];check(c.exportProgress(save,sizeof(save)),"export save");
   for(auto b:save)hash(states,b);
   Cavern reload;reload.reset();
   // 023 exports CAV3 but accepts CRY1. Preserve and expose that mismatch.
   check(!reload.importProgress(save,sizeof(save)),"legacy 023 self-save behavior changed");
   std::memcpy(save,"CRY1",4);CampaignProgress::put(save+60,CampaignProgress::crc(save,60));
   check(reload.importProgress(save,sizeof(save)),"well-formed CRY1 restore rejected");
   hash(states,reload.stateHash());
  }
 }
 if(!bench)std::cout<<"{\"frames\":"<<frames<<",\"samples\":"<<samples<<",\"services\":"<<services<<",\"collision_ticks\":"<<collisions<<",\"mode_bytes\":"<<sizeof(Cavern)<<",\"rgb565\":\""<<std::hex<<image<<"\",\"ray_hits\":\""<<hits<<"\",\"state_work_save\":\""<<states<<"\"}\n";
}
