#include "common/engine.hpp"
#include "aviator/fixture.hpp"
#include "sideworld/fixtures.hpp"
#include "sideworld/expedition_fixtures.hpp"
#include "isometric/expedition_fixture.hpp"
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace tangents;
unsigned frames=0,ticks=0;
void capture(Engine& e,const std::filesystem::path& root,const std::string& name){
 for(unsigned q=0;q<3;++q){e.quality(Quality(q));e.beginFrame(1);std::ofstream f(root/(name+"-q"+std::to_string(q)+".rgb565"),std::ios::binary);std::array<uint16_t,Width> row;
  for(int y=0;y<Height;++y){e.renderRow(y,0,Width,row.data());for(auto p:row){const char bytes[]={char(p),char(p>>8)};f.write(bytes,2);}}e.endFrame();++frames;}
}
int main(int argc,char** argv){const std::filesystem::path out=argv[1];std::filesystem::create_directories(out);std::ofstream states(out/"states.csv");states<<"mode,scene,ticks,x,y,z,collected,complete\n";
 for(unsigned mode=0;mode<3;++mode)for(unsigned scene=0;scene<(mode==2?4u:8u);++scene){
  auto e=std::make_unique<Engine>();e->select(Mode(mode),uint8_t(scene),0x12345678u);const auto name=std::to_string(mode)+"-"+std::to_string(scene);capture(*e,out,name+"-opening");
  if(mode==0){aviator::Aviator cue;cue.reset(uint8_t(scene),0x12345678u);for(unsigned n=0;n<20000&&!e->status().complete;++n){const auto i=aviator::expeditionInput(cue);e->step(i);cue.tick(i);++ticks;}}
  else if(mode==1){sideworld::expedition_fixtures::Pilot p;p.reset(uint8_t(scene));for(unsigned n=0;n<20000&&!e->status().complete;++n){const auto i=scene<3?sideworld::fixtures::inputAt(sideworld::fixtures::Routes[scene],n):p.next(e->status());e->step(i);++ticks;}}
  else{const auto route=isometric::fixture::route(scene);for(unsigned p=0;p<route.count;++p){unsigned n=0;for(;n<1800&&!isometric::fixture::arrived(e->status(),route.points[p]);++n){e->step(isometric::fixture::steer(e->status(),route.points[p]));++ticks;}if(n==1800)throw std::runtime_error("Mesa ordinary route stalled");if(route.points[p].survey){Input i;i.pressed=Action;e->step(i);++ticks;}}}
  const auto s=e->status();if(!s.complete)throw std::runtime_error("Original ordinary route did not complete");states<<mode<<','<<scene<<','<<s.ticks<<','<<s.x<<','<<s.y<<','<<s.z<<','<<s.collected<<','<<s.complete<<'\n';
  capture(*e,out,name+"-complete");e->pause(true);capture(*e,out,name+"-paused");e->help();capture(*e,out,name+"-help");
 }
 std::cout<<"PASS predecessor scenes=20 frames="<<frames<<" ordinary_ticks="<<ticks<<'\n';return argc<2;
}
