#include "sideworld.hpp"
#include "frontier_world.hpp"
#include "frontier_fixtures.hpp"
#include "../common/engine.hpp"
#include <array>
#include <cassert>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <memory>
#include <string>
using namespace tangents;
namespace {
unsigned checks=0;
void require(bool value,const char* what){++checks;if(!value){std::cerr<<"FAIL "<<what<<'\n';std::exit(1);}}
using Frame=std::array<uint16_t,Width*Height>;
void write(const Frame& frame,const std::filesystem::path& path){std::ofstream f(path,std::ios::binary);f<<"P6\n320 240\n255\n";for(auto p:frame){const char rgb[]={char(((p>>11)*255+15)/31),char((((p>>5)&63)*255+31)/63),char(((p&31)*255+15)/31)};f.write(rgb,3);}}
void capture(sideworld::Sideworld& g,const std::filesystem::path& path){Frame a,b;g.prepare(.37f,{Quality::Reference,true,true});for(int y=0;y<Height;++y)g.renderRow(y,0,Width,a.data()+y*Width);g.prepare(.37f,{Quality::Balanced,true,true});for(int y=0;y<Height;++y)g.renderRow(y,0,Width,b.data()+y*Width);require(a==b,"reference and rolling coverage exact at the same fractional pose");write(b,path);}
void keys(Engine& e,const Input& i){e.key(Key::Left,i.x<0);e.key(Key::Right,i.x>0);e.key(Key::Up,i.y>0);e.key(Key::Down,i.y<0);e.key(Key::Action,(i.pressed&Action)!=0);}
struct Touch {int direction=0,x=280;void apply(Engine& e,const Input& i){const int wanted=i.x>0?1:i.x<0?-1:0;if(direction!=wanted){if(direction)e.pointer(false,x,228);direction=wanted;if(direction){x=direction>0?280:40;e.pointer(true,x,228);}}if(direction){e.pointer(true,x,228);if(i.pressed&Action)e.pointer(true,x,208);}else if(i.pressed&Action){e.pointer(true,120,228);e.pointer(false,120,228);}}};
void postCompletion(Engine&,bool,const std::filesystem::path&);
void geometry(){sideworld::World w;w.generate(8,7);require(w.material(200,75)==8&&w.material(362,75)==0,"initial west sluice blocks and east sluice passes");require(w.material(250,44)==0,"initial high span is genuinely absent");require(w.solid(201,40),"initial high west shutter blocks the former bypass");
 for(unsigned mask=0;mask<4;++mask){sideworld::frontier::apply(w,uint8_t(mask));require(w.solid(200,75)==!(mask&1),"west sluice matches flow");require(w.solid(201,40)==!(mask&1),"high west shutter shares authoritative flow state");require(w.solid(362,75)==bool(mask&1),"east sluice reverses with linked flow");require(w.solid(250,44)==bool(mask&2),"return bridge changes actual floor occupancy");require(w.climbable(383,79),"water never overwrites ladder entry");for(unsigned id=0;id<6;++id){const auto p=sideworld::frontier::checkpoint(id);require(!sideworld::overlapsSolid(w,p.x,p.y)&&sideworld::overlapsSolid(w,p.x,p.y+.04f),"every persistent checkpoint is supported for all reversible states");}}
}
void run(bool lower,const std::filesystem::path& out){sideworld::Sideworld direct;direct.reset(8,sideworld::frontier_fixtures::Seed);auto keyboard=std::make_unique<Engine>(),touch=std::make_unique<Engine>();keyboard->select(Mode::Sideworld,8,sideworld::frontier_fixtures::Seed);touch->select(Mode::Sideworld,8,sideworld::frontier_fixtures::Seed);sideworld::frontier_fixtures::Pilot pilot;pilot.reset(lower);Touch pointer;
 const std::string name=lower?"tideworks-lower-return":"tideworks-bridge-return";std::ofstream trace(out/(name+"-keys.csv"));trace<<"tick,x,y,throttle,held,pressed,player_x,player_y,collected,complete\n";unsigned tick=0,shots=0;bool crossedBridge=false;capture(direct,out/(name+"-opening.ppm"));
 for(;tick<18000&&!direct.status().complete;++tick){const unsigned old=pilot.current;const Input i=pilot.next(direct.status());direct.tick(i);keys(*keyboard,i);pointer.apply(*touch,i);const unsigned us=tick%3==2?16666:16667;keyboard->advance(us);touch->advance(us);const auto a=direct.status(),b=keyboard->status(),c=touch->status();
  require(a.x==b.x&&a.y==b.y&&a.speed==b.speed&&a.collected==b.collected&&a.complete==b.complete,"actual keyboard dispatcher matches direct authority");
  if(a.x!=c.x||a.y!=c.y)std::cerr<<"touch divergence "<<tick<<' '<<a.x<<','<<a.y<<' '<<c.x<<','<<c.y<<'\n';
  require(a.x==c.x&&a.y==c.y&&a.speed==c.speed&&a.collected==c.collected&&a.complete==c.complete,"one-contact footer/swipe dispatcher matches authority");
  require(!sideworld::overlapsSolid(direct.world(),a.x,a.y),"route body stays outside real solids");require(direct.recoveries()==0,"ordinary route has no recovery warp");
  trace<<tick<<','<<i.x<<','<<i.y<<",0,"<<i.held<<','<<i.pressed<<','<<std::setprecision(9)<<a.x<<','<<a.y<<','<<a.collected<<','<<a.complete<<'\n';
  if(!crossedBridge&&a.x>249&&a.x<251&&a.y>43&&a.y<45&&(direct.switchMask()&2)){capture(direct,out/(name+"-restored-bridge-crossing.ppm"));crossedBridge=true;}
  if(old!=pilot.current){capture(direct,out/(name+"-step-"+std::to_string(shots++)+".ppm"));
   uint8_t saved[64];require(keyboard->exportProgress(saved,64),"source exports current restored frontier");CampaignProgress p;require(CampaignProgress::decode(saved,64,p)&&saved[4]==2,"frontier extension keeps 64-byte journal and uses version2");
   auto resumed=std::make_unique<Engine>();require(resumed->importProgress(saved,64),"version2 restores authored checkpoint");const auto rs=resumed->status();require(rs.scene==8&&rs.collected==a.collected,"resume retains instruments and bridge progress");
   uint8_t again[64];resumed->exportProgress(again,64);require(!std::memcmp(saved+44,again+44,16),"frontier state survives save/reload exactly");
  }
 }
 require(direct.status().complete&&direct.relayMask()==7&&direct.switchMask()==2,"all instruments restored, original water direction recovered and camp reached");require(lower||crossedBridge,"ordinary upper return physically crosses the restored bridge deck");require(tick<18000,"bounded ordinary route completes");capture(direct,out/(name+"-final.ppm"));
 std::ofstream f(out/(name+"-result.json"));f<<"{\"status\":\"PASS\",\"ticks\":"<<tick<<",\"recoveries\":"<<direct.recoveries()<<",\"world_bytes\":"<<sideworld::World::StorageBytes<<",\"mode_bytes\":"<<sizeof(direct)<<",\"controller\":\"direct + production Engine keyboard + single contact pointer\",\"physical\":\"NOT RUN\"}\n";
 std::cout<<name<<" PASS ticks="<<tick<<" archives="<<int(direct.discoveries())<<" mode_bytes="<<sizeof(direct)<<'\n';
 postCompletion(*keyboard,lower,out);
}
void postCompletion(Engine& finished,bool lower,const std::filesystem::path& out){
 require(finished.status().complete,"post-ending witness begins with actual ordinary-route completion");
 const auto milestone=finished.completedScenes(Mode::Sideworld);unsigned ticks=0;
 const auto apply=[&](Engine& e,const Input& in){keys(e,in);e.advance(16667);++ticks;};
 sideworld::frontier_fixtures::Pilot navigation;navigation.reset();
 while(navigation.current<3&&ticks<4000){auto cue=finished.status();cue.complete=false;apply(finished,navigation.next(cue));}
 // Only the local route card's terminal condition is bypassed. The production
 // Engine remains complete and receives ordinary keyboard acquisition only.
 require(navigation.current==3&&std::abs(finished.status().x-136.5f)<1,"completed explorer physically returns to the west valve");
 Engine* current=&finished;std::unique_ptr<Engine> loaded;unsigned reversed=0,reloads=0;
 for(unsigned cycle=0;cycle<4;++cycle){
  Input action;action.pressed=Action;apply(*current,action);apply(*current,{});
  uint8_t saved[64],again[64];require(current->exportProgress(saved,64),"post-ending reversal exports a journal");
  const unsigned wanted=cycle%2?2:3;CampaignProgress progress;
  require(saved[48]==wanted&&saved[49]==7&&saved[51]==1,"reversible flow preserves historical ending and instruments");
  require(CampaignProgress::decode(saved,64,progress)&&progress.completed[1]==milestone,"post-ending hydraulic state coexists with historic campaign milestone");
  auto next=std::make_unique<Engine>();require(next->importProgress(saved,64),"post-ending reversal reloads through the actual journal importer");
  next->exportProgress(again,64);require(!std::memcmp(saved+44,again+44,16),"reloaded post-ending landscape flags remain exact");
  require(next->status().complete&&next->completedScenes(Mode::Sideworld)==milestone,"reload retains completed-game access");
  loaded=std::move(next);current=loaded.get();++reversed;++reloads;
  for(unsigned i=0;i<550;++i){Input walk;walk.x=1;apply(*current,walk);}apply(*current,{});
  require(wanted&1?current->status().x>205:current->status().x<200,"continued ordinary exploration observes restored or closed physical shutter");
  current->exportProgress(saved,64);next=std::make_unique<Engine>();require(next->importProgress(saved,64),"continued post-ending exploration saves and reloads again");
  loaded=std::move(next);current=loaded.get();++reloads;
 }
 uint8_t forged[64];current->exportProgress(forged,64);const uint32_t history=CampaignProgress::get(forged+32);
 CampaignProgress::put(forged+32,history&~(1u<<8));CampaignProgress::put(forged+60,CampaignProgress::crc(forged,60));
 Engine rejected;require(!rejected.importProgress(forged,64),"latched ending without its outer historical campaign bit is rejected");
 std::ofstream f(out/(lower?"post-ending-lower-return.json":"post-ending-bridge-return.json"));
 f<<"{\"status\":\"PASS\",\"ordinary_reversals\":"<<reversed<<",\"save_reload_continuations\":"<<reloads<<",\"ordinary_ticks_after_completion\":"<<ticks<<",\"milestone\":"<<milestone<<",\"controller\":\"production Engine keyboard\",\"physical\":\"NOT RUN\"}\n";
 std::cout<<"post-ending "<<(lower?"lower":"bridge")<<" PASS reversals="<<reversed<<" reloads="<<reloads<<'\n';
}
void captureEngine(Engine& e,const std::filesystem::path& path){Frame f;e.beginFrame(1);for(int y=0;y<Height;++y)e.renderRow(y,0,Width,f.data()+y*Width);e.endFrame();write(f,path);}
void shutterCausality(const std::filesystem::path& out){
 Engine e;e.select(Mode::Sideworld,8,sideworld::frontier_fixtures::Seed);sideworld::frontier_fixtures::Pilot p;p.reset();unsigned tick=0;
 const auto apply=[&](const Input& in){keys(e,in);e.advance(tick++%3==2?16666:16667);};
 for(;tick<3000&&p.current<3;){apply(p.next(e.status()));}
 require(p.current==3,"ordinary keys reach high valve before operating it");
 for(unsigned i=0;i<1000;++i){Input in;in.x=1;if(i>300&&i%45==0)in.pressed=Action;apply(in);}
 const auto closed=e.status();require(closed.x<200&&closed.x>198,"walking and ordinary jumps cannot bypass closed high shutter");
 uint8_t save[64];e.exportProgress(save,64);require(!(save[48]&1),"withheld diversion remains unoperated");captureEngine(e,out/"tideworks-high-shutter-closed.ppm");
 for(unsigned i=0;i<1100&&e.status().x>136.8f;++i){Input in;in.x=-1;apply(in);}for(unsigned i=0;i<20;++i)apply({});
 require(std::abs(e.status().x-136.5f)<1,"valve remains reachable on the west side");Input action;action.pressed=Action;apply(action);apply({});
 e.exportProgress(save,64);require(save[48]&1,"production Action opens both west passages at the valve");
 for(unsigned i=0;i<660;++i){Input in;in.x=1;apply(in);}const auto open=e.status();require(open.x>210,"same ordinary movement crosses after diversion");
 apply(action);apply({});e.exportProgress(save,64);require(save[48]&1,"Action from wrong side cannot remotely close a shutter and trap the player");
 captureEngine(e,out/"tideworks-high-shutter-crossed.ppm");
 std::ofstream f(out/"gate-causality.json");f<<"{\"status\":\"PASS\",\"closed_stop_x\":"<<closed.x<<",\"open_crossing_x\":"<<open.x<<",\"controller\":\"production Engine keyboard\",\"wrong_side_closure\":\"not reachable from remote Action\",\"physical\":\"NOT RUN\"}\n";
 // The on-canvas menu is a separate production input path from the browser's
 // confirmation dialog and also runs on the physical single-contact display.
 uint8_t retained[64],after[64];e.exportProgress(retained,64);e.menu();
 const auto tap=[&](int y){e.pointer(true,160,y);e.pointer(false,160,y);};
 tap(110);e.exportProgress(after,64);require(e.paused()&&!std::memcmp(retained,after,64),"first native restart tap preserves exact hydraulic journal");captureEngine(e,out/"tideworks-menu-restart-armed.ppm");
 tap(46);require(!e.paused(),"resume cancels the pending native restart");e.menu();tap(110);e.exportProgress(after,64);require(!std::memcmp(retained,after,64),"resume requires a new first restart tap");
 e.focusLost();e.pause(false);e.menu();tap(110);e.exportProgress(after,64);require(!std::memcmp(retained,after,64),"focus loss disarms a pending restart without losing progress");
 tap(110);e.exportProgress(after,64);require(!e.paused()&&e.status().ticks==0&&e.status().x==8&&after[44]==0,"second deliberate native tap restarts the chapter and clears only its in-stage record");
}
void resumeMatrix(const std::filesystem::path& out){
 unsigned completed=0,migrated=0,rejected=0;
 for(unsigned mask=0;mask<4;++mask)for(unsigned checkpoint=0;checkpoint<6;++checkpoint){
  CampaignProgress saved;saved.mode=1;saved.scenes[1]=8;saved.seeds[1]=sideworld::frontier_fixtures::Seed;
  auto* f=saved.frontier;f[0]='F';f[1]='R';f[2]=1;f[3]=2;f[4]=uint8_t(mask);f[5]=7;f[6]=15;f[8]=uint8_t(checkpoint);uint8_t bytes[64],again[64];saved.encode(bytes,64);
  Engine current;const auto before=current.status();const bool reachable=(mask&1)||checkpoint<2;
  if(!reachable){require(!current.importProgress(bytes,64)&&current.status().ticks==before.ticks,"recipe2 rejects unreachable east checkpoint behind closed shutters atomically");++rejected;}
  else require(current.importProgress(bytes,64),"every reachable recipe2 checkpoint loads");
  // Recipe1 was already published: preserve its progress while migrating only
  // the potentially stranded checkpoint, never its mechanism/restoration flags.
  f[3]=1;saved.encode(bytes,64);require(current.importProgress(bytes,64),"published recipe1 journal still imports");current.exportProgress(again,64);
  const unsigned anchor=reachable?checkpoint:1;require(again[47]==2&&again[52]==anchor&&again[48]==mask&&again[49]==7&&again[50]==15,"recipe1 normalization preserves restoration and chooses recoverable checkpoint");if(!reachable)++migrated;
  sideworld::frontier_fixtures::Pilot pilot;pilot.reset();constexpr unsigned phases[]={0,2,5,10,10,10};pilot.current=phases[anchor];unsigned ticks=0;
  for(;ticks<18000&&!current.status().complete;++ticks){const unsigned step=pilot.current;Input in=pilot.next(current.status());current.exportProgress(again,64);
   if((step==3&&(again[48]&1))||(step==11&&(again[48]&2))||(step==pilot.count-2&&!(again[48]&1)))in.pressed&=~Action;
   keys(current,in);current.advance(ticks%3==2?16666:16667);
  }
  if(!current.status().complete)std::cerr<<"resume stuck mask="<<mask<<" checkpoint="<<checkpoint<<" anchor="<<anchor<<" step="<<pilot.current<<" pos="<<current.status().x<<','<<current.status().y<<'\n';
  require(current.status().complete,"every valid or migrated checkpoint completes through ordinary production keys");++completed;
 }
 std::ofstream f(out/"resume-matrix.json");f<<"{\"status\":\"PASS\",\"ordinary_completed_continuations\":"<<completed<<",\"recipe1_safe_migrations\":"<<migrated<<",\"recipe2_unreachable_rejections\":"<<rejected<<",\"progress_preserved\":true,\"physical\":\"NOT RUN\"}\n";
 std::cout<<"resume matrix PASS "<<completed<<" complete, "<<migrated<<" migrations, "<<rejected<<" unreachable rejects\n";
}
void progress(){Engine e;CampaignProgress old;old.mode=1;old.scenes[1]=7;old.completed[1]=255;uint8_t bytes[64];old.encode(bytes,64);require(bytes[4]==1&&e.importProgress(bytes,64),"genuine v1 transport remains accepted");require(e.completedScenes(Mode::Sideworld)==255,"all original Sideworld completions retained");require(e.continueExpedition()&&e.status().scene==8,"completed 002 campaign leads to new Tideworks chapter");e.step({});e.exportProgress(bytes,64);const auto before=e.status();for(unsigned bit=0;bit<512;++bit){auto bad=std::array<uint8_t,64>{};std::memcpy(bad.data(),bytes,64);bad[bit/8]^=uint8_t(1u<<(bit%8));require(!e.importProgress(bad.data(),bad.size()),"bit corruption rejected atomically");require(e.status().x==before.x&&e.status().ticks==before.ticks,"rejected save preserves authority");}
 for(unsigned field:{48u,49u,50u,51u,52u,53u}){auto bad=std::array<uint8_t,64>{};std::memcpy(bad.data(),bytes,64);bad[field]=255;CampaignProgress::put(bad.data()+60,CampaignProgress::crc(bad.data(),60));require(!e.importProgress(bad.data(),64),"malformed frontier state rejected despite valid CRC");}
 auto falseEnding=std::array<uint8_t,64>{};std::memcpy(falseEnding.data(),bytes,64);falseEnding[48]=0;falseEnding[49]=7;falseEnding[51]=1;CampaignProgress::put(falseEnding.data()+60,CampaignProgress::crc(falseEnding.data(),60));require(!e.importProgress(falseEnding.data(),64),"claimed historical ending requires its outer campaign milestone even with valid CRC");
}
}
int main(int argc,char**argv){const std::filesystem::path out=argc>1?argv[1]:"/tmp/tideworks-tests";std::filesystem::create_directories(out);geometry();progress();shutterCausality(out);resumeMatrix(out);run(false,out);run(true,out);std::cout<<"PASS "<<checks<<" frontier checks\n";}
