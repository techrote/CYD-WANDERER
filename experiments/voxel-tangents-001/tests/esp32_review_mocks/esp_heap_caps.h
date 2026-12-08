#pragma once
#include <cassert>
#include <cstdlib>
#include <vector>
constexpr unsigned MALLOC_CAP_INTERNAL=1,MALLOC_CAP_DMA=2,MALLOC_CAP_8BIT=4;
namespace esp32_review {
struct Allocation {void* p;size_t bytes;unsigned caps;};
inline std::vector<Allocation> allocations;
inline unsigned allocationCalls=0,failAllocation=0;
}
inline void* heap_caps_malloc(size_t bytes,unsigned caps){
 ++esp32_review::allocationCalls;
 if(esp32_review::allocationCalls==esp32_review::failAllocation)return nullptr;
 void* p=std::malloc(bytes);if(p)esp32_review::allocations.push_back({p,bytes,caps});return p;
}
inline void heap_caps_free(void* p){
 if(!p)return;
 for(auto it=esp32_review::allocations.begin();it!=esp32_review::allocations.end();++it)
  if(it->p==p){std::free(p);esp32_review::allocations.erase(it);return;}
 assert(false&&"unknown or double release");
}
inline size_t heap_caps_get_largest_free_block(unsigned){return 180000;}
