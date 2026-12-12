// Independent exhaustive mantissa and randomized exponent certificate campaign.
#include "cavern/ray_reciprocal_lab.hpp"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <vector>
#include <cstdint>
#include <stdexcept>
#include <iomanip>
using namespace tangents::cavern::raylab;
static uint32_t rng=0x974d124bu;
static uint32_t next(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static float original(float x){return std::abs(1.f/x);}
template<unsigned B>void check(float d,ReciprocalEvidence& e){
 volatile float x=d;
 const float a=original(x),b=guardedAbsReciprocal<B,true>(x,&e);
 if(recipBits(a)!=recipBits(b)&&!(std::isnan(a)&&std::isnan(b)))throw std::runtime_error("reciprocal mismatch");
}
template<unsigned B>void exact(){
 ReciprocalEvidence e;
 for(uint32_t m=0;m<0x800000u;++m)check<B>(recipFloat(0x3f800000u|m),e);
 // Normalized mantissa proof covers exponent shifts; check random exponents
 // and signs, exceptional endpoints and renderer near-zero thresholds too.
 for(unsigned i=0;i<4000000;++i)check<B>(recipFloat(next()),e);
 for(unsigned exponent=0;exponent<256;++exponent)for(unsigned m:{0u,1u,2u,0x7ffffdu,0x7ffffeu,0x7fffffu})
 for(uint32_t sign:{0u,0x80000000u})check<B>(recipFloat(sign|(exponent<<23)|m),e);
 for(float d:{1e-7f,-1e-7f,1.f,-1.f,0.f,-0.f,1.8f,-1.8f})
 for(float x:{d,std::nextafter(d,0.f),std::nextafter(d,std::numeric_limits<float>::infinity())})check<B>(x,e);
 std::cout<<"{\"profile\":"<<B<<",\"checks\":"<<(e.direct+e.seed+e.corrected1+e.corrected2+e.fallback)
 <<",\"direct\":"<<e.direct<<",\"seed\":"<<e.seed<<",\"corrected1\":"<<e.corrected1<<",\"corrected2\":"<<e.corrected2<<",\"fallback\":"<<e.fallback<<",\"mismatches\":0}\n";
}
template<unsigned B>void timing(const std::vector<float>& directions){
 using Clock=std::chrono::steady_clock;
 std::vector<float> output(directions.size());
 auto probe=[&](bool candidate){
  const auto start=Clock::now();
  if(candidate)for(size_t i=0;i<directions.size();++i)output[i]=guardedAbsReciprocal<B>(directions[i]);
  else for(size_t i=0;i<directions.size();++i)output[i]=original(directions[i]);
  const auto stop=Clock::now();
  uint64_t digest=0;for(float x:output)digest=(digest^recipBits(x))*1099511628211ull;
  return std::pair<double,uint64_t>{std::chrono::duration<double,std::micro>(stop-start).count(),digest};
 };
 const auto expected=probe(false).second;
 if(probe(true).second!=expected)throw std::runtime_error("timing input mismatch");
 for(unsigned pair=0;pair<8;++pair)for(unsigned arm:{0u,1u,1u,0u}){
  const auto sample=probe(arm);
  if(sample.second!=expected)throw std::runtime_error("timing output mismatch");
  std::cout<<"{\"timing\":true,\"profile\":"<<B<<",\"pair\":"<<pair<<",\"candidate\":"<<arm<<",\"us\":"<<std::setprecision(10)<<sample.first<<",\"values\":"<<directions.size()<<"}\n";
 }
}
int main(){try{
 exact<8>();exact<11>();
 std::vector<float> dirs;dirs.reserve(1000000);
 for(unsigned i=0;i<1000000;++i){
  // Deliberately include full normal renderer direction scale; no singulars.
  const unsigned exponent=104u+(next()%25u),mantissa=next()&0x7fffffu;
  const float d=recipFloat((exponent<<23)|mantissa|(next()&0x80000000u));dirs.push_back(d);
 }
 timing<8>(dirs);timing<11>(dirs);return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
