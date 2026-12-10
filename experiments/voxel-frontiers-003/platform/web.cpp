#include "../common/engine.hpp"
#include <emscripten/emscripten.h>
#include <cstdio>
#include <cstring>
namespace {
tangents::Engine engine;
// Host/browser-only presentation conversion. Never linked into ESP32 firmware.
uint8_t rgba[320*240*4];uint16_t row[320];char status[1536],saved[129];uint32_t pixelHash=0;
double simulationUs=0,prepareUs=0,rowsUs=0;
}
extern "C" {
EMSCRIPTEN_KEEPALIVE int lab_init(){engine.restart();return 1;}
EMSCRIPTEN_KEEPALIVE void lab_advance(int us){const double start=emscripten_get_now();engine.advance(unsigned(tangents::clamp(us,0,10000000)));simulationUs=(emscripten_get_now()-start)*1000;}
EMSCRIPTEN_KEEPALIVE float lab_alpha(){return engine.alpha();}
EMSCRIPTEN_KEEPALIVE void lab_key(int key,int down){if(key>=0&&key<int(tangents::Key::Count))engine.key(tangents::Key(key),down!=0);}
EMSCRIPTEN_KEEPALIVE void lab_pointer(int down,int x,int y,int valid){engine.pointer(down!=0,x,y,valid!=0);}
EMSCRIPTEN_KEEPALIVE void lab_menu(){engine.menu();}
EMSCRIPTEN_KEEPALIVE void lab_help(){engine.help();}
EMSCRIPTEN_KEEPALIVE void lab_focus_lost(){engine.focusLost();}
EMSCRIPTEN_KEEPALIVE int lab_pause(int paused){return engine.pause(paused!=0);}
EMSCRIPTEN_KEEPALIVE int lab_mode(int mode){return mode>=0&&mode<3&&engine.selectMode(tangents::Mode(mode));}
EMSCRIPTEN_KEEPALIVE int lab_scene(int scene,unsigned seed){return scene>=0&&scene<engine.sceneCount()&&engine.select(engine.mode(),uint8_t(scene),seed);}
EMSCRIPTEN_KEEPALIVE int lab_mode_scenes(int mode){return mode>=0&&mode<3?engine.sceneCountFor(tangents::Mode(mode)):0;}
EMSCRIPTEN_KEEPALIVE int lab_scene_count(){return engine.sceneCount();}
EMSCRIPTEN_KEEPALIVE const char* lab_scene_name(int scene){return engine.sceneName(uint8_t(scene));}
EMSCRIPTEN_KEEPALIVE void lab_restart(){engine.restart();}
EMSCRIPTEN_KEEPALIVE int lab_campaign(){return engine.continueExpedition();}
EMSCRIPTEN_KEEPALIVE const char* lab_save(){
 uint8_t bytes[tangents::CampaignProgress::Bytes];engine.exportProgress(bytes,sizeof(bytes));
 constexpr char hex[]="0123456789abcdef";for(unsigned i=0;i<sizeof(bytes);++i){saved[i*2]=hex[bytes[i]>>4];saved[i*2+1]=hex[bytes[i]&15];}saved[128]=0;return saved;
}
EMSCRIPTEN_KEEPALIVE const char* lab_save_legacy(){
 uint8_t bytes[tangents::CampaignProgress::Bytes];engine.exportProgress(bytes,sizeof(bytes));
 tangents::CampaignProgress p;if(!tangents::CampaignProgress::decode(bytes,sizeof(bytes),p))return "";
 std::memset(p.frontier,0,sizeof(p.frontier));p.completed[1]&=255u;if(p.scenes[1]>=8)p.scenes[1]=7;p.encode(bytes,sizeof(bytes));
 constexpr char hex[]="0123456789abcdef";for(unsigned i=0;i<sizeof(bytes);++i){saved[i*2]=hex[bytes[i]>>4];saved[i*2+1]=hex[bytes[i]&15];}saved[128]=0;return saved;
}
EMSCRIPTEN_KEEPALIVE int lab_load(const char* text){
 if(!text||std::strlen(text)!=128)return 0;
 uint8_t bytes[tangents::CampaignProgress::Bytes];
 const auto nibble=[](char c)->int{return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;};
 for(unsigned i=0;i<sizeof(bytes);++i){const int a=nibble(text[i*2]),b=nibble(text[i*2+1]);if(a<0||b<0)return 0;bytes[i]=uint8_t(a*16+b);}
 return engine.importProgress(bytes,sizeof(bytes));
}
EMSCRIPTEN_KEEPALIVE void lab_quality(int q){engine.quality(tangents::Quality(tangents::clamp(q,0,2)));}
EMSCRIPTEN_KEEPALIVE void lab_calm(int value){engine.calm(value!=0);}
EMSCRIPTEN_KEEPALIVE void lab_guidance(int value){engine.guidance(value!=0);}
// Replay is the ordinary post-routing input contract. It cannot set pose,
// progress, terrain or completion flags and is shared with native witnesses.
EMSCRIPTEN_KEEPALIVE void lab_step(float x,float y,float throttle,unsigned held,unsigned pressed){
 tangents::Input input;input.x=x;input.y=y;input.throttle=throttle;input.held=held;input.pressed=pressed;engine.step(input);
}
EMSCRIPTEN_KEEPALIVE const uint8_t* lab_frame(float alpha){
 const double start=emscripten_get_now();
 if(!engine.beginFrame(alpha))return rgba;
 const double prepared=emscripten_get_now();prepareUs=(prepared-start)*1000;
 uint32_t hash=2166136261u;
 for(int y=0;y<240;++y){engine.renderRow(y,0,320,row);for(int x=0;x<320;++x){
 const uint16_t p=row[x];hash=(hash^uint8_t(p))*16777619u;hash=(hash^uint8_t(p>>8))*16777619u;
 const int i=(y*320+x)*4;rgba[i]=uint8_t(((p>>11)*255+15)/31);rgba[i+1]=uint8_t((((p>>5)&63)*255+31)/63);rgba[i+2]=uint8_t(((p&31)*255+15)/31);rgba[i+3]=255;
 }}engine.endFrame();rowsUs=(emscripten_get_now()-prepared)*1000;pixelHash=hash;return rgba;
}
EMSCRIPTEN_KEEPALIVE const char* lab_status(){
 const auto s=engine.status();const auto m=engine.metrics();const auto w=engine.counters();
 std::snprintf(status,sizeof(status),"{\"mode\":%u,\"scene\":%u,\"seed\":%u,\"ticks\":%u,\"x\":%.6f,\"y\":%.6f,\"z\":%.6f,\"heading\":%.6f,\"pitch\":%.6f,\"speed\":%.6f,\"clearance\":%.6f,\"collected\":%u,\"total\":%u,\"complete\":%s,\"paused\":%s,\"help\":%s,\"collisions\":%u,\"arena_bytes\":%u,\"engine_bytes\":%u,\"dropped_ticks\":%u,\"quality\":%u,\"calm\":%s,\"guidance\":%s,\"samples\":%u,\"faces\":%u,\"hash\":%u}",
 unsigned(engine.mode()),unsigned(s.scene),unsigned(s.seed),unsigned(s.ticks),double(s.x),double(s.y),double(s.z),double(s.heading),double(s.pitch),double(s.speed),double(s.clearance),unsigned(s.collected),unsigned(s.total),s.complete?"true":"false",engine.paused()?"true":"false",engine.helpVisible()?"true":"false",unsigned(s.collisions),unsigned(engine.arenaBytes()),unsigned(sizeof(engine)),unsigned(m.droppedTicks),unsigned(engine.settings().quality),engine.settings().calm?"true":"false",engine.settings().guidance?"true":"false",unsigned(w.terrainSamples),unsigned(w.faces),unsigned(pixelHash));
 const size_t used=std::strlen(status);
 if(used&&used<sizeof(status)-1)std::snprintf(status+used-1,sizeof(status)-used+1,",\"completed_mask\":%u,\"campaign_done\":%u,\"campaign_total\":%u,\"progress_revision\":%u,\"grounded\":%s,\"prepare_us\":%.3f,\"rows_convert_us\":%.3f,\"simulation_us\":%.3f,\"spans\":%u,\"pixels\":%u,\"optional_count\":%u,\"optional_total\":%u}",
 unsigned(engine.completedScenes(engine.mode())),engine.expeditionCompleted(),engine.expeditionTotal(),unsigned(engine.progressRevision()),s.grounded?"true":"false",prepareUs,rowsUs,simulationUs,unsigned(w.spans),unsigned(w.pixels),engine.optionalCount(),engine.optionalTotal());return status;
}
EMSCRIPTEN_KEEPALIVE const char* lab_objective(){return engine.status().objective;}
}
