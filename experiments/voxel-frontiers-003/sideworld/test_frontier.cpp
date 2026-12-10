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
void geometry(){sideworld::World w;w.generate(8,7);require(w.material(200,75)==8&&w.material(362,75)==0,"initial west sluice blocks and east sluice passes");require(w.material(250,44)==0,"initial high span is genuinely absent");
 for(unsigned mask=0;mask<4;++mask){sideworld::frontier::apply(w,uint8_t(mask));require(w.solid(200,75)==!(mask&1),"west sluice matches flow");require(w.solid(362,75)==bool(mask&1),"east sluice reverses with linked flow");require(w.solid(250,44)==bool(mask&2),"return bridge changes actual floor occupancy");require(w.climbable(383,79),"water never overwrites ladder entry");for(unsigned id=0;id<6;++id){const auto p=sideworld::frontier::checkpoint(id);require(!sideworld::overlapsSolid(w,p.x,p.y)&&sideworld::overlapsSolid(w,p.x,p.y+.04f),"every persistent checkpoint is supported for all reversible states");}}
}
void run(bool lower,const std::filesystem::path& out){sideworld::Sideworld direct;direct.reset(8,sideworld::frontier_fixtures::Seed);auto keyboard=std::make_unique<Engine>(),touch=std::make_unique<Engine>();keyboard->select(Mode::Sideworld,8,sideworld::frontier_fixtures::Seed);touch->select(Mode::Sideworld,8,sideworld::frontier_fixtures::Seed);sideworld::frontier_fixtures::Pilot pilot;pilot.reset(lower);Touch pointer;
 const std::string name=lower?"tideworks-lower-return":"tideworks-bridge-return";std::ofstream trace(out/(name+"-keys.csv"));trace<<"tick,x,y,throttle,held,pressed,player_x,player_y,collected,complete\n";unsigned tick=0,shots=0;capture(direct,out/(name+"-opening.ppm"));
 for(;tick<18000&&!direct.status().complete;++tick){const unsigned old=pilot.current;const Input i=pilot.next(direct.status());direct.tick(i);keys(*keyboard,i);pointer.apply(*touch,i);const unsigned us=tick%3==2?16666:16667;keyboard->advance(us);touch->advance(us);const auto a=direct.status(),b=keyboard->status(),c=touch->status();
  require(a.x==b.x&&a.y==b.y&&a.speed==b.speed&&a.collected==b.collected&&a.complete==b.complete,"actual keyboard dispatcher matches direct authority");
  if(a.x!=c.x||a.y!=c.y)std::cerr<<"touch divergence "<<tick<<' '<<a.x<<','<<a.y<<' '<<c.x<<','<<c.y<<'\n';
  require(a.x==c.x&&a.y==c.y&&a.speed==c.speed&&a.collected==c.collected&&a.complete==c.complete,"one-contact footer/swipe dispatcher matches authority");
  require(!sideworld::overlapsSolid(direct.world(),a.x,a.y),"route body stays outside real solids");require(direct.recoveries()==0,"ordinary route has no recovery warp");
  trace<<tick<<','<<i.x<<','<<i.y<<",0,"<<i.held<<','<<i.pressed<<','<<std::setprecision(9)<<a.x<<','<<a.y<<','<<a.collected<<','<<a.complete<<'\n';
  if(old!=pilot.current){capture(direct,out/(name+"-step-"+std::to_string(shots++)+".ppm"));
   uint8_t saved[64];require(keyboard->exportProgress(saved,64),"source exports current restored frontier");CampaignProgress p;require(CampaignProgress::decode(saved,64,p)&&saved[4]==2,"frontier extension keeps 64-byte journal and uses version2");
   auto resumed=std::make_unique<Engine>();require(resumed->importProgress(saved,64),"version2 restores authored checkpoint");const auto rs=resumed->status();require(rs.scene==8&&rs.collected==a.collected,"resume retains instruments and bridge progress");
   uint8_t again[64];resumed->exportProgress(again,64);require(!std::memcmp(saved+44,again+44,16),"frontier state survives save/reload exactly");
  }
 }
 require(direct.status().complete&&direct.relayMask()==7&&direct.switchMask()==2,"all instruments restored, original water direction recovered and camp reached");require(tick<18000,"bounded ordinary route completes");capture(direct,out/(name+"-final.ppm"));
 std::ofstream f(out/(name+"-result.json"));f<<"{\"status\":\"PASS\",\"ticks\":"<<tick<<",\"recoveries\":"<<direct.recoveries()<<",\"world_bytes\":"<<sideworld::World::StorageBytes<<",\"mode_bytes\":"<<sizeof(direct)<<",\"controller\":\"direct + production Engine keyboard + single contact pointer\",\"physical\":\"NOT RUN\"}\n";
 std::cout<<name<<" PASS ticks="<<tick<<" archives="<<int(direct.discoveries())<<" mode_bytes="<<sizeof(direct)<<'\n';
}
void progress(){Engine e;CampaignProgress old;old.mode=1;old.scenes[1]=7;old.completed[1]=255;uint8_t bytes[64];old.encode(bytes,64);require(bytes[4]==1&&e.importProgress(bytes,64),"genuine v1 transport remains accepted");require(e.completedScenes(Mode::Sideworld)==255,"all original Sideworld completions retained");require(e.continueExpedition()&&e.status().scene==8,"completed 002 campaign leads to new Tideworks chapter");e.step({});e.exportProgress(bytes,64);const auto before=e.status();for(unsigned bit=0;bit<512;++bit){auto bad=std::array<uint8_t,64>{};std::memcpy(bad.data(),bytes,64);bad[bit/8]^=uint8_t(1u<<(bit%8));require(!e.importProgress(bad.data(),bad.size()),"bit corruption rejected atomically");require(e.status().x==before.x&&e.status().ticks==before.ticks,"rejected save preserves authority");}
 for(unsigned field:{48u,49u,50u,51u,52u,53u}){auto bad=std::array<uint8_t,64>{};std::memcpy(bad.data(),bytes,64);bad[field]=255;CampaignProgress::put(bad.data()+60,CampaignProgress::crc(bad.data(),60));require(!e.importProgress(bad.data(),64),"malformed frontier state rejected despite valid CRC");}
}
}
int main(int argc,char**argv){const std::filesystem::path out=argc>1?argv[1]:"/tmp/tideworks-tests";std::filesystem::create_directories(out);geometry();progress();run(false,out);run(true,out);std::cout<<"PASS "<<checks<<" frontier checks\n";}
