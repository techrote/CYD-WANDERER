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
}
