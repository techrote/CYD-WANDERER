// Independent exact final-panel transcript for the current shaped Crystal Run core.
// Full, banded, interlaced and joined projection all use the public Session API.
#include "cavern/session.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <thread>
using namespace tangents;
using namespace tangents::cavern;
using Image=std::array<uint16_t,Width*Height>;
struct Stats {uint32_t steps,reuse,shapes,maximum;};
struct Split final:visions::ComputeExecutor {
 bool real=false;
 void forRows(unsigned n,Function f,void* p)override{
  if(real&&n>1){std::thread worker([=]{f(p,n/2,n);});f(p,0,n/2);worker.join();}
  else{f(p,n/2,n);f(p,0,n/2);}
 }
};
static Stats stats(const Session& s){
 const auto& g=s.game();return {g.frameSteps(),g.scanReused(),g.shapeChecks(),g.maxRaySteps()};
}
static bool equal(const Stats& a,const Stats& b){
 return a.steps==b.steps&&a.reuse==b.reuse&&a.shapes==b.shapes&&a.maximum==b.maximum;
}
static Stats frame(Session& s,Image& img,int field,unsigned quantum,uint8_t surface,float alpha,Split* split,bool banded){
 const auto state=s.game().stateHash();
 Cavern::Projection projection;
 if(banded){
  assert(s.beginBandedFrame(projection,alpha,nullptr,nullptr,false,split,true,true,quantum,surface,field));
  for(int y=0;y<Height;++y){
   assert(s.projectDisplayRowsThrough(y+1));
   if(field<0||((y/2)&1)==field)s.renderRow(y,0,Width,img.data()+y*Width);
  }
 }else{
  assert(field<0&&s.beginFrame(alpha,nullptr,nullptr,false,split,true,true,quantum,surface));
  for(int y=0;y<Height;++y)s.renderRow(y,0,Width,img.data()+y*Width);
 }
 assert(s.projectionComplete());
 auto result=stats(s);
 s.endFrame();
 assert(s.game().stateHash()==state);
 return result;
}
int main(int argc,char** argv){
 static_assert(Cavern::CrystalRun);
 assert(argc==3);
 const bool bench=!std::strcmp(argv[1],"bench");
 assert(bench||!std::strcmp(argv[1],"exact"));
 auto* out=std::fopen(argv[2],bench?"w":"wb");assert(out);
 unsigned count=0,refused=0,id=0,moving=0;uint64_t reuse=0,shapes=0;
 std::array<unsigned,4> admitted{};
 auto write=[&](const void* p,size_t n){assert(std::fwrite(p,1,n,out)==n);};
 auto run=[&](unsigned view,unsigned range,unsigned geom,unsigned hud,unsigned q,bool scan,bool move){
  ++id;
  Session s;assert(s.forestView(view)&&s.drawDistance(range));
  if(!s.geometryMode(geom)){++refused;if(!bench){uint32_t header[]={id,0};write(header,sizeof header);}return;}
  ++count;++admitted[geom];
  if(hud)assert(s.bootControl());
  if(move){Input i{};i.x=.25f;i.y=1.f;for(unsigned k=0;k<24;++k)s.step(i);moving+=s.game().pose().speed!=0;}
  const float alpha=move?.5f:1.f;
  const uint8_t surface=Cavern::SurfaceReworked|(scan?Cavern::SurfaceScanline:0);
  if(bench){
   // Warm one identical projection, then time three complete prepares.
   for(unsigned n=0;n<4;++n){
    const auto start=std::chrono::steady_clock::now();
    assert(s.beginFrame(alpha,nullptr,nullptr,false,nullptr,true,true,q,surface));
    const auto ns=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-start).count();
    s.endFrame();
    if(n)std::fprintf(out,"%u,%u,%lld\n",id,n,(long long)ns);
   }
   return;
  }
  Image ref{},band{},woven{};Split split;split.real=geom==3&&range==64&&!hud&&!move;
  auto full=frame(s,ref,-1,q,surface,alpha,nullptr,false);
  auto parts=frame(s,band,-1,q,surface,alpha,&split,true);
  assert(ref==band&&equal(full,parts));
  auto even=frame(s,woven,0,q,surface,alpha,&split,true);
  auto odd=frame(s,woven,1,q,surface,alpha,&split,true);
  assert(ref==woven);
  Stats together{even.steps+odd.steps,even.reuse+odd.reuse,even.shapes+odd.shapes,std::max(even.maximum,odd.maximum)};
  assert(equal(full,together));
  uint32_t header[]={id,1,view,range,geom,hud,q,unsigned(scan),unsigned(move),s.game().stateHash(),full.steps,full.reuse,full.shapes,full.maximum};
  write(header,sizeof header);write(ref.data(),sizeof ref);
  reuse+=full.reuse;shapes+=full.shapes;
 };
 for(unsigned view=0;view<7;++view)for(unsigned range:{48u,64u,96u,128u})
  for(unsigned geom=0;geom<4;++geom)for(unsigned hud=0;hud<2;++hud)
   for(unsigned q:{4u,8u})run(view,range,geom,hud,q,false,false);
 for(unsigned view=0;view<7;++view)for(unsigned hud=0;hud<2;++hud){
  run(view,64,0,hud,4,true,false);run(view,64,3,hud,4,false,true);
 }
 assert(count>=350&&moving>0);
 for(auto n:admitted)assert(n>0);
 if(!bench)assert(shapes>0);
 assert(!std::fclose(out));
 std::printf("cases=%u admitted=%u refused=%u moving=%u scan_reused=%llu shape_checks=%llu\n",id,count,refused,moving,(unsigned long long)reuse,(unsigned long long)shapes);
}
