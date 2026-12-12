#include "../cavern/session.hpp"
#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
using namespace tangents;
using namespace tangents::cavern;
using Image=std::array<uint16_t,Width*Height>;
static void frame(Session& s,Image& img,bool split){
 Cavern::Projection f;
 if(split)assert(s.beginBandedFrame(f,1,nullptr,nullptr,false,nullptr,true,true,4,Cavern::SurfaceReworked));
 else assert(s.beginFrame(1,nullptr,nullptr,false,nullptr,true,true,4,Cavern::SurfaceReworked));
 assert(!s.geometryMode(0)&&!s.drawDistance(24));
 for(int y=0;y<Height;++y){
  if(split)assert(s.projectDisplayRowsThrough(y+1));
  s.renderRow(y,0,Width,img.data()+y*Width);
 }
 assert(s.projectionComplete());s.endFrame();
}
static void preview(const char* file,const Image (&rgb)[3]){
 auto* f=std::fopen(file,"wb");assert(f);std::fprintf(f,"P6\n960 240\n255\n");
 for(int y=0;y<Height;++y)for(const auto& i:rgb)for(int x=0;x<Width;++x){
  const auto v=i[y*Width+x];const unsigned char b[]={uint8_t((v>>11)*255/31),uint8_t(((v>>5)&63)*255/63),uint8_t((v&31)*255/31)};
  std::fwrite(b,1,3,f);
 }
 std::fclose(f);
}
int main(int argc,char** argv){
 static_assert(Cavern::ShapeLab);
 Session s;assert(s.bootControl()&&s.cleanView());
 const auto& g=s.game();
 assert(!s.geometryMode(3)&&!s.drawDistance(127));
 assert(s.drawDistance(128) && g.drawDistance()==128);
 auto far=g.ray(3.5f,2.35f,16.5f,1,0,0);
 assert(far.steps>=128);
 assert(s.drawDistance(96));
 assert(g.ray(3.5f,2.35f,16.5f,1,0,0).steps==96);
 assert(g.material(128,2,14)==5);
 assert(s.forestView(6));
 assert(!g.traversable(54.75f,1,14.75f)&&!g.traversable(54.25f,1,14.25f));
 auto cube=g.ray(54.82f,2.f,14.88f,-1,0,0);
 assert(cube.hit&&!cube.diagonal&&cube.distance==0);
 for(unsigned m:{1u,2u}){
  assert(s.geometryMode(m)&&g.traversable(54.75f,1,14.75f)&&!g.traversable(54.25f,1,14.25f));
  const auto face=g.ray(54.82f,2.f,14.88f,-1,0,0);
  assert(face.hit&&face.diagonal&&face.x==54&&std::abs(face.distance-.70f)<.001f);
 }
 std::array<Cavern::RayHit,Cavern::RenderWidth*Cavern::RenderHeight> planes{};
 auto rays=[&](unsigned mode){
  assert(s.geometryMode(mode));
  const auto p=g.pose();
  const float sh=std::sin(p.heading),ch=std::cos(p.heading),sp=std::sin(p.pitch),cp=std::cos(p.pitch);
  unsigned k=0,edges=0,miss=0;float worst=0;
  for(int y=0;y<Cavern::RenderHeight;++y)for(int x=0;x<Cavern::RenderWidth;++x,++k){
   const float u=(x+.5f-Cavern::RenderWidth*.5f)/110.f,v=(Cavern::RenderHeight*.5f-y-.5f)/110.f,fw=cp-v*sp;
   const auto h=g.ray(p.x,p.feet+1.35f,p.z,sh*fw+ch*u,sp+v*cp,ch*fw-sh*u);
   if(mode==1){planes[k]=h;continue;}
   const auto& a=planes[k];edges+=h.diagonal;
   if(h.hit!=a.hit||(h.hit&&(h.x!=a.x||h.y!=a.y||h.z!=a.z||h.material!=a.material||h.diagonal!=a.diagonal)))++miss;
   else if(h.hit)worst=std::max(worst,std::abs(h.distance-a.distance));
  }
  if(mode==2){std::printf("plane/triangles: %u diagonals, %u hit mismatches, max depth delta %.7f\n",edges,miss,worst);assert(edges>100&&miss<=1&&worst<0.0001);}
 };
 rays(1);rays(2);
 auto pair=std::make_unique<Session>();assert(pair->forestView(6));assert(pair->geometryMode(1));
 assert(s.forestView(6));assert(s.geometryMode(2));
 for(int i=0;i<360;++i){
  Input v{};v.y=i<290?1:-1;v.x=i<180?0:.5f;
  s.step(v);pair->step(v);assert(s.game().stateHash()==pair->game().stateHash());
  const auto p=g.pose();assert(g.traversable(p.x,p.feet,p.z));
 }
 assert(s.forestView(6));
 Image imgs[3]{},other{};
 for(unsigned m=0;m<3;++m){
  assert(s.geometryMode(m)&&s.drawDistance(64));
  frame(s,imgs[m],false);assert(g.lastGeometryMode()==m);
  frame(s,other,true);assert(imgs[m]==other);
  using T=std::chrono::steady_clock;
  const auto start=T::now();for(int i=0;i<12;++i)frame(s,other,true);
  const auto ms=std::chrono::duration<double,std::milli>(T::now()-start).count()/12.;
  std::printf("shape=%u range=64 steps=%u checks=%u host_frame_ms=%.3f\n",m,g.frameSteps(),g.shapeChecks(),ms);
 }
 unsigned change=0,meshChange=0;
 for(unsigned i=0;i<imgs[0].size();++i){change+=imgs[0][i]!=imgs[1][i];meshChange+=imgs[1][i]!=imgs[2][i];}
 assert(change>1000&&meshChange<=24);
 std::printf("cube to wedge %u pixels; wedge to triangles %u pixels. 360 movement ticks exact.\n",change,meshChange);
 if(argc>1)preview(argv[1],imgs);
 assert(s.forestView(0)&&s.geometryMode(0));unsigned prev=0;
 for(unsigned range:{48u,64u,96u,128u}){
  assert(s.drawDistance(range));frame(s,other,true);
  assert(g.lastDrawDistance()==range&&g.frameSteps()>prev);prev=g.frameSteps();
  std::printf("long-trail range=%u steps=%u peak=%u\n",range,g.frameSteps(),g.maxRaySteps());
 }
}
