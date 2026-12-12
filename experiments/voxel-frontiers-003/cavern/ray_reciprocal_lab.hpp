#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
namespace tangents::cavern::raylab {
// Exact binary32 reciprocal candidate for round-to-nearest-even. Approximate
// seeds are never accepted as answers without a proof of correct rounding.
// For normal |d|=M*2^(e-23), M in [2^23,2^24), M!=2^23,
// the reciprocal has exponent -e-1 and significand roundEven(2^47/M).
// All integer products fit 49 bits. Checking the two rounding midpoints
// needs no FP approximation assumptions; a failed certificate falls back to
// the original binary32 division. Exponent extremes/exceptional values also
// take that original path. Input sign is irrelevant after the existing abs.
static_assert(sizeof(float)==4&&std::numeric_limits<float>::is_iec559&&std::numeric_limits<float>::digits==24,
 "guarded reciprocal requires binary32");
inline uint32_t recipBits(float f){uint32_t b;std::memcpy(&b,&f,4);return b;}
inline float recipFloat(uint32_t b){float f;std::memcpy(&f,&b,4);return f;}
template<unsigned B>constexpr std::array<float,1u<<B> reciprocalSeeds(){
 std::array<float,1u<<B> table{};
 for(unsigned i=0;i<table.size();++i)table[i]=1.f/(1.f+(float(i)+.5f)/float(table.size()));
 return table;
}
template<unsigned B>inline constexpr auto ReciprocalSeeds=reciprocalSeeds<B>();
struct ReciprocalEvidence {uint64_t direct=0,seed=0,corrected1=0,corrected2=0,fallback=0;};
template<unsigned B,bool Count=false>inline float guardedAbsReciprocal(float d,ReciprocalEvidence* evidence=nullptr){
 static_assert(B==8||B==11,"independently measured seed profiles only");
 const auto b=recipBits(d)&0x7fffffffu;
 const unsigned exponent=b>>23, mantissa=b&0x7fffffu;
 if(exponent>1&&exponent<253){
  if(!mantissa){
   if constexpr(Count)++evidence->direct;
   return recipFloat((254u-exponent)<<23);
  }
  const unsigned m=mantissa|0x800000u;
  const float normalized=recipFloat(0x3f800000u|mantissa);
  float q=ReciprocalSeeds<B>[mantissa>>(23-B)];
  q=q*(2.f-normalized*q);
  if constexpr(B==8)q=q*(2.f-normalized*q);
  const uint32_t bits=recipBits(q);
  // N=2^24 is allowed for an initial rounded estimate of exactly 1;
  // the midpoint proof still decides its admission (nonpower inputs
  // do not round there). An unexpected estimate simply uses division.
  if(bits>=0x3f000000u&&bits<=0x3f800000u){
   unsigned n=bits==0x3f800000u?0x1000000u:(bits&0x7fffffu)|0x800000u;
   int64_t residual=(int64_t(1)<<47)-int64_t(uint64_t(m)*n);
   for(unsigned i=0;i<3;++i){
    const int64_t twice=2*residual;
    const auto bound=int64_t(m);
    const bool tie=twice==bound||twice==-bound;
    if((twice>-bound&&twice<bound)||(tie&&!(n&1u))){
     if constexpr(Count){
      if(i==0)++evidence->seed;else if(i==1)++evidence->corrected1;else ++evidence->corrected2;
     }
     const unsigned e=253u-exponent;
     return n==0x1000000u?recipFloat((e+1u)<<23):recipFloat((e<<23)|(n&0x7fffffu));
    }
    if(residual>0&&n<0x1000000u){++n;residual-=m;}
    else if(residual<0&&n>0x800000u){--n;residual+=m;}
    else break;
   }
  }
 }
 if constexpr(Count)++evidence->fallback;
 return std::abs(1.f/d);
}
}
