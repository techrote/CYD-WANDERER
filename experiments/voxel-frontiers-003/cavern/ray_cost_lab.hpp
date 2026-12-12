#pragma once
#include <cstdint>
#if !defined(__XTENSA__)
#include <chrono>
#endif
namespace tangents::cavern::raylab {
// Separate diagnostic build only. Unsigned subtraction handles a single
// wrap over a short sampled phase. Per-core deltas never cross a join.
enum Phase:unsigned { Direction, Reciprocal, Prefix, Suffix, Shape, Shade, RowSetup, FrameSetup, JobWall, ClockPair, Phases };
inline uint32_t now(){
#if defined(__XTENSA__)
 uint32_t value;asm volatile("rsr.ccount %0":"=a"(value)::"memory");return value;
#else
 return uint32_t(std::chrono::duration_cast<std::chrono::nanoseconds>(
  std::chrono::steady_clock::now().time_since_epoch()).count());
#endif
}
struct Cost {
 uint64_t ticks[Phases]{};
 uint32_t rays=0,ddaRays=0,materialReads=0,shapedCalls=0,logical=0,skipped=0,rows=0,jobs=0;
 void add(const Cost& other){
  for(unsigned i=0;i<Phases;++i)ticks[i]+=other.ticks[i];
  rays+=other.rays;ddaRays+=other.ddaRays;materialReads+=other.materialReads;shapedCalls+=other.shapedCalls;
  logical+=other.logical;skipped+=other.skipped;rows+=other.rows;jobs+=other.jobs;
 }
};
// Prefix includes bounds and state reconstruction. Suffix is inclusive of
// Shape; subtract its nested duration only for a labelled indicative split.
struct Scope{
 Cost* cost;Phase phase;uint32_t stamp;
 Scope(Cost* c,Phase p):cost(c),phase(p),stamp(c?now():0){}
 void mark(Phase p){if(cost){const auto end=now();cost->ticks[phase]+=uint32_t(end-stamp);stamp=end;}phase=p;}
 ~Scope(){if(cost)cost->ticks[phase]+=uint32_t(now()-stamp);}
};
}
