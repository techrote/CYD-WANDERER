// Independent exact binary32 mirror-product and direction qualification.
#include "cavern/ray_setup_lab.hpp"
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <stdexcept>
using namespace tangents::cavern::raylab;
static uint32_t bits(float f){uint32_t b;std::memcpy(&b,&f,4);return b;}
static uint32_t rng=0x6a4d3e19u;
static float unit(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return float(rng>>8)/16777216.f;}
int main(){try{
 uint64_t products=0,dirs=0;
 for(unsigned i=0;i<4096;++i){
  const float heading=(unit()-.5f)*6.28318530718f;
  float sh=std::sin(heading),ch=std::cos(heading);
  if(i==0){sh=0.f;ch=1.f;}if(i==1){sh=-0.f;ch=1.f;}if(i==2){sh=1.f;ch=-0.f;}
  const float pitch=(unit()-.5f)*1.2f,sp=std::sin(pitch),cp=std::cos(pitch);
  UProducts table;prepareUProducts(table,sh,ch);
  for(unsigned x=0;x<320;++x){
   const float u=(x+.5f-160.f)/220.f;
   const auto p=readUProduct(table,x);
   if(bits(p.x)!=bits(ch*u)||bits(p.z)!=bits(sh*u))throw std::runtime_error("mirrored products mismatch");products+=2;
   for(unsigned y:{0u,1u,60u,119u,120u,180u,238u,239u}){
    const float v=(120.f-y-.5f)/220.f,fw=cp-v*sp;
    if(bits(sh*fw+p.x)!=bits(sh*fw+ch*u)||bits(ch*fw-p.z)!=bits(ch*fw-sh*u))throw std::runtime_error("mirrored directions mismatch");
    dirs+=2;
   }
  }
 }
 std::cout<<"{\"products\":"<<products<<",\"direction_components\":"<<dirs<<",\"mismatches\":0,\"projection_cache_bytes\":"<<sizeof(UProducts)<<"}\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
