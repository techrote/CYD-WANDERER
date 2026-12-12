// Test-only access to the actual prepared-ray routine. No production firmware alteration.
#include "cavern/cavern.hpp"
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cassert>
#include <cstdint>
using namespace tangents;
using namespace tangents::cavern;
namespace tangents::cavern {
struct PreparedRayWitness {
 static Cavern::RayHit trace(const Cavern& c,float x,float y,float z,float dx,float dy,float dz,unsigned& checks){
  Cavern::RayOrigin o{};
  const float p[3]={x,y,z};
  for(unsigned a=0;a<3;++a){o.cell[a]=int(std::floor(p[a]));o.low[a]=p[a]-float(o.cell[a]);o.high[a]=float(o.cell[a]+1)-p[a];}
  o.material=c.material(o.cell[0],o.cell[1],o.cell[2]);
  Cavern::RayY row{};row.dy=dy;row.step=dy>=0?1:-1;
  if(std::abs(dy)<1e-7f)row.delta=row.next=1e30f;
  else{row.delta=std::abs(1.f/dy);row.next=(dy>0?o.high[1]:o.low[1])*row.delta;}
  return c.rayPrepared(o,row,dx,dz,float(c.drawDistance()),c.geometryMode(),checks);
 }
};
}
using Hit=Cavern::RayHit;
static uint32_t bits(float f){uint32_t u;std::memcpy(&u,&f,4);return u;}
static std::array<uint32_t,10> fields(const Hit& h){return {h.hit,h.material,h.axis,h.steps,uint32_t(int32_t(h.x)),uint32_t(int32_t(h.y)),uint32_t(int32_t(h.z)),bits(h.distance),h.diagonal,h.triangulated};}
static uint32_t seed=0x72e932b1;
static uint32_t rng(){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static float fraction(){return float(rng()&0xffffu)/65536.f;}
int main(int argc,char** argv){
 static_assert(Cavern::CrystalRun);
 assert(argc==2);auto* out=std::fopen(argv[1],"wb");assert(out);
 uint64_t count=0,hits=0,diagonals=0,triangles=0,shapeChecks=0,publicDiff=0,steps=0;
 uint64_t imageRays=0,adversarialRays=0;
 auto ray=[&](const Cavern& c,float x,float y,float z,float dx,float dy,float dz){
  unsigned checks=0;const auto h=PreparedRayWitness::trace(c,x,y,z,dx,dy,dz,checks);
  const auto f=fields(h);assert(std::fwrite(f.data(),sizeof(uint32_t),f.size(),out)==f.size());
  uint32_t n=checks;assert(std::fwrite(&n,sizeof(n),1,out)==1);
  const auto publicHit=c.ray(x,y,z,dx,dy,dz);
  publicDiff+=fields(publicHit)!=f;
  ++count;hits+=h.hit;diagonals+=h.diagonal;triangles+=h.triangulated;shapeChecks+=checks;steps+=h.steps;
 };
 for(unsigned geom=0;geom<4;++geom)for(unsigned range:{48u,64u,96u,128u}){
  Cavern c;c.reset();c.drawDistance(range);assert(c.geometryMode(geom));
  for(unsigned view=0;view<7;++view){
   assert(c.forestView(view));const auto p=c.pose();
   const float sh=std::sin(p.heading),ch=std::cos(p.heading),sp=std::sin(p.pitch),cp=std::cos(p.pitch);
   for(int py=0;py<Cavern::RenderHeight;++py){
    const float v=(Cavern::RenderHeight*.5f-py-.5f)/110.f,forward=cp-v*sp,dy=sp+v*cp;
    for(int px=0;px<Cavern::RenderWidth;++px){
     const float u=(px+.5f-Cavern::RenderWidth*.5f)/110.f;
     ray(c,p.x,p.feet+1.35f,p.z,sh*forward+ch*u,dy,ch*forward-sh*u);++imageRays;
    }
   }
  }
  // Finite valid origins, including solid starting cells, exact axis ties,
  // signed near-zero components, and every world boundary. No pose mutation.
  constexpr float directions[]={0.f,-0.f,1e-8f,-1e-8f,1e-7f,-1e-7f,.25f,-.25f,1.f,-1.f};
  for(unsigned k=0;k<16000;++k){
   float x=fraction()*Cavern::SizeX,y=fraction()*Cavern::SizeY,z=fraction()*Cavern::SizeZ;
   if(k%11==0)x=0;else if(k%11==1)x=std::nextafter(float(Cavern::SizeX),0.f);
   if(k%13==0)y=0;else if(k%13==1)y=std::nextafter(float(Cavern::SizeY),0.f);
   if(k%17==0)z=0;else if(k%17==1)z=std::nextafter(float(Cavern::SizeZ),0.f);
   float dx,dy,dz;
   if(k%2){dx=directions[rng()%10];dy=directions[rng()%10];dz=directions[rng()%10];}
   else {dx=2*fraction()-1;dy=2*fraction()-1;dz=2*fraction()-1;}
   if(std::abs(dx)+std::abs(dy)+std::abs(dz)<1e-7f)dx=1;
   ray(c,x,y,z,dx,dy,dz);++adversarialRays;
  }
 }
 assert(!std::fclose(out));assert(count==imageRays+adversarialRays&&diagonals>0&&triangles>0);
 std::printf("{\"rays\":%llu,\"camera_rays\":%llu,\"adversarial_rays\":%llu,\"hits\":%llu,\"diagonal_hits\":%llu,\"triangulated_hits\":%llu,\"shape_checks\":%llu,\"total_steps\":%llu,\"public_oracle_bitwise_differences\":%llu}\n",(unsigned long long)count,(unsigned long long)imageRays,(unsigned long long)adversarialRays,(unsigned long long)hits,(unsigned long long)diagonals,(unsigned long long)triangles,(unsigned long long)shapeChecks,(unsigned long long)steps,(unsigned long long)publicDiff);
}
