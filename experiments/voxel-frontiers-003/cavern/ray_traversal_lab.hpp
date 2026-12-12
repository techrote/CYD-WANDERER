#pragma once
#include <cstdint>
#include <cstring>
#include <algorithm>
namespace tangents::cavern::raylab {
// Retain each rounded addition. Nonnegative event times are nondecreasing.
inline unsigned groupedAdvance(float& next,float delta,float stop){
 unsigned count=0;
 while(next<stop){
  const float a=next+delta,b=a+delta,c=b+delta;
  if(c<stop){next=c+delta;count+=4;continue;}
  if(!(a<stop)){next=a;return count+1;}
  if(!(b<stop)){next=b;return count+2;}
  next=c;return count+3;
 }
 return count;
}
template<unsigned N>
inline unsigned sharedAdvance(const float (&events)[N],float& next,float delta,float stop){
 unsigned lo=0,hi=N;
 while(lo<hi){const unsigned mid=lo+(hi-lo)/2;if(events[mid]<stop)lo=mid+1;else hi=mid;}
 if(lo<N){next=events[lo];return lo;}
 // Defensive path beyond the validated in-world bound.
 next=events[N-1];unsigned count=N-1;
 while(next<stop){next+=delta;++count;}
 return count;
}

// Exact shortcut for the recurrence while both the starting and ending
// values stay in a single normal binary32 binade. The float's positive bit
// pattern is a monotone integer significand coordinate within that binade.
// If delta/ULP is not a half-integer, every rounded add has a constant
// integer increment. At a half-integer, an even current significand yields
// an even increment (ties-to-even); an odd start takes one scalar add.
// Never jump across a binade edge. All unsupported cases use the original
// rounded float addition. Assumes round-to-nearest-even and strict FP.
inline uint32_t floatBits(float f){uint32_t b;std::memcpy(&b,&f,4);return b;}
inline float fromBits(uint32_t b){float f;std::memcpy(&f,&b,4);return f;}
inline unsigned binadeAdvance(float& next,float delta,float stop){
 unsigned count=0;
 const uint32_t db=floatBits(delta),sb=floatBits(stop);
 const unsigned de=(db>>23)&255u,dm=(db&0x7fffffu)|0x800000u;
 while(next<stop){
  const uint32_t nb=floatBits(next);const unsigned ne=(nb>>23)&255u;
  if(!(nb&0x80000000u)&&!(db&0x80000000u)&&!(sb&0x80000000u)&&
     de>0&&ne>de&&ne<255&&ne-de<=24&&sb<=0x7f800000u){
   const unsigned shift=ne-de,half=1u<<(shift-1),rem=dm&((1u<<shift)-1),whole=dm>>shift;
   const bool tie=rem==half;
   if(!tie||!(nb&1u)){
    const unsigned inc=whole+(tie?(whole&1u):unsigned(rem>half));
    const uint32_t last=((ne+1u)<<23)-1u,cap=sb<last?sb:last;
    if(inc&&cap>=nb&&inc<=(cap-nb)/4u){
     const unsigned n=(cap-nb)/inc;
     next=fromBits(nb+n*inc);count+=n;continue;
    }
   }
  }
  next+=delta;++count;
 }
 return count;
}
template<unsigned N>
inline unsigned fastSharedAdvance(const float (&events)[N],float& next,float delta,float stop){
 static_assert(N>=4,"small Y event prefix");
 // Most vertical prefixes have zero, one or two crossings. Avoid a full
 // binary search on that hot path; retain the exact search for longer runs.
 if(!(next<stop))return 0;
 if(!(events[1]<stop)){next=events[1];return 1;}
 if(!(events[2]<stop)){next=events[2];return 2;}
 if(!(events[3]<stop)){next=events[3];return 3;}
 return sharedAdvance(events,next,delta,stop);
}
inline unsigned floatAxis(float x,float y,float z){return x<y?(x<z?0:2):(y<z?1:2);}
inline unsigned keyAxis(const uint32_t (&q)[3]){return q[0]<q[1]?(q[0]<q[2]?0:2):(q[1]<q[2]?1:2);}
template<unsigned Fraction>
struct FixedTimes {
 static_assert(Fraction==16||Fraction==20,"audited fractions only");
 static constexpr uint32_t Max=0x3fffffffu,Scale=1u<<Fraction;
 static constexpr float Inv=1.f/float(Scale);
 uint32_t next[3]{},delta[3]{};
 bool active=false;
 static uint32_t encode(float x){
  // All valid DDA times are nonnegative. Clip before conversion (including
  // sentinel 1e30); saturation is far beyond supported range <=128.
  if(x>=float(Max)*Inv)return Max;
  if(!(x>0.f))return 0;
  return uint32_t(x*float(Scale));
 }
 static float decode(uint32_t x){return float(x)*Inv;}
 void begin(float nx,float ny,float nz,float tx,float ty,float tz){
  next[0]=encode(nx);next[1]=encode(ny);next[2]=encode(nz);
  delta[0]=encode(tx);delta[1]=encode(ty);delta[2]=encode(tz);active=true;
 }
 unsigned axis()const{return keyAxis(next);}
 void advance(unsigned a){const uint32_t sum=next[a]+delta[a];next[a]=sum>Max?Max:sum;}
 float leave(float limit)const{const float t=decode(next[axis()]);return t<limit?t:limit;}
};
// Exact mixed path: quantize *current binary32 event* after every original
// addition, never an independently rounded integer recurrence. Q16 monotonic
// truncation/saturation makes different keys a proof of order. A min-key tie,
// including sentinel saturation or signed zero, falls back to the original
// strict binary32 comparisons. Depth and shape leave retain original floats.
struct MixedTimes {
 uint32_t next[3]{};
 void begin(float x,float y,float z){refresh(0,x);refresh(1,y);refresh(2,z);}
 void refresh(unsigned a,float v){next[a]=FixedTimes<16>::encode(v);}
 unsigned axis(float x,float y,float z)const{
  const unsigned a=keyAxis(next);const auto k=next[a];
  if((a!=0&&next[0]==k)||(a!=1&&next[1]==k)||(a!=2&&next[2]==k))
   return floatAxis(x,y,z);
  return a;
 }
};

// Exact event encoding. IEEE nonnegative binary32 bit patterns are ordered
// unsigned; canonicalise signed zero *only* for comparisons, not hit depth.
// The certified camera DDA supplies finite nonnegative times and deltas,
// including the finite 1e30 sentinel. Decode hit/shape times without change.
struct BitTimes {
 uint32_t next[3]{};
 float delta[3]{};
 bool active=false;
 static uint32_t encode(float x){return floatBits(x)&0x7fffffffu;}
 static float decode(uint32_t x){return fromBits(x);}
 static bool exceeds(uint32_t event,uint32_t limit){return (event&0x7fffffffu)>limit;}
 void begin(float nx,float ny,float nz,float tx,float ty,float tz){
  next[0]=floatBits(nx);next[1]=floatBits(ny);next[2]=floatBits(nz);
  delta[0]=tx;delta[1]=ty;delta[2]=tz;active=true;
 }
 unsigned axis()const{
  const uint32_t q[3]={next[0]&0x7fffffffu,next[1]&0x7fffffffu,next[2]&0x7fffffffu};
  return keyAxis(q);
 }
 void advance(unsigned a){next[a]=floatBits(fromBits(next[a])+delta[a]);}
 float leave(float limit)const{
  return std::min({fromBits(next[0]),fromBits(next[1]),fromBits(next[2]),limit});
 }
};
// A materially different mixed integer suffix: for each axis cache the
// rounded integer ULP increment valid within its current normal binade.
// On a same-binade non-tie (or even tie) event, add integer significands.
// At the binade edge, odd ties, subnormal/zero or other unsupported cases,
// execute the original rounded float add and re-certify the increment.
// No approximation to the accumulated binary32 event times is introduced.
struct ExactEventTimes : BitTimes {
 uint32_t increments[3]{},caps[3]{},deltaBits[3]{};
 void certify(unsigned a){
  increments[a]=0;
  const uint32_t nb=next[a],db=deltaBits[a];
  const unsigned ne=(nb>>23)&255u,de=(db>>23)&255u;
  if((nb|db)&0x80000000u||de==0||ne<=de||ne==255||ne-de>24)return;
  const unsigned shift=ne-de,half=1u<<(shift-1),dm=(db&0x7fffffu)|0x800000u;
  const unsigned rem=dm&((1u<<shift)-1),whole=dm>>shift;
  if(rem==half&&(nb&1u))return;
  const unsigned inc=whole+(rem==half?(whole&1u):unsigned(rem>half));
  if(!inc)return;
  increments[a]=inc;caps[a]=(((ne+1u)<<23)-1u)-inc;
 }
 void begin(float nx,float ny,float nz,float tx,float ty,float tz){
  BitTimes::begin(nx,ny,nz,tx,ty,tz);
  for(unsigned a=0;a<3;++a){deltaBits[a]=floatBits(delta[a]);certify(a);}
 }
 void advance(unsigned a){
  if(increments[a]&&next[a]<=caps[a])next[a]+=increments[a];
  else {BitTimes::advance(a);certify(a);}
 }
};
}
