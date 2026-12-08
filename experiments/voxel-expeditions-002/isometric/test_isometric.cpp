#include "isometric.hpp"
#include "fixture.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <new>
#include <string>
#include <vector>

using namespace tangents;
using tangents::isometric::Isometric;
namespace fixture=tangents::isometric::fixture;
namespace {
bool forbidAllocations=false;
size_t allocationCount=0;
uint32_t frameHash(const Isometric& game) {
  uint32_t h=2166136261u;uint16_t row[Width];
  for(int y=0;y<Height;++y) {
    game.renderRow(y,0,Width,row);
    for(uint16_t pixel:row) {h^=pixel;h*=16777619u;}
  }
  return h;
}
void capture(const Isometric& game,const std::string& path) {
  std::ofstream file(path,std::ios::binary);
  file<<"P6\n"<<Width<<" "<<Height<<"\n255\n";
  uint16_t row[Width];
  for(int y=0;y<Height;++y) {
    game.renderRow(y,0,Width,row);
    for(uint16_t pixel:row) {
      const char rgb[]={char(((pixel>>11)&31)*255/31),char(((pixel>>5)&63)*255/63),char((pixel&31)*255/31)};
      file.write(rgb,3);
    }
  }
  assert(file.good());
}
void geometry() {
  Isometric game;game.reset(0,321);
  assert(game.heightAt(-1,0)==0&&game.heightAt(0,-1)==0);
  assert(game.heightAt(INT_MAX,INT_MIN)==0&&game.materialAt(INT_MAX,0)==0);
  assert(game.heightAt(11,8)==2&&game.heightAt(12,8)==3&&game.heightAt(13,8)==4);
  assert(game.heightAt(21,21)==4&&game.heightAt(22,21)==5&&game.heightAt(23,21)==6&&game.heightAt(24,21)==7);
  assert(game.heightAt(6,16)==0&&game.heightAt(7,16)==2&&game.heightAt(16,16)==4);
  assert(game.heightAt(26,6)==2&&game.heightAt(25,6)==7);
  assert(!game.traversable(6.99f,16.5f,2));
  assert(!game.traversable(14.5f,12.5f,2));
  assert(!game.traversable(std::numeric_limits<float>::infinity(),0,0));
  assert(!game.traversable(std::numeric_limits<float>::quiet_NaN(),0,0));
  assert(!game.traversable(5.5f,5.5f,INT_MIN));
  assert(!game.traversable(5.5f,5.5f,INT_MAX));
  assert(game.traversable(12.5f,8.5f,2));
  assert(game.traversable(13.5f,8.5f,3));
  // Independent graph witness reads only actual terrain samples.
  std::array<uint8_t,1024> visited{};std::array<int,1024> queue{};
  unsigned begin=0,end=0;queue[end++]=5*32+5;visited[5*32+5]=1;
  constexpr int directions[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
  while(begin<end) {
    const int cell=queue[begin++],x=cell%32,z=cell/32;
    for(const auto& d:directions) {
      const int nx=x+d[0],nz=z+d[1];
      if(nx<0||nz<0||nx>=32||nz>=32)continue;
      const int h=game.heightAt(nx,nz);
      if(!h||std::abs(h-game.heightAt(x,z))>1||visited[nz*32+nx])continue;
      visited[nz*32+nx]=1;queue[end++]=nz*32+nx;
    }
  }
  for(const auto& point:fixture::Route)assert(visited[int(point.z)*32+int(point.x)]);
  std::printf("geometry_reachable_cells=%u storage_bytes=%zu projected_tiles=%u\n",end,game.storageBytes(),game.projectedTiles());
}
void rowsAndPicking() {
  Isometric game;game.reset(0,0x16fa1234);
  RenderSettings settings;settings.quality=Quality::Balanced;game.prepare(1,settings);
  std::array<uint16_t,Width*Height> balanced{};
  uint16_t reference[Width+2],partial[Width+2];
  for(int y=0;y<Height;++y)game.renderRow(y,0,Width,balanced.data()+y*Width);
  settings.quality=Quality::Reference;game.prepare(1,settings);
  for(int y=0;y<Height;++y) {
    reference[0]=reference[Width+1]=0x5678;
    game.renderRow(y,0,Width,reference+1);
    assert(reference[0]==0x5678&&reference[Width+1]==0x5678);
    assert(std::equal(reference+1,reference+Width+1,balanced.begin()+y*Width));
    for(int x=0;x<Width;x+=37) {
      const int count=std::min(37,Width-x);
      std::fill(std::begin(partial),std::end(partial),0xa55a);
      game.renderRow(y,x,count,partial+1);
      assert(partial[0]==0xa55a&&partial[count+1]==0xa55a);
      assert(std::equal(partial+1,partial+count+1,reference+1+x));
    }
  }
  uint16_t guard[3]={0xbeef,0xbeef,0xbeef};
  constexpr int bad[][3]={{-1,0,1},{Height,0,1},{0,-1,1},{0,0,-1},{0,Width,1},{0,1,INT_MAX},{INT_MIN,INT_MAX,1}};
  for(const auto& test:bad)game.renderRow(test[0],test[1],test[2],guard+1);
  game.renderRow(0,0,1,nullptr);
  assert(guard[0]==0xbeef&&guard[1]==0xbeef&&guard[2]==0xbeef);
  int x=0,z=0;assert(!game.pick(-1,0,x,z)&&!game.pick(0,Height,x,z));
  int visibleCenters=0,occludedCenters=0;
  for(int cz=0;cz<32;++cz)for(int cx=0;cx<32;++cx) {
    int sx=0,sy=0;game.project(cx+0.5f,cz+0.5f,game.heightAt(cx,cz),sx,sy);
    if(sx<0||sx>=Width||sy<16||sy>=216)continue;
    if(game.pick(sx,sy,x,z)&&x==cx&&z==cz)++visibleCenters;
    else ++occludedCenters;
  }
  assert(visibleCenters>80&&occludedCenters>0);
  // Independent convex-polygon painter witness, separate from the renderer's
  // span equations and the picker's diamond/side equations. It identifies the
  // final visible terrain face at every interactive screen pixel.
  std::array<int16_t,Width*Height> owner;owner.fill(-1);
  const auto polygonContains=[](const std::array<std::array<int,2>,4>& vertices,int px,int py) {
    int sign=0;
    for(unsigned i=0;i<4;++i) {
      const auto& a=vertices[i];const auto& b=vertices[(i+1)%4];
      const int cross=(b[0]-a[0])*(py-a[1])-(b[1]-a[1])*(px-a[0]);
      if(cross==0)continue;
      const int next=cross>0?1:-1;if(sign&&sign!=next)return false;sign=next;
    }
    return true;
  };
  for(int depth=0;depth<63;++depth)for(int cx=0;cx<32;++cx) {
    const int cz=depth-cx;if(cz<0||cz>=32)continue;
    const int h=game.heightAt(cx,cz);int px=0,py=0;
    game.project(cx+0.5f,cz+0.5f,h,px,py);
    const int d=h*Isometric::HeightScale;
    const std::array<std::array<int,2>,4> top={{{px,py-5},{px+10,py},{px,py+5},{px-10,py}}};
    const std::array<std::array<int,2>,4> left={{{px-10,py},{px,py+5},{px,py+5+d},{px-10,py+d}}};
    const std::array<std::array<int,2>,4> right={{{px,py+5},{px+10,py},{px+10,py+d},{px,py+5+d}}};
    for(int yy=std::max(0,py-5);yy<=std::min(Height-1,py+5+d);++yy)
      for(int xx=std::max(0,px-10);xx<=std::min(Width-1,px+10);++xx) {
        if(h&&(polygonContains(left,xx,yy)||polygonContains(right,xx,yy)))owner[yy*Width+xx]=-1;
        if(polygonContains(top,xx,yy))owner[yy*Width+xx]=static_cast<int16_t>(cz*32+cx);
      }
  }
  for(int yy=16;yy<216;++yy)for(int xx=0;xx<Width;++xx) {
    int cx=0,cz=0;const bool selected=game.pick(xx,yy,cx,cz);
    const int expected=owner[yy*Width+xx];
    assert(selected==(expected>=0));
    if(selected)assert(cz*32+cx==expected);
  }
  int sx=0,sy=0;game.project(6.5f,5.5f,2,sx,sy);
  assert(game.pick(sx,sy,x,z)&&x==6&&z==5);
  Input tap;tap.pointerPressed=true;tap.pointerX=sx;tap.pointerY=sy;
  game.tick(tap);assert(game.targetActive());
  for(int tick=0;tick<180;++tick)game.tick(Input{});
  assert(std::abs(game.status().x-6.5f)<0.2f&&!game.targetActive());
  game.prepare(1,RenderSettings{});game.project(8.5f,5.5f,2,sx,sy);
  tap.pointerX=sx;tap.pointerY=sy;game.tick(tap);
  assert(game.targetActive());
  const auto beforeCancel=game.status();game.cancelInput();
  assert(game.status().ticks==beforeCancel.ticks&&!game.targetActive()&&game.status().speed==0);
  for(int tick=0;tick<120;++tick)game.tick(Input{});
  assert(game.status().x==beforeCancel.x&&game.status().z==beforeCancel.z);
  std::printf("row_reference_parity=76800 partial_span_parity=76800 independent_pick_pixels=64000 pick_visible=%d pick_occluded=%d cancellation=pass\n",visibleCenters,occludedCenters);
}
void playthrough(const std::string& captures) {
  Isometric game,replay;game.reset(0,103);replay.reset(0,103);
  if(!captures.empty())capture(game,captures+"/isometric-00-launch.ppm");
  uint32_t lastTick=0;unsigned route=0;
  for(const auto& point:fixture::Route) {
    unsigned budget=0;
    while(!fixture::arrived(game.status(),point)&&budget++<1800) {
      const Input input=fixture::steer(game.status(),point);
      game.tick(input);replay.tick(input);
      if(game.status().ticks%30==0) {
        game.prepare(0.5f,RenderSettings{});replay.prepare(0.5f,RenderSettings{});
        assert(frameHash(game)==frameHash(replay));
      }
    }
    if(budget>=1800) {
      const auto status=game.status();
      std::fprintf(stderr,"route %u stalled at %.3f,%.3f h%.1f target %.1f,%.1f collisions=%u\n",route,status.x,status.z,status.y,point.x,point.z,status.collisions);
      std::abort();
    }
    if(point.survey) {Input action;action.pressed=Action;game.tick(action);replay.tick(action);}
    game.prepare(1,RenderSettings{});replay.prepare(1,RenderSettings{});
    assert(frameHash(game)==frameHash(replay));
    if(!captures.empty()&&(point.survey||route==3||route==7))capture(game,captures+"/isometric-"+std::to_string(route+1)+"-route.ppm");
    std::printf("route_%02u_ticks=%u x=%.3f z=%.3f h=%.1f relays=%u complete=%u\n",route,game.status().ticks-lastTick,game.status().x,game.status().z,game.status().y,game.status().collected,game.status().complete);
    lastTick=game.status().ticks;++route;
  }
  assert(game.status().complete&&game.status().collected==4&&game.relayMask()==15);
  assert(game.status().collisions==0);
  assert(game.status().ticks<20000);
  const auto ticks=game.status().ticks;
  const auto allocations=allocationCount;
  forbidAllocations=true;
  uint16_t row[Width];
  for(unsigned i=0;i<36000;++i) {
    Input input;input.x=(i%240<120)?1.0f:-1.0f;input.y=(i%1200<600)?0.0f:1.0f;
    game.tick(input);
    if(i%100==0) {game.prepare(0.7f,RenderSettings{});game.renderRow(i%Height,0,Width,row);}
    const auto status=game.status();assert(std::isfinite(status.x)&&std::isfinite(status.z));
    assert(status.x>=2&&status.x<30&&status.z>=2&&status.z<30&&status.grounded);
    assert(status.speed<=3.0001f);
  }
  for(unsigned i=0;i<100;++i) {game.reset(0,i);game.prepare(0.1f,RenderSettings{});game.renderRow(i%Height,0,Width,row);}
  forbidAllocations=false;assert(allocations==allocationCount);
  std::printf("playthrough_ticks=%u long_run_ticks=36000 restarts=100 steady_allocations=0\n",ticks);
}
void hostileControls() {
  Isometric game;game.reset(0,0);Input input;
  input.x=std::numeric_limits<float>::infinity();input.y=std::numeric_limits<float>::quiet_NaN();
  game.tick(input);assert(game.status().x==5.5f&&game.status().z==5.5f);
  int sx=0,sy=0;game.project(std::numeric_limits<float>::infinity(),0,0,sx,sy);assert(sx==-32768&&sy==-32768);
  game.prepare(std::numeric_limits<float>::quiet_NaN(),RenderSettings{});
  const auto stable=frameHash(game);
  for(int i=0;i<120;++i) {game.tick(Input{});game.prepare(1,RenderSettings{});assert(frameHash(game)==stable);}
  for(int i=0;i<3000;++i) {input=Input{};input.x=-1;input.y=1;game.tick(input);}
  assert(game.status().x>=2.2f&&game.status().x<3.0f);
  assert(game.status().collisions>0);
  input=Input{};input.pressed=Alternate;game.tick(input);
  assert(game.status().x==5.5f&&game.status().z==5.5f&&game.status().speed==0);
}
void benchmark() {
  Isometric game;game.reset(0,103);
  uint16_t row[Width];
  for(Quality quality:{Quality::Reference,Quality::Balanced}) {
    RenderSettings settings;settings.quality=quality;
    std::vector<double> times,prepareTimes,renderTimes;
    times.reserve(80);prepareTimes.reserve(80);renderTimes.reserve(80);uint32_t hash=0;
    for(int frame=0;frame<80;++frame) {
      const auto begin=std::chrono::steady_clock::now();game.prepare(1,settings);
      const auto prepared=std::chrono::steady_clock::now();
      for(int y=0;y<Height;++y) {game.renderRow(y,0,Width,row);hash^=row[(frame+y)%Width];}
      const auto end=std::chrono::steady_clock::now();
      times.push_back(std::chrono::duration<double,std::micro>(end-begin).count());
      prepareTimes.push_back(std::chrono::duration<double,std::micro>(prepared-begin).count());
      renderTimes.push_back(std::chrono::duration<double,std::micro>(end-prepared).count());
    }
    std::sort(times.begin(),times.end());
    std::sort(prepareTimes.begin(),prepareTimes.end());std::sort(renderTimes.begin(),renderTimes.end());
    std::printf("benchmark_quality=%s frames=80 p50_us=%.2f p95_us=%.2f p99_us=%.2f prepare_p50_us=%.2f raster_p50_us=%.2f hash=%08x terrain_projections=%u faces=%u spans=%u\n",quality==Quality::Reference?"reference":"balanced",times[40],times[76],times[79],prepareTimes[40],renderTimes[40],hash,game.counters().terrainSamples,game.counters().faces,game.counters().spans);
  }
}
}
void* operator new(std::size_t bytes) {
  if(forbidAllocations)std::abort();
  ++allocationCount;
  if(void* p=std::malloc(bytes))return p;
  throw std::bad_alloc();
}
void operator delete(void* ptr) noexcept {std::free(ptr);}
void operator delete(void* ptr,std::size_t) noexcept {std::free(ptr);}
void* operator new[](std::size_t bytes) {return ::operator new(bytes);}
void operator delete[](void* ptr) noexcept {std::free(ptr);}
void operator delete[](void* ptr,std::size_t) noexcept {std::free(ptr);}
int main(int argc,char** argv) {
  geometry();rowsAndPicking();playthrough(argc>1?argv[1]:"");hostileControls();benchmark();
  std::puts("ISOMETRIC PASS");return 0;
}

