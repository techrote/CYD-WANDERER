#pragma once
#include <cstddef>
namespace tangents {
// The adapter supplies its real capability-aware allocator. The same protocol
// is exercised with each allocation failing independently in native tests.
class StartupResources {
 public:
  using Allocate=void*(*)(size_t,bool,void*);
  using Release=void(*)(void*,void*);
  bool acquire(size_t modeBytes,Allocate allocate,Release release,void* context){
    if(mode_||strips_[0]||strips_[1]||!allocate||!release)return false;
    free_=release;context_=context;
    for(auto& p:strips_){p=allocate(5120,true,context);if(!p){reset();return false;}}
    mode_=allocate(modeBytes,false,context);if(!mode_){reset();return false;}
    bytes_=10240+modeBytes;return true;
  }
  void reset(){if(free_){if(mode_)free_(mode_,context_);for(auto p:strips_)if(p)free_(p,context_);}mode_=nullptr;strips_[0]=strips_[1]=nullptr;bytes_=0;}
  void* mode()const{return mode_;}void* strip(unsigned i)const{return i<2?strips_[i]:nullptr;}
  size_t bytes()const{return bytes_;}
 private:void* strips_[2]{};void* mode_=nullptr;Release free_=nullptr;void* context_=nullptr;size_t bytes_=0;
};
}
