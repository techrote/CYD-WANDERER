#pragma once
#include "ray_cost_lab.hpp"
namespace tangents::cavern::raylab {
// Each image measures exactly one phase. No nested phase timing and no
// multi-phase row accumulator. Keep each probe on its original worker.
static_assert(CAVERN_LAB_LEAN_COST>=0&&CAVERN_LAB_LEAN_COST<=7,"phase index");
constexpr Phase LeanPhase=static_cast<Phase>(CAVERN_LAB_LEAN_COST);
struct LeanRow {
 uint64_t ticks=0;
 uint32_t samples=0,probes=0;
};
struct LeanTotals {
 uint64_t ticks=0,clockPair=0,jobWall=0;
 uint32_t samples=0,probes=0,rows=0,jobs=0;
 void add(const LeanRow& row){ticks+=row.ticks;samples+=row.samples;probes+=row.probes;}
};
template<Phase P>
struct LeanProbe {
 LeanRow* row;uint32_t stamp;
 explicit LeanProbe(LeanRow* r):row(r),stamp(0){if constexpr(P==LeanPhase)if(row)stamp=now();}
 ~LeanProbe(){if constexpr(P==LeanPhase)if(row){row->ticks+=uint32_t(now()-stamp);++row->probes;}}
};
struct LeanTraversal {
 LeanRow* row;
 uint32_t stamp=0;
 bool active=false;
 explicit LeanTraversal(LeanRow* r):row(r){mark<Reciprocal>();}
 template<Phase P> void mark(){
  if constexpr(LeanPhase>=Reciprocal&&LeanPhase<=Suffix){
   if(row){
    if(active){row->ticks+=uint32_t(now()-stamp);++row->probes;active=false;}
    if constexpr(P==LeanPhase){stamp=now();active=true;}
   }
  }
 }
 ~LeanTraversal(){if constexpr(LeanPhase>=Reciprocal&&LeanPhase<=Suffix)if(row&&active){row->ticks+=uint32_t(now()-stamp);++row->probes;}}
};
}
