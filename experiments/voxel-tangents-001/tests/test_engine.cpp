#include "../common/engine.hpp"
#include "../common/resources.hpp"
#include "../aviator/fixture.hpp"
#include "../isometric/fixture.hpp"
#include "../sideworld/fixtures.hpp"
#include "visions/display/pipeline.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <memory>
#include <new>
#include <thread>
using namespace tangents;
namespace {
unsigned checks=0;bool watch=false;size_t allocations=0;
void check(bool value,const char* expr,int line){++checks;if(!value){std::fprintf(stderr,"ENGINE FAIL line %d: %s\n",line,expr);std::abort();}}
#define CHECK(x) check(bool(x),#x,__LINE__)
uint32_t raster(Engine& game){uint16_t row[320];uint32_t h=2166136261u;for(int y=0;y<240;++y){game.renderRow(y,0,320,row);for(auto v:row){h=(h^uint8_t(v))*16777619u;h=(h^uint8_t(v>>8))*16777619u;}}return h;}
void equalPose(const Status& a,const Status& b){CHECK(a.ticks==b.ticks);CHECK(a.x==b.x&&a.y==b.y&&a.z==b.z);CHECK(a.collected==b.collected&&a.complete==b.complete);}
void timing(){
 auto a=std::make_unique<Engine>(),b=std::make_unique<Engine>();
 for(unsigned mode=0;mode<3;++mode){a->select(Mode(mode),0,123);b->select(Mode(mode),0,123);const auto before=a->metrics().ticks;
  for(int i=0;i<1000;++i)a->advance(1000);
  for(int i=0;i<60;++i)b->step({});
  equalPose(a->status(),b->status());CHECK(a->metrics().ticks-before==60);
  a->restart();const auto start=a->metrics();a->advance(1000000);CHECK(a->metrics().ticks-start.ticks==8);CHECK(a->metrics().droppedTicks-start.droppedTicks==52);CHECK(a->alpha()==0);
  a->pause(true);const auto ticks=a->status().ticks;a->advance(std::numeric_limits<uint32_t>::max());CHECK(a->status().ticks==ticks);a->pause(false);
 }
}
struct ReentrantCompute final:visions::ComputeExecutor {
 Engine* engine=nullptr;bool called=false;
 void forRows(unsigned rows,Function function,void* context)override {
  called=true;const auto before=engine->status();
  CHECK(engine->frameActive());CHECK(!engine->nextScene());CHECK(!engine->pause(true));
  engine->advance(100000);engine->step({1,1});equalPose(before,engine->status());
  function(context,0,rows);
 }
};
void preparationFence(){
 auto game=std::make_unique<Engine>();ReentrantCompute executor;executor.engine=game.get();
 game->computeExecutor(&executor);game->quality(Quality::Balanced);
 CHECK(game->beginFrame(1));CHECK(executor.called);raster(*game);game->endFrame();
 game->computeExecutor(nullptr);CHECK(game->restart());
}
void rowsAndLifecycle(){
 auto game=std::make_unique<Engine>();std::array<uint16_t,Width*Height> whole{};std::array<uint16_t,Width+4> part{};
 for(unsigned mode=0;mode<3;++mode){game->select(Mode(mode),0,321);game->quality(Quality::Balanced);game->calm(true);CHECK(game->beginFrame(1));
  const auto old=game->status();CHECK(!game->selectMode(Mode((mode+1)%3)));CHECK(!game->restart());CHECK(!game->pause(true));CHECK(!game->beginFrame());
  game->step({1,1});game->advance(100000);equalPose(old,game->status());
  for(int y=0;y<Height;++y){game->renderRow(y,0,Width,whole.data()+y*Width);for(int x=0;x<Width;x+=37){const int n=std::min(37,Width-x);part.fill(0xa55a);game->renderRow(y,x,n,part.data()+2);CHECK(part[0]==0xa55a&&part[1]==0xa55a&&part[n+2]==0xa55a);CHECK(std::equal(part.begin()+2,part.begin()+2+n,whole.begin()+y*Width+x));}}
  uint16_t invalid[3]={0xbeef,0xbeef,0xbeef};game->renderRow(0,-1,1,invalid+1);game->renderRow(-1,0,1,invalid+1);game->renderRow(0,319,std::numeric_limits<int>::max(),invalid+1);game->renderRow(0,0,1,nullptr);CHECK(invalid[0]==0xbeef&&invalid[1]==0xbeef&&invalid[2]==0xbeef);
  game->endFrame();game->pause(true);CHECK(game->beginFrame());const auto calm=raster(*game);game->endFrame();CHECK(game->beginFrame());CHECK(calm==raster(*game));game->endFrame();game->pause(false);
  game->quality(Quality::Fast);game->selectMode(Mode((mode+1)%3));game->selectMode(Mode(mode));CHECK(game->settings().quality==Quality::Fast);
 }
 for(unsigned k=0;k<120;++k){CHECK(game->select(Mode(k%3),uint8_t(k%3),k));CHECK(game->beginFrame(float(k%11)/10));raster(*game);game->endFrame();CHECK(game->arenaBytes()<115000);}
}
struct AllocationModel{int fail=0,calls=0,live=0;size_t bytes=0;std::array<std::array<unsigned char,120000>,3> blocks{};};
void* modelAllocate(size_t n,bool dma,void* context){auto& m=*static_cast<AllocationModel*>(context);++m.calls;if(m.calls==m.fail)return nullptr;CHECK(n<=120000);CHECK(dma==(m.calls<3));++m.live;m.bytes+=n;return m.blocks[m.calls-1].data();}
void modelFree(void* p,void* context){CHECK(p!=nullptr);auto& m=*static_cast<AllocationModel*>(context);--m.live;CHECK(m.live>=0);}
void failures(){auto m=std::make_unique<AllocationModel>();for(int fail=1;fail<=4;++fail){*m={};m->fail=fail;StartupResources r;const bool ok=r.acquire(sizeof(Engine),modelAllocate,modelFree,m.get());CHECK(ok==(fail==4));if(!ok){CHECK(m->live==0);CHECK(r.bytes()==0);CHECK(!r.mode()&&!r.strip(0)&&!r.strip(1));}else{CHECK(m->live==3);CHECK(r.bytes()==sizeof(Engine)+10240);CHECK(!r.acquire(sizeof(Engine),modelAllocate,modelFree,m.get()));}r.reset();r.reset();CHECK(m->live==0);}}
struct SceneAdapter:visions::Scene{
 Engine& game;explicit SceneAdapter(Engine& g):game(g){}
 const visions::SceneInfo& info()const override{static const visions::SceneInfo i={"test","test","test","","","",{"","",""},0,0};return i;}
 bool init(visions::Arena&,uint32_t,unsigned)override{return true;}void update(const visions::FrameContext&)override{}
 void renderSpan(int x,int y,int n,uint16_t* p,const visions::RenderContext&)const override{game.renderRow(y,x,n,p);}
 uint64_t stateHash()const override{return game.status().ticks;}
};
struct BorrowSink:visions::display::Sink{
 uint16_t* borrowed=nullptr;std::array<uint16_t,2560> snapshot{};int n=0,submits=0,waits=0,ends=0,failSubmit=0,failWait=0;bool failBegin=false;
 bool beginFrame()override{CHECK(!borrowed);return !failBegin;}
 bool submit(visions::display::Rect r,uint16_t* p)override{CHECK(!borrowed);++submits;if(submits==failSubmit)return false;n=r.width*r.height;CHECK(n<=2560);borrowed=p;for(int i=0;i<n;++i)p[i]=uint16_t((p[i]<<8)|(p[i]>>8));std::copy(p,p+n,snapshot.begin());return true;}
 bool wait()override{CHECK(borrowed);CHECK(std::equal(borrowed,borrowed+n,snapshot.begin()));borrowed=nullptr;return ++waits!=failWait;}
 void endFrame()override{CHECK(!borrowed);++ends;}
};
void service(void* context){auto& game=*static_cast<Engine*>(context);CHECK(game.frameActive());CHECK(!game.nextScene());}
void pipeline(){auto game=std::make_unique<Engine>();SceneAdapter scene(*game);visions::display::Pipeline pipe;visions::display::SerialRows serial;visions::display::FrameStats stats;visions::Palette colors{};std::array<uint16_t,2560> a{},b{};
 visions::display::Config cfg;CHECK(!pipe.configure(cfg,a.data(),a.data(),2560));CHECK(!pipe.configure(cfg,a.data(),b.data(),320));CHECK(pipe.configure(cfg,a.data(),b.data(),2560));CHECK(pipe.scratchBytes()==10240);CHECK(pipe.cacheBytes()==0);
 for(unsigned mode=0;mode<3;++mode)for(int failure=0;failure<4;++failure){game->select(Mode(mode),0,121);game->beginFrame(1);BorrowSink sink;if(failure==1)sink.failBegin=true;if(failure==2)sink.failSubmit=6;if(failure==3)sink.failWait=5;
  const bool ok=pipe.present(scene,{colors,{},-1},sink,serial,stats,{},nullptr,{service,game.get()});CHECK(ok==(failure==0));CHECK(!sink.borrowed);CHECK(stats.completed==ok);if(!failure){CHECK(sink.submits==30&&sink.waits==30&&sink.ends==1);CHECK(stats.transmitted_pixels==76800);}game->endFrame();CHECK(game->restart());
 }
}
void playthroughs(){
 auto game=std::make_unique<Engine>();auto flight=std::make_unique<aviator::Aviator>();
 for(uint8_t scene=0;scene<3;++scene){game->select(Mode::Aviator,scene,aviator::FixtureSeed);flight->reset(scene,aviator::FixtureSeed);unsigned count=0;while(!game->status().complete&&count++<12000){const auto input=aviator::expeditionInput(*flight);game->step(input);flight->tick(input);equalPose(game->status(),flight->status());}CHECK(game->status().complete);CHECK(game->status().collisions==0);std::printf("Integrated flight scene %u complete in %u ticks\n",scene,count);}
 for(const auto& route:sideworld::fixtures::Routes){
  game->select(Mode::Sideworld,route.scene,sideworld::fixtures::Seed);
  for(unsigned tick=0;tick<route.ticks;++tick)game->step(sideworld::fixtures::inputAt(route,tick));
  CHECK(game->status().complete&&game->status().collected==3);
  std::printf("Integrated sideworld %s complete in %u ticks\n",route.name,route.ticks);
 }
 game->select(Mode::Isometric,0,0x12345678);namespace f=isometric::fixture;unsigned ticks=0;
 for(const auto& point:f::Route){unsigned guard=0;while(!f::arrived(game->status(),point)&&guard++<1800){game->step(f::steer(game->status(),point));++ticks;}CHECK(guard<1800);if(point.survey){Input input;input.pressed=Action;game->step(input);++ticks;}}
 CHECK(game->status().complete);std::printf("Integrated rover complete in %u ticks\n",ticks);
}
void steadyAllocation(){auto game=std::make_unique<Engine>();uint16_t row[320];const size_t before=allocations;watch=true;
 for(unsigned round=0;round<18;++round){game->select(Mode(round%3),uint8_t(round%3),round);for(int i=0;i<150;++i){Input input;input.x=(i%9-4)/4.f;input.y=(i%7-3)/3.f;if(i%41==0)input.pressed=Action;game->step(input);}game->beginFrame(.5f);for(int y=0;y<240;++y)game->renderRow(y,0,320,row);game->endFrame();game->pause(true);game->pause(false);}
 watch=false;CHECK(allocations==before);
}
}
__attribute__((noinline)) void* operator new(std::size_t n){if(watch)++allocations;if(void* p=std::malloc(n))return p;throw std::bad_alloc();}
__attribute__((noinline)) void* operator new[](std::size_t n){return ::operator new(n);}__attribute__((noinline)) void operator delete(void* p)noexcept{std::free(p);}__attribute__((noinline)) void operator delete[](void* p)noexcept{std::free(p);}__attribute__((noinline)) void operator delete(void* p,std::size_t)noexcept{std::free(p);}__attribute__((noinline)) void operator delete[](void* p,std::size_t)noexcept{std::free(p);}
int main(){timing();preparationFence();rowsAndLifecycle();failures();pipeline();playthroughs();steadyAllocation();std::printf("PASS integrated engine: %u checks; engine=%zu storage=%zu; allocation calls=%zu\n",checks,sizeof(Engine),Engine::storageBytes(),allocations);}
