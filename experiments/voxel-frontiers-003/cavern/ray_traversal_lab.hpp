#pragma once
#include <cstdint>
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
}
