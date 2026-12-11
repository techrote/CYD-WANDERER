#include "session.hpp"
#include "../common/progress.hpp"
#include "fixtures.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <thread>
using namespace tangents;
namespace {
unsigned checks=0;
void require(bool value,const char* what){++checks;if(!value){std::cerr<<"FAIL "<<what<<'\n';std::exit(1);}}
using Frame=std::array<uint16_t,Width*Height>;
void capture(cavern::Cavern& g,const std::filesystem::path& path){Frame a,b;const auto state=g.stateHash();g.prepare(.37f);for(int y=0;y<Height;++y){g.renderRow(y,0,Width,a.data()+y*Width);for(int x=0;x<Width;x+=17)g.renderRow(y,x,std::min(17,Width-x),b.data()+y*Width+x);}require(a==b,"arbitrary row spans match full image");require(g.stateHash()==state,"render preparation cannot change simulation authority");std::ofstream f(path,std::ios::binary);f<<"P6\n320 240\n255\n";for(auto p:a){const char rgb[]={char(((p>>11)*255+15)/31),char((((p>>5)&63)*255+31)/63),char(((p&31)*255+15)/31)};f.write(rgb,3);}}
void keys(cavern::Session& s,const Input& i){s.key(Key::Left,i.x<0);s.key(Key::Right,i.x>0);s.key(Key::Up,i.y>0);s.key(Key::Down,i.y<0);s.key(Key::Action,(i.pressed&Action)!=0);s.key(Key::Faster,i.throttle>0);s.key(Key::Slower,i.throttle<0);}
struct Pointer{bool down=false;int x=160,y=120;void apply(cavern::Session& s,const Input& i){if(i.pressed&Action){if(down)s.pointer(false,x,y);down=false;s.pointer(true,120,228);s.pointer(false,120,228);return;}if(!down){s.pointer(true,160,120);down=true;}x=160+int(i.x*64);y=120-int(i.y*56);s.pointer(true,x,y);}};
void geometry(){cavern::Cavern g;g.reset();require(g.material(22,2,8)==0&&g.material(22,4,8)!=0&&g.material(22,6,8)==0,"true air/solid/air at the same horizontal coordinate");require(g.traversable(22.5f,1,8.5f)&&g.traversable(22.5f,5,8.5f),"player can independently traverse below and above the bridge");require(!g.traversable(22.5f,3.5f,8.5f,false),"bridge deck has actual volumetric collision");require(g.material(4,1,17)==7,"unrestored western shortcut is genuinely blocked");require(g.traversable(4.5f,1,4.5f),"camp has support and clear body");
 for(float bad:{std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity(),-1e30f,1e30f})require(!g.traversable(bad,1,4.5f)&&!g.ray(4.5f,2,4.5f,bad,0,1).hit,"invalid coordinates and rays reject safely");
 require(g.traversable(10.5f,1,17.5f)&&g.traversable(10.5f,5,17.5f),"rainwell has independently traversable lower floor and high balcony");
 require(!g.traversable(13.5f,5,17.5f)&&g.material(13,4,17)==0,"actual rainwell shaft cannot masquerade as a supporting floor");
 require(g.material(12,5,17)!=0,"actual high rail bounds the open shaft");
 const auto downWell=g.ray(13.5f,6,17.5f,0,-1,0);require(downWell.hit&&downWell.y==0&&downWell.distance==5,"vertical ray passes through the real upper slab opening to the lower floor");
 require(g.material(18,5,25)==7&&!g.traversable(18.5f,5,25.5f),"unrestored pump shutter blocks the new high return physically");
 std::array<uint16_t,322> guarded;guarded.fill(0xbeef);g.renderRow(40,0,320,guarded.data()+1);require(guarded.front()==0xbeef&&guarded.back()==0xbeef,"valid rows retain sentinels");guarded.fill(0xbeef);g.renderRow(-1,0,320,guarded.data());g.renderRow(0,319,2,guarded.data());g.renderRow(0,0,321,guarded.data());require(std::all_of(guarded.begin(),guarded.end(),[](auto v){return v==0xbeef;}),"invalid rows never write");
 uint32_t rng=7711;auto rand=[&](){rng=rng*1664525u+1013904223u;return float((rng>>8)&65535)/65535.f;};unsigned rays=0;
 for(unsigned n=0;n<1600;++n){const float x=2+rand()*27,y=1+rand()*7,z=2+rand()*27;if(g.material(int(x),int(y),int(z)))continue;const float dx=rand()*2-1,dy=rand()*2-1,dz=rand()*2-1;const auto hit=g.ray(x,y,z,dx,dy,dz);require(hit.hit&&hit.steps<=96,"bounded DDA reaches occupied world boundary");float t=0;for(;t<48;t+=.002f)if(g.material(int(std::floor(x+dx*t)),int(std::floor(y+dy*t)),int(std::floor(z+dz*t))))break;require(std::abs(hit.distance-t)<.006f,"DDA first hit agrees with independent fine-step oracle");++rays;}
 require(rays>100,"oracle sampled substantial empty-volume rays");std::cout<<"ray oracle "<<rays<<" origins\n";
 Frame a,b;g.prepare(.6f);for(int y=0;y<Height;++y)g.renderRow(y,0,Width,a.data()+y*Width);std::thread t1([&]{for(int y=0;y<Height;y+=2)g.renderRow(y,0,Width,b.data()+y*Width);});std::thread t2([&]{for(int y=1;y<Height;y+=2)g.renderRow(y,0,Width,b.data()+y*Width);});t1.join();t2.join();require(a==b,"joined concurrent row readers match scalar output");
}
void route(bool lowerFirst,const std::filesystem::path& out,bool crownReturn=false){cavern::Cavern g;g.reset();auto key=std::make_unique<cavern::Session>(),touch=std::make_unique<cavern::Session>();cavern::fixtures::Pilot pilot;pilot.reset(true,lowerFirst,crownReturn);Pointer pointer;const std::string name=crownReturn?"cavern-crown-return":lowerFirst?"cavern-lower-first":"cavern-upper-first";std::ofstream trace(out/(name+"-keys.csv"));trace<<"tick,x,y,throttle,held,pressed,player_x,player_y,player_z,heading,mask,complete\n";unsigned tick=0,shots=0,lastStep=0,stepTicks=0;capture(g,out/(name+"-opening.ppm"));
 for(;tick<22000&&!g.status().complete;++tick){const unsigned old=pilot.current;const Input in=pilot.next(g.status(),g.climbing());g.tick(in);keys(*key,in);pointer.apply(*touch,in);const unsigned us=tick%3==2?16666:16667;key->advance(us);touch->advance(us);
  require(g.stateHash()==key->game().stateHash(),"actual keyboard acquisition exactly matches cave authority");require(g.stateHash()==touch->game().stateHash(),"single contact world/inspect acquisition exactly matches cave authority");require(g.traversable(g.pose().x,g.pose().feet,g.pose().z,false),"entire multilevel traversal stays outside occupied voxels");
  if(lastStep==pilot.current)++stepTicks;else{lastStep=pilot.current;stepTicks=0;}if(stepTicks>=1600)std::cerr<<"stuck step="<<pilot.current<<" pos="<<g.pose().x<<','<<g.pose().feet<<','<<g.pose().z<<'\n';require(stepTicks<1600,"every authored route leg makes bounded progress");
  const auto s=g.status();trace<<tick<<','<<in.x<<','<<in.y<<','<<in.throttle<<','<<in.held<<','<<in.pressed<<','<<std::setprecision(9)<<s.x<<','<<s.y<<','<<s.z<<','<<s.heading<<','<<unsigned(g.restored())<<','<<s.complete<<'\n';
  if(old!=pilot.current){capture(g,out/(name+"-step-"+std::to_string(shots++)+".ppm"));uint8_t p[64],q[64];g.exportProgress(p,64);cavern::Cavern loaded;loaded.reset();require(loaded.importProgress(p,64),"instrument journal reloads at safe checkpoint");loaded.exportProgress(q,64);require(!std::memcmp(p,q,64),"journal retains instruments, archives and settings exactly");require(loaded.traversable(loaded.pose().x,loaded.pose().feet,loaded.pose().z),"resumed checkpoint has real support and clearance");}
 }
 require(g.status().complete&&g.restored()==7&&g.discoveries()==(crownReturn?2:3),"both levels, optional loft and return complete with ordinary controls");
 require(g.material(18,5,25)==0&&g.traversable(18.5f,5,25.5f),"ordinary pump restoration opens an actual supported high return");
 capture(g,out/(name+"-complete.ppm"));std::ofstream report(out/(name+"-result.json"));report<<"{\"status\":\"PASS\",\"ticks\":"<<tick<<",\"mode_bytes\":"<<sizeof(g)<<",\"world_bytes\":"<<g.WorldBytes<<",\"image_bytes\":"<<g.ImageBytes<<",\"physical\":\"NOT RUN\"}\n";std::cout<<name<<" PASS ticks="<<tick<<" mode="<<sizeof(g)<<'\n';
}
void inputAndSave(){cavern::Session s;s.pointer(false,160,120);s.pointer(true,160,120);s.pointer(true,224,120);for(int i=0;i<60;++i)s.advance(16667);const float heading=s.game().pose().heading;require(std::abs(heading-1.5707963f)>1,"actual horizontal pointer path turns");s.pointer(false,224,120);for(int i=0;i<60;++i)s.advance(16667);require(s.game().pose().heading==heading,"released contact retains heading");s.pointer(true,280,228);for(int i=0;i<20;++i)s.advance(16667);s.pointer(false,280,228);const float pitch=s.game().pose().pitch;require(pitch>.2f,"independent footer pitch works");s.pointer(true,160,120);s.pointer(true,96,64);s.advance(16667);require(s.game().pose().heading!=heading&&s.game().pose().pitch==pitch,"pitch cannot consume later steering or drive");s.focusLost();require(s.paused()&&s.game().pose().speed==0,"focus loss cancels movement");s.pause(false);s.key(Key::Right,true);s.advance(16667);require(!s.paused(),"focus recovery accepts fresh input");
 uint8_t p[64];s.save(p,64);const auto state=s.game().stateHash();for(unsigned bit=0;bit<512;++bit){auto q=std::array<uint8_t,64>{};std::memcpy(q.data(),p,64);q[bit/8]^=uint8_t(1u<<(bit%8));require(!s.load(q.data(),64)&&s.game().stateHash()==state,"corrupt journal rejected without changing simulation");}
 for(unsigned field:{6u,7u,8u,9u,10u,11u}){auto q=std::array<uint8_t,64>{};std::memcpy(q.data(),p,64);q[field]=255;CampaignProgress::put(q.data()+60,CampaignProgress::crc(q.data(),60));require(!s.load(q.data(),64),"structural journal faults rejected after valid CRC");}
 require(s.beginFrame(1),"read-only render frame starts");require(!s.reset()&&!s.pause(true)&&!s.load(p,64),"frame ownership rejects mutation");s.endFrame();
}
struct ServiceProbe {
 cavern::Session* session;uint8_t saved[64];unsigned calls=0;uint32_t authority=0,dropped=0;float phase=0;bool paused=false;
 static void service(void* opaque){auto& p=*static_cast<ServiceProbe*>(opaque);auto& s=*p.session;++p.calls;
  require(s.frameActive()&&!s.reset()&&!s.pause(!p.paused)&&!s.load(p.saved,sizeof(p.saved)),"row service cannot reset, pause or load the owned frame");
  require(!s.beginFrame(.5f),"row service cannot reenter frame preparation");
  s.advance(2000000);s.key(Key::Left,true);s.key(Key::Up,false);s.pointer(true,40,228);s.pointer(false,40,228);
  s.speed(3);s.focusLost();Input in;in.x=-1;in.y=-1;in.pressed=Action;s.step(in);
  require(s.game().stateHash()==p.authority&&s.dropped()==p.dropped&&s.alpha()==p.phase&&s.paused()==p.paused,"acquisition service cannot mutate authority, timing or pause state");
  uint8_t copy[64];require(s.save(copy,sizeof(copy))&&!std::memcmp(copy,p.saved,sizeof(copy)),"read-only journal observation remains stable during row service");
 }
};
void serviceFence(const std::filesystem::path& out){
 auto subject=std::make_unique<cavern::Session>();subject->key(Key::Right,true);subject->key(Key::Up,true);unsigned callbacks=0;
 for(unsigned frame=0;frame<12;++frame){
  subject->advance(100000);if(frame==6)subject->pause(true);if(frame==9)subject->pause(false);
  auto reference=std::make_unique<cavern::Session>(*subject);ServiceProbe p{subject.get(),{},0,subject->game().stateHash(),subject->dropped(),subject->alpha(),subject->paused()};require(subject->save(p.saved,sizeof(p.saved)),"service fixture journal exports");
  const float alpha=frame%3==0?.37f:frame%3==1?1.f:0.f;require(reference->beginFrame(alpha),"null-service reference frame opens");require(subject->beginFrame(alpha,ServiceProbe::service,&p),"serviced frame opens");
  Frame a,b;for(int y=0;y<Height;++y){reference->renderRow(y,0,Width,a.data()+y*Width);subject->renderRow(y,0,Width,b.data()+y*Width);}
  require(a==b,"optional row service preserves every native output pixel at matched pose and alpha");
  require(reference->game().frameSteps()==subject->game().frameSteps()&&reference->game().maxRaySteps()==subject->game().maxRaySteps(),"row service preserves exact ray population and bounded work counters");
  require(p.calls==cavern::Cavern::RenderHeight/4,"service occurs exactly once per four completed internal rows");callbacks+=p.calls;
  subject->endFrame();reference->endFrame();require(!subject->frameActive(),"frame ownership releases only after presentation joins");subject->advance(16667);reference->advance(16667);
  require(subject->game().stateHash()==reference->game().stateHash()&&subject->paused()==reference->paused(),"rejected callback input cannot leak into the next simulation tick");
 }
 std::ofstream f(out/"service-fence.json");f<<"{\"status\":\"PASS\",\"matched_frames\":12,\"callbacks\":"<<callbacks<<",\"service_rows\":4,\"max_cell_advances_between_services\":61440,\"wall_time_bound\":\"NOT MEASURED ON ESP32\",\"authority_and_pixels_unchanged\":true}\n";
}
}
int main(int argc,char**argv){const std::filesystem::path out=argc>1?argv[1]:"/tmp/cavern-tests";std::filesystem::create_directories(out);geometry();inputAndSave();serviceFence(out);route(false,out);route(true,out);route(false,out,true);std::cout<<"PASS "<<checks<<" cavern checks\n";}
