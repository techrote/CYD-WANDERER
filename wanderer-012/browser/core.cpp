#include "visions/app.h"
#include "visions/course.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <emscripten/emscripten.h>
namespace {
alignas(16) uint8_t arena[visions::kSceneArenaCapacity];
visions::App app(arena,sizeof(arena));
uint8_t rgba[320*240*4];uint16_t row[320];char status[768];uint32_t time_ms=0;
}
extern "C" {
EMSCRIPTEN_KEEPALIVE int w_route(unsigned route){const bool ok=app.selectTravel(route);if(ok){app.step(true);app.refreshProjection();}return ok;}
EMSCRIPTEN_KEEPALIVE void w_input(int x,int y,int down){app.input({true,down!=0,x,y,time_ms});}
EMSCRIPTEN_KEEPALIVE void w_cancel(){app.cancelInput();}
EMSCRIPTEN_KEEPALIVE void w_key(unsigned key,int down){if(key<=unsigned(visions::TravelKey::Menu))app.travelKey(visions::TravelKey(key),down!=0);}
EMSCRIPTEN_KEEPALIVE void w_tick(unsigned ticks){for(unsigned i=0;i<std::min(ticks,6u);++i){time_ms+=16;app.step(true);}app.refreshProjection();}
EMSCRIPTEN_KEEPALIVE const uint8_t* w_render(){
  if(!app.scene())return rgba;const auto context=app.renderContext();
  for(int y=0;y<240;++y){app.scene()->renderSpan(0,y,320,row,context);app.overlaySpan(0,y,320,row);
    for(int x=0;x<320;++x){const uint16_t c=row[x];uint8_t* p=rgba+(y*320+x)*4;p[0]=uint8_t((c>>11)*255/31);p[1]=uint8_t(((c>>5)&63)*255/63);p[2]=uint8_t((c&31)*255/31);p[3]=255;}}
  return rgba;
}
EMSCRIPTEN_KEEPALIVE const char* w_status(){
  int x=0,y=0;unsigned h=0;bool reverse=false;const auto* s=app.scene();const auto* c=s?s->courseControl():nullptr;
  if(s)s->coursePose(x,y,h,reverse);
  std::snprintf(status,sizeof(status),"{\"scene\":\"%s\",\"preset\":%u,\"x_q8\":%d,\"y_q8\":%d,\"heading\":%u,\"throttle_q8\":%d,\"steer_q8\":%d,\"speed_percent\":%u,\"terrain_occlusion\":%s,\"owner\":\"%s\",\"key_mask\":%u,\"pitch_q8\":%d,\"hud\":%s,\"state_hash\":\"%016llx\",\"arena_bytes\":%u,\"physical\":\"NOT-RUN\"}",
    s?s->info().id:"none",app.preset(),x,y,h,c?c->throttle:0,c?c->steer:0,c?c->config.speed_percent:0,c&&c->config.terrain_occlusion?"true":"false",visions::travelOwnerName(app.travelOwner()),app.travelKeyMask(),s?s->travelPitchDegreesQ8():-1,app.hud()?"true":"false",static_cast<unsigned long long>(s?s->stateHash():0),unsigned(app.arenaUsed()));
  return status;
}
}
