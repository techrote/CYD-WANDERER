#include "session.hpp"
#include <emscripten/emscripten.h>
#include <cstdio>
#include <cstring>
namespace {tangents::cavern::Session session;uint8_t rgba[320*240*4];uint16_t row[320];char status[1400],saved[129];uint32_t hash=0;double prepareUs=0,rowsUs=0;}
extern "C" {
EMSCRIPTEN_KEEPALIVE int cave_reset(){return session.reset();}
EMSCRIPTEN_KEEPALIVE void cave_key(int k,int down){if(k>=0&&k<int(tangents::Key::Count))session.key(tangents::Key(k),down!=0);}
EMSCRIPTEN_KEEPALIVE void cave_pointer(int down,int x,int y,int valid){session.pointer(down!=0,x,y,valid!=0);}
EMSCRIPTEN_KEEPALIVE void cave_advance(unsigned us){session.advance(tangents::clamp(us,0u,10000000u));}
EMSCRIPTEN_KEEPALIVE float cave_alpha(){return session.alpha();}
EMSCRIPTEN_KEEPALIVE void cave_step(float x,float y,float look,unsigned held,unsigned pressed){tangents::Input i;i.x=x;i.y=y;i.throttle=look;i.held=held;i.pressed=pressed;session.step(i);}
EMSCRIPTEN_KEEPALIVE void cave_pause(int value){session.pause(value!=0);}
EMSCRIPTEN_KEEPALIVE void cave_blur(){session.focusLost();}
EMSCRIPTEN_KEEPALIVE void cave_speed(float value){session.speed(value);}
EMSCRIPTEN_KEEPALIVE const char* cave_save(){uint8_t p[64];session.save(p,64);constexpr char h[]="0123456789abcdef";for(unsigned i=0;i<64;++i){saved[2*i]=h[p[i]>>4];saved[2*i+1]=h[p[i]&15];}saved[128]=0;return saved;}
EMSCRIPTEN_KEEPALIVE int cave_load(const char* p){if(!p||std::strlen(p)!=128)return 0;uint8_t b[64];const auto nib=[](char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;};for(unsigned i=0;i<64;++i){const int a=nib(p[2*i]),c=nib(p[2*i+1]);if(a<0||c<0)return 0;b[i]=uint8_t(a*16+c);}return session.load(b,64);}
EMSCRIPTEN_KEEPALIVE const uint8_t* cave_frame(float alpha){const double a=emscripten_get_now();if(!session.beginFrame(alpha))return rgba;const double b=emscripten_get_now();prepareUs=(b-a)*1000;hash=2166136261u;
 for(int y=0;y<240;++y){session.renderRow(y,0,320,row);for(int x=0;x<320;++x){const auto p=row[x];hash=(hash^uint8_t(p))*16777619u;hash=(hash^uint8_t(p>>8))*16777619u;const unsigned i=unsigned((y*320+x)*4);rgba[i]=uint8_t(((p>>11)*255+15)/31);rgba[i+1]=uint8_t((((p>>5)&63)*255+31)/63);rgba[i+2]=uint8_t(((p&31)*255+15)/31);rgba[i+3]=255;}}
 session.endFrame();rowsUs=(emscripten_get_now()-b)*1000;return rgba;}
EMSCRIPTEN_KEEPALIVE const char* cave_status(){const auto& g=session.game();const auto s=g.status();std::snprintf(status,sizeof(status),"{\"x\":%.6f,\"y\":%.6f,\"z\":%.6f,\"heading\":%.6f,\"pitch\":%.6f,\"speed\":%.6f,\"cruise\":%.2f,\"ticks\":%u,\"mask\":%u,\"archives\":%u,\"complete\":%s,\"climbing\":%s,\"paused\":%s,\"collisions\":%u,\"revision\":%u,\"state_hash\":%u,\"hash\":%u,\"frame_steps\":%u,\"max_ray_steps\":%u,\"mode_bytes\":%u,\"world_bytes\":%u,\"image_bytes\":%u,\"prepare_us\":%.3f,\"rows_us\":%.3f,\"dropped_ticks\":%u}",double(s.x),double(s.y),double(s.z),double(s.heading),double(s.pitch),double(s.speed),double(g.cruiseSpeed()),unsigned(s.ticks),unsigned(g.restored()),unsigned(g.discoveries()),s.complete?"true":"false",g.climbing()?"true":"false",session.paused()?"true":"false",unsigned(s.collisions),unsigned(g.revision()),unsigned(g.stateHash()),unsigned(hash),unsigned(g.frameSteps()),unsigned(g.maxRaySteps()),unsigned(sizeof(g)),unsigned(g.WorldBytes),unsigned(g.ImageBytes),prepareUs,rowsUs,unsigned(session.dropped()));return status;}
EMSCRIPTEN_KEEPALIVE const char* cave_objective(){return session.game().status().objective;}
}
