#pragma once
#include "contracts.hpp"
#include "input.hpp"
#include "progress.hpp"
#ifndef TANGENT_ONLY
#define TANGENT_ONLY -1
#endif
#if TANGENT_ONLY < 0 || TANGENT_ONLY == 0
#include "../aviator/aviator.hpp"
#endif
#if TANGENT_ONLY < 0 || TANGENT_ONLY == 1
#include "../sideworld/sideworld.hpp"
#endif
#if TANGENT_ONLY < 0 || TANGENT_ONLY == 2
#include "../isometric/isometric.hpp"
#endif
#include <new>
#include <utility>
#include "visions/compute.h"

namespace tangents {
static_assert(TANGENT_ONLY>=-1&&TANGENT_ONLY<=2,"Invalid single-mode build");
constexpr Mode DefaultMode = TANGENT_ONLY < 0 ? Mode::Aviator : Mode(TANGENT_ONLY);
struct Metrics { uint32_t ticks=0,droppedTicks=0,frames=0,transitions=0,rejectedMutations=0; };
union ModeStorage {
#if TANGENT_ONLY < 0 || TANGENT_ONLY == 0
  aviator::Aviator aviator;
#endif
#if TANGENT_ONLY < 0 || TANGENT_ONLY == 1
  sideworld::Sideworld sideworld;
#endif
#if TANGENT_ONLY < 0 || TANGENT_ONLY == 2
  isometric::Isometric isometric;
#endif
  ModeStorage(){} ~ModeStorage(){}
};
class Engine {
 public:
  Engine();~Engine();
  Engine(const Engine&)=delete;Engine& operator=(const Engine&)=delete;
  bool select(Mode mode,uint8_t scene,uint32_t seed);
  bool selectMode(Mode mode);bool restart();bool nextScene();bool pause(bool value);
  bool continueExpedition();
  bool exportProgress(uint8_t*,size_t)const;
  bool importProgress(const uint8_t*,size_t);
  uint32_t completedScenes(Mode m)const{return unsigned(m)<3?completed_[unsigned(m)]:0;}
  uint32_t progressRevision()const{return progressRevision_;}
  unsigned expeditionCompleted()const;
  unsigned expeditionTotal()const;
  unsigned optionalCount()const;unsigned optionalTotal()const;
  static uint8_t firstExpeditionScene(Mode m){return m==Mode::Isometric?1:3;}
  void menu();void help();void focusLost();void key(Key,bool down);
  void pointer(bool down,int x,int y,bool valid=true);
  void quality(Quality);void calm(bool);void guidance(bool);
  void computeExecutor(visions::ComputeExecutor* executor){if(mutableNow())compute_=executor;}
  void advance(uint32_t elapsedMicroseconds);
  void step(const Input&); // ordinary deterministic input, never a state edit
  bool beginFrame(float alpha=-1);void endFrame(){frameActive_=false;}
  void renderRow(int y,int x,int count,uint16_t* out)const;
  Status status()const;WorkCounters counters()const;
  Mode mode()const{return mode_;}bool paused()const{return paused_;}
  bool helpVisible()const{return help_;}bool frameActive()const{return frameActive_;}
  const Metrics& metrics()const{return metrics_;}
  const RenderSettings& settings()const{return settings_[unsigned(mode_)<3?unsigned(mode_):0];}
  float alpha()const{return float(phase_)/1000000.f;}
  size_t arenaBytes()const;
  static constexpr size_t storageBytes(){return sizeof(ModeStorage);}
  uint8_t sceneCount()const;const char* sceneName(uint8_t)const;
  static uint8_t sceneCountFor(Mode);
  static bool supported(Mode m){
#if TANGENT_ONLY < 0
    return unsigned(m)<3;
#else
    return unsigned(m)==unsigned(TANGENT_ONLY);
#endif
  }
  static const char* modeName(Mode);
 private:
  template<class F> decltype(auto) visit(F&& f){
    switch(mode_){
#if TANGENT_ONLY < 0 || TANGENT_ONLY == 0
      case Mode::Aviator:return f(storage_.aviator);
#endif
#if TANGENT_ONLY < 0 || TANGENT_ONLY == 1
      case Mode::Sideworld:return f(storage_.sideworld);
#endif
#if TANGENT_ONLY < 0 || TANGENT_ONLY == 2
      case Mode::Isometric:return f(storage_.isometric);
#endif
      default:
#if TANGENT_ONLY < 0 || TANGENT_ONLY == 0
        return f(storage_.aviator);
#elif TANGENT_ONLY == 1
        return f(storage_.sideworld);
#else
        return f(storage_.isometric);
#endif
    }
  }
  template<class F> decltype(auto) visit(F&& f)const {
    return const_cast<Engine*>(this)->visit([&](auto& m)->decltype(auto){return f(std::as_const(m));});
  }
  void construct();void destroy();void command(UiCommand);
  bool mutableNow(){if(frameActive_){++metrics_.rejectedMutations;return false;}return true;}
  void drawOverlay(int y,int x,int count,uint16_t* out)const;
  void observeCompletion();
  void observeFrontier();
  ModeStorage storage_;Mode mode_=DefaultMode;InputRouter input_;
  RenderSettings settings_[3]{};uint8_t scenes_[3]{};
  uint32_t seeds_[3]{0x41564941u,0x53494445u,0x524f5645u};uint32_t phase_=0;
  uint32_t completed_[3]{},progressRevision_=0;
  uint8_t frontier_[16]{};
  Metrics metrics_;bool paused_=false,help_=false,frameActive_=false,restartArmed_=false;
  Status frameStatus_{};char title_[44]{},progress_[16]{},detail_[48]{};
#if TANGENT_ONLY < 0 || TANGENT_ONLY == 0
  char navigation_[56]{}; // frame-owned flight objective/target instruments
#endif
  visions::ComputeExecutor* compute_=nullptr; // borrowed only during joined prepare
};
}
