#include "isometric.hpp"
#include "expedition_fixture.hpp"
#include "../common/input.hpp"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
using namespace tangents;
using tangents::isometric::Isometric;
namespace fixture=tangents::isometric::fixture;
namespace {
uint64_t checks=0,visibleMarkers=0,correctedPixels=0,touchActions=0,frames=0;
void check(bool value){++checks;if(!value){std::fprintf(stderr,"marker check %llu failed\n",(unsigned long long)checks);std::abort();}}
bool objectColor(uint16_t value){
  constexpr uint16_t colors[]={rgb565(49,65,77),rgb565(121,255,187),rgb565(255,176,79),
    rgb565(88,216,158),rgb565(150,99,60),rgb565(113,174,157),rgb565(226,170,253),
    rgb565(252,240,255),rgb565(151,255,195),rgb565(173,220,234),rgb565(245,224,176),
    rgb565(212,125,79),rgb565(111,76,69),rgb565(74,137,157),rgb565(25,34,46)};
  for(auto c:colors)if(c==value)return true;return false;
}
void inspect(Isometric& game){
  game.prepare(1,RenderSettings{});++frames;
  std::array<uint16_t,Width*Height> image;
  for(int y=0;y<Height;++y)game.renderRow(y,0,Width,image.data()+y*Width);
  // Terrain-only picking still has its independent full polygon oracle in the
  // retained tests. Any newly selectable pixel must be an actually drawn object.
  for(int y=28;y<216;y+=3)for(int x=0;x<Width;x+=3){
    int ax=-1,az=-1,bx=-1,bz=-1;
    const bool a=game.pick(x,y,ax,az),b=game.pickTarget(x,y,bx,bz);
    if(a!=b||(a&&b&&(ax!=bx||az!=bz))){
      ++correctedPixels;check(b&&objectColor(image[y*Width+x]));
    }
  }
  for(unsigned kind=0;kind<2;++kind)for(unsigned i=0;i<(kind?game.discoveryTotal():4);++i){
    float x=0,z=0;check(kind?game.discoveryLocation(i,x,z):game.relayLocation(i,x,z));
    int px=0,py=0;game.project(x,z,game.heightAt(int(x),int(z)),px,py);
    py-=kind?4:17;
    if(px<0||px>=Width||py<28||py>=216)continue;
    const uint16_t expected=kind?rgb565(252,240,255):
      (game.relayMask()&(1u<<i))?rgb565(121,255,187):rgb565(255,176,79);
    if(image[py*Width+px]!=expected)continue; // a real foreground surface occludes it
    // Two same-colour relay heads can overlap in projection. Retain those pixels
    // in the general drawn-object check; only uniquely visible centres identify
    // a particular anchor without consulting the production picking code.
    bool ambiguous=false;
    if(!kind)for(unsigned j=0;j<4;++j)if(j!=i){
      float ox,oz;game.relayLocation(j,ox,oz);int qx,qy;
      game.project(ox,oz,game.heightAt(int(ox),int(oz)),qx,qy);qy-=17;
      if(std::abs(qx-px)+std::abs(qy-py)<=4)ambiguous=true;
    }
    if(ambiguous)continue;
    ++visibleMarkers;int cx=-1,cz=-1;
    check(game.pickTarget(px,py,cx,cz)&&cx==int(x)&&cz==int(z));
    const auto before=game.status();const float distance=std::hypot(before.x-x,before.z-z);
    if(distance<1.25f){
      // Tap the visible marker through the shared single-contact dispatcher.
      // Copying the state isolates the experiment, but no pose/progress is set.
      Isometric tapped=game;InputRouter router;router.mode(Mode::Isometric);
      router.expeditionActions(before.scene!=0);router.pointer(true,px,py);router.pointer(false,px,py);
      tapped.tick(router.consume());++touchActions;
      if(kind)check(tapped.discoveryMask()&(1u<<i));else check(tapped.relayMask()&(1u<<i));
    }
  }
}
}
int main(){
  for(unsigned scene=0;scene<4;++scene){
    Isometric game;game.reset(scene,103);inspect(game);
    const auto route=fixture::route(scene);
    for(unsigned p=0;p<route.count;++p){const auto target=route.points[p];unsigned budget=0;
      while(!fixture::arrived(game.status(),target)&&budget++<1800)game.tick(fixture::steer(game.status(),target));
      check(budget<1800);
      if(target.survey){inspect(game);Input action;action.pressed=Action;game.tick(action);}
    }
    check(game.status().complete&&game.status().collected==4);
    check(game.discoveryMask()==(scene?3:0));inspect(game);
  }
  check(visibleMarkers>=40&&correctedPixels>=100&&touchActions>=16);
  int x,z;Isometric empty;check(!empty.pickTarget(-1,0,x,z)&&!empty.pickTarget(0,Height,x,z));
  std::printf("{\"status\":\"PASS\",\"frames\":%llu,\"checks\":%llu,\"visible_marker_centres\":%llu,\"corrected_drawn_pixels\":%llu,\"ordinary_touch_actions\":%llu,\"sizeof_isometric\":%zu,\"physical\":\"NOT-RUN\"}\n",(unsigned long long)frames,(unsigned long long)checks,(unsigned long long)visibleMarkers,(unsigned long long)correctedPixels,(unsigned long long)touchActions,sizeof(Isometric));
}
