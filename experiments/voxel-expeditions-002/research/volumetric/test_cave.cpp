#include "cave.hpp"
#include "fixture.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <limits>
#include <new>
#include <string>
using namespace tangents;
using volumetric::Cave;
namespace fixture=volumetric::fixture;
namespace {
unsigned checks=0;bool noAlloc=false;unsigned allocationCount=0;
void check(bool c,const char* message){++checks;if(!c){std::fprintf(stderr,"CAVE FAIL: %s check%u\n",message,checks);std::abort();}}
uint32_t hash(const Cave& game){uint16_t row[Width];uint32_t h=2166136261u;for(int y=0;y<Height;++y){game.renderRow(y,0,Width,row);for(auto p:row){h^=p;h*=16777619u;}}return h;}
void capture(const Cave& game,const std::string& path){std::ofstream f(path,std::ios::binary);check(bool(f),"capture opens");f<<"P6\n320 240\n255\n";uint16_t row[Width];for(int y=0;y<Height;++y){game.renderRow(y,0,Width,row);for(auto p:row){char rgb[]={char(((p>>11)&31)*255/31),char(((p>>5)&63)*255/63),char((p&31)*255/31)};f.write(rgb,3);}}}
float oracle(const Cave& game,float x,float y,float z,float dx,float dy,float dz){
 const float origin[3]={x,y,z},direction[3]={dx,dy,dz};float best=1e30f;
 // Exhaustive independent voxel/AABB intersection, no DDA traversal/order.
 for(int cy=0;cy<Cave::SizeY;++cy)for(int cz=0;cz<Cave::SizeZ;++cz)for(int cx=0;cx<Cave::SizeX;++cx){
  if(!game.material(cx,cy,cz))continue;
  const int cell[3]={cx,cy,cz};float near=0,far=32;bool hit=true;
  for(unsigned a=0;a<3;++a){
   if(std::abs(direction[a])<1e-7f){if(origin[a]<cell[a]||origin[a]>cell[a]+1){hit=false;break;}continue;}
   float p=(float(cell[a])-origin[a])/direction[a],q=(float(cell[a]+1)-origin[a])/direction[a];if(p>q)std::swap(p,q);
   near=std::max(near,p);far=std::min(far,q);if(near>far){hit=false;break;}
  }
  if(hit&&far>=0)best=std::min(best,near);
 }
 return best;
}
void geometry(){
 Cave game;game.reset();
 check(game.material(11,3,5)==0&&game.material(11,4,5)==4&&game.material(11,5,5)==0,"real overhang has separate empty volumes");
 check(game.material(3,3,3)==0&&game.material(3,4,3)!=0,"entry roof");
 check(game.material(7,2,3)==0&&game.material(7,3,3)!=0,"lower corridor roof");
 check(game.traversable(3.5f,3.5f)&&!game.traversable(15.5f,5.5f)&&!game.traversable(12.5f,4.5f),"shared obstacle collision");
 check(!game.traversable(-1,3)&&!game.traversable(std::numeric_limits<float>::quiet_NaN(),3),"hostile collision");
 const float origins[4][3]={{3.37f,2.3f,3.61f},{10.67f,2.3f,3.27f},{14.51f,2.3f,7.37f},{5.41f,2.3f,14.61f}};
 for(const auto& p:origins)for(unsigned i=0;i<128;++i){
  const float angle=.173f+float(i)*.519f,dx=std::sin(angle),dz=std::cos(angle),dy=.43f*std::sin(float(i)*.39f+.21f);
  const auto hit=game.ray(p[0],p[1],p[2],dx,dy,dz);const float expected=oracle(game,p[0],p[1],p[2],dx,dy,dz);
  check(hit.hit,"DDA finds bounded solid wall");check(std::abs(hit.distance-expected)<.0002f,"DDA agrees independent slab oracle");check(hit.steps<=64,"DDA bounded work");
 }
 const auto up=game.ray(3.5f,2.3f,3.5f,0,1,0),down=game.ray(3.5f,2.3f,3.5f,0,-1,0);
 check(up.hit&&up.y==4&&std::abs(up.distance-1.7f)<1e-5f,"vertical roof ray");
 check(down.hit&&down.y==0&&std::abs(down.distance-1.3f)<1e-5f,"vertical floor ray");
 check(!game.ray(3,2,3,0,0,0).hit&&!game.ray(3,2,3,std::numeric_limits<float>::infinity(),0,1).hit,"invalid rays rejected");
 uint16_t guard[4]={0xbeef,0xbeef,0xbeef,0xbeef};game.renderRow(-1,0,1,guard+1);game.renderRow(0,319,2,guard+1);game.renderRow(0,0,std::numeric_limits<int>::max(),guard+1);check(guard[0]==0xbeef&&guard[1]==0xbeef&&guard[2]==0xbeef&&guard[3]==0xbeef,"invalid spans bounded");
 uint16_t a[Width],b[Width];for(int y=0;y<Height;y+=2){game.renderRow(y,0,Width,a);game.renderRow(y+1,0,Width,b);for(int x=0;x<Width;x+=2)check(a[x]==a[x+1]&&a[x]==b[x]&&a[x+1]==b[x+1],"explicit160x120 image expanded2x");}
}
void motionAndInput(const std::string& directory){
 Cave game;game.reset();InputRouter router;router.mode(Mode::Aviator);
 const uint32_t original=hash(game);
 router.pointer(true,160,120);router.pointer(true,160,64);
 for(unsigned i=0;i<60;++i)game.tick(router.consume());
 router.pointer(false,160,64);check(game.status().x>4.5f,"single-contact drag drives actual walker");
 game.cancelInput();const auto stopped=game.status();for(unsigned i=0;i<30;++i)game.tick(Input{});check(game.status().x==stopped.x&&game.status().z==stopped.z,"cancel stops without hidden target");
 game.reset();Input look;look.throttle=1;for(unsigned i=0;i<45;++i)game.tick(look);game.prepare(1);check(hash(game)!=original&&game.status().pitch>.3f,"actual pitched voxel view");
 if(!directory.empty())capture(game,directory+"/cave-roof.ppm");
 game.reset();Input wall;wall.y=-1;for(unsigned i=0;i<180;++i){game.tick(wall);check(game.traversable(game.status().x,game.status().z),"wall sweep never penetrates");}
 check(game.status().collisions>0&&game.status().x>=1.18f,"ordinary movement stops at actual wall");
 Input recover;recover.pressed=Alternate;game.tick(recover);check(game.status().x==3.5f&&game.status().z==3.5f,"ordinary recovery from blocked movement");
 const auto state=game.stateHash();for(unsigned i=0;i<20;++i)game.prepare(.5f);check(state==game.stateHash(),"projection never advances authority");
 game.reset();Input malformed;malformed.x=std::numeric_limits<float>::quiet_NaN();malformed.y=std::numeric_limits<float>::infinity();malformed.throttle=std::numeric_limits<float>::quiet_NaN();game.tick(malformed);check(game.status().x==3.5f&&game.status().z==3.5f&&game.status().speed==0,"nonfinite controls sanitized");
 const unsigned prior=allocationCount;noAlloc=true;
 for(unsigned i=0;i<600;++i){game.tick(Input{});if(i%10==0){game.prepare(.3f);uint16_t row[Width];game.renderRow(i%Height,0,Width,row);}}
 noAlloc=false;check(allocationCount==prior,"core has zero hot-path allocations");
}
void play(const std::string& directory){
 Cave game,replay;game.reset();replay.reset();InputRouter router;router.mode(Mode::Aviator);
 std::ofstream trace;if(!directory.empty()){trace.open(directory+"/cave-keyboard.csv");trace<<std::setprecision(std::numeric_limits<float>::max_digits10)<<"tick,input_x,input_y,held,pressed,x,z,heading,pitch,speed,relays,complete\n";capture(game,directory+"/cave-entry.ppm");}
 unsigned point=0,previousCollisions=0;
 while(point<fixture::RouteCount&&game.status().ticks<20000){
  Input desired;
  if(fixture::arrived(game.status(),fixture::Route[point])){if(fixture::Route[point].inspect)desired.pressed=Action;++point;}
  else desired=fixture::steer(game.status(),fixture::Route[point]);
  const Input input=fixture::routed(router,desired);game.tick(input);replay.tick(input);
  const auto s=game.status();if(s.collisions!=previousCollisions){std::fprintf(stderr,"cave route contact tick%u point%u x%.5f z%.5f collisions%u\n",s.ticks,point,s.x,s.z,s.collisions);previousCollisions=s.collisions;}check(game.traversable(s.x,s.z),"ordinary journey never penetrates");check(game.stateHash()==replay.stateHash(),"exact ordinary-input deterministic replay");
  if(trace)trace<<s.ticks<<','<<input.x<<','<<input.y<<','<<input.held<<','<<input.pressed<<','<<s.x<<','<<s.z<<','<<s.heading<<','<<s.pitch<<','<<s.speed<<','<<s.collected<<','<<s.complete<<'\n';
  if(input.pressed&Action){game.prepare(1);if(!directory.empty())capture(game,directory+"/cave-inspect-"+std::to_string(s.collected)+"-"+std::to_string(s.ticks)+".ppm");}
 }
 if(!game.status().complete){const auto s=game.status();std::fprintf(stderr,"cave route stalled point%u x%.4f z%.4f speed%.3f heading%.3f collisions%u\n",point,s.x,s.z,s.speed,s.heading,s.collisions);}
 check(game.status().complete&&game.relayMask()==3,"two beacons and actual return complete");
 check(game.status().collisions==0,"authored ordinary journey avoids obstacles");
 const auto ticks=game.status().ticks;Input recover;recover.pressed=Alternate;game.tick(recover);check(game.status().x==3.5f&&game.status().z==3.5f&&game.relayMask()==3,"ordinary checkpoint recovery preserves discoveries");
 std::printf("{\"case\":\"ordinary-key-journey\",\"ticks\":%u,\"points\":%u,\"beacons\":2,\"complete\":true,\"collisions\":0}\n",ticks,point);
}
void benchmark(const std::string& directory){
 std::ofstream raw;if(!directory.empty()){raw.open(directory+"/cave-phase-samples.csv");check(bool(raw),"phase sample file opens");raw<<std::setprecision(17)<<"frame,warmup,prepare_us,rows_us,dda_steps,max_ray_steps,rgb565_fnv32\n";}
 Cave game;game.reset();std::array<double,48> preparation{},rows{};uint16_t row[Width];uint32_t observed=2166136261u;
 for(unsigned frame=0;frame<56;++frame){
  const auto a=std::chrono::steady_clock::now();game.prepare(1);const auto b=std::chrono::steady_clock::now();
  for(int y=0;y<Height;++y)game.renderRow(y,0,Width,row);
  const auto c=std::chrono::steady_clock::now();const uint32_t pixels=hash(game);observed=(observed^pixels)*16777619u;
  const double prep=std::chrono::duration<double,std::micro>(b-a).count(),raster=std::chrono::duration<double,std::micro>(c-b).count();
  if(raw)raw<<frame<<','<<(frame<8)<<','<<prep<<','<<raster<<','<<game.frameSteps()<<','<<unsigned(game.maxRaySteps())<<','<<pixels<<'\n';
  if(frame>=8){preparation[frame-8]=prep;rows[frame-8]=raster;}
 }
 std::sort(preparation.begin(),preparation.end());std::sort(rows.begin(),rows.end());
 std::printf("{\"case\":\"bounded-ray-budget\",\"mode_bytes\":%zu,\"occupancy_bytes\":%zu,\"indexed_bytes\":%zu,\"rays_per_frame\":19200,\"dda_steps\":%u,\"max_ray_steps\":%u,\"prepare_us\":{\"p50\":%.3f,\"p95\":%.3f,\"p99\":%.3f},\"rows_us\":{\"p50\":%.3f,\"p95\":%.3f,\"p99\":%.3f},\"guard_hash\":%u,\"scope\":\"host-only-no-LCD\"}\n",sizeof(Cave),Cave::WorldBytes,Cave::ImageBytes,game.frameSteps(),unsigned(game.maxRaySteps()),preparation[24],preparation[45],preparation[47],rows[24],rows[45],rows[47],observed);
}
}
void* operator new(std::size_t bytes){if(noAlloc)std::abort();++allocationCount;if(void* p=std::malloc(bytes))return p;throw std::bad_alloc();}
void operator delete(void* p)noexcept{std::free(p);}void operator delete(void* p,std::size_t)noexcept{std::free(p);}
void* operator new[](std::size_t bytes){return ::operator new(bytes);}void operator delete[](void* p)noexcept{std::free(p);}void operator delete[](void* p,std::size_t)noexcept{std::free(p);}
int main(int argc,char** argv){const std::string directory=argc>1?argv[1]:"";geometry();motionAndInput(directory);play(directory);benchmark(directory);std::printf("{\"result\":\"PASS\",\"checks\":%u,\"physical_acceptance\":\"NOT RUN\"}\n",checks);}
