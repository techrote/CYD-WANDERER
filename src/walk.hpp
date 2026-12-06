#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace wander {
constexpr int W=320,H=240, horizon=99;
constexpr float focal=150,eye=3.5f;
struct Point { float x,z; };
struct Island { float x,z,rx,rz; };
constexpr Island shore{0,9,11,22};
constexpr Point gate{4.7f,23.2f};
inline float square(float x){return x*x;}
inline float islandDepth(Island e, float x,float z){return square((x-e.x)/e.rx)+square((z-e.z)/e.rz);}
inline bool walkable(Point p){return islandDepth(shore,p.x,p.z)<0.80f;}
inline bool atGate(Point p){return square(p.x-gate.x)+square(p.z-gate.z)<square(2.0f);}
inline int clip(int x,int a,int b){return std::max(a,std::min(x,b));}
inline uint16_t rgb(int r,int g,int b){return uint16_t(((clip(r,0,255)>>3)<<11)|((clip(g,0,255)>>2)<<5)|(clip(b,0,255)>>3));}
inline uint32_t hash(uint32_t x){x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; return x^(x>>16);}
struct Camera {
  Point p{0,0}; float yaw=0,c=1,s=0;
  void angle(float a){yaw=a;c=std::cos(a);s=std::sin(a);}
  Point transform(Point q) const {float x=q.x-p.x,z=q.z-p.z;return {c*x-s*z,s*x+c*z};}
  Point world(float x,float z) const {return {p.x+c*x+s*z,p.z-s*x+c*z};}
  Point pick(int x,int y) const {float z=eye*focal/(y-horizon);return world((x-W/2)*z/focal,z);}
};
struct Walk {
  Camera camera{};
  Point target{0,0};
  unsigned scene=0, changes=0, arrivals=0;
  bool moving=false, needsRelease=false;
  bool tap(int x,int y){
    if(needsRelease || x<0 || x>=W || y<=horizon+5 || y>=H)return false;
    const auto p=camera.pick(x,y);
    if(!walkable(p))return false;
    target=p; moving=true; return true;
  }
  bool step(float seconds){
    if(!moving)return false;
    auto &p=camera.p;const float dx=target.x-p.x,dz=target.z-p.z;
    const float d=std::sqrt(dx*dx+dz*dz), speed=2.7f*std::min(seconds,0.07f);
    if(d>speed){p.x+=dx*(speed/d);p.z+=dz*(speed/d);return false;}
    p=target;moving=false;++arrivals;
    if(!atGate(p))return false;
    // VISI0NS-style scene change: replace scene state in process, discard old touch.
    scene^=1u; ++changes; camera=Camera{};target=camera.p;needsRelease=true;
    return true;
  }
};
struct Sprite { float x,z,w,h; int type,variant; };
constexpr Sprite fields[]={
  {-40,76,26,5,0,1},{-15,83,28,6,0,2},{-24,53,17,5,0,0},
  {27,67,25,6,0,1},{41,87,29,4,0,2},{36,52,10,4,0,1},
  {-29,58,7,14,1,1},{-25,55,8,11,1,2},{-18,55,4,8,1,0},
  {-13,79,7,10,1,1},{18,68,6,10,1,2},{23,66,8,13,1,2},{31,65,8,17,1,0},{36,69,5,15,1,1},
  {39,85,5,8,1,0},{45,84,4,9,1,1},{35,50,3,8,1,2},
  {-9,18,3.2f,7.8f,1,1},{-8,16.6f,1.7f,4.8f,1,2},{-9.4f,13,1.1f,3.4f,1,0},{-7.6f,16.1f,0.8f,2.2f,1,1},{-8.8f,15.4f,1.05f,2.8f,1,0},
  {-10,10,1.8f,0.8f,3,2},{9,11,2.0f,1.4f,3,0},{-7,24,1.3f,3.2f,1,0},
  {10,18,1.6f,3.8f,1,2},{gate.x-1.5f,gate.z,0.6f,2.4f,1,2},{gate.x+1.45f,gate.z,0.65f,2.8f,1,2},
};
constexpr Sprite lee[]={
  {-39,86,24,5,0,0},{-27,69,25,5,0,1},{25,70,28,5,0,2},{41,54,21,6,0,0},
  {-38,83,8,17,1,2},{-31,70,9,12,1,1},{-22,70,5,9,1,0},
  {20,71,9,15,1,1},{30,71,6,12,1,2},{41,57,9,18,1,2},{48,56,6,12,1,1},
  {8.1f,19,3.4f,9.0f,1,1},{9.9f,22,1.8f,7,1,2},{-9,15,3.1f,4.8f,1,0},
  {-10,7,2.4f,1.4f,3,1},{-8.5f,21,1.8f,1.6f,3,2},{10,9,1.7f,2.7f,1,2},
  {gate.x-1.5f,gate.z,0.6f,2.4f,1,2},{gate.x+1.45f,gate.z,0.65f,2.8f,1,2},
};
struct Projected {float z;int x,bottom,w,h,type,v;};
struct Frame {
  Projected sprites[32]; unsigned n=0; Camera cam{}; unsigned scene=0,tick=0;
  int glintX=216;
  bool marker=false; int markerX=0,markerY=0;
  void build(const Walk &walk,unsigned ms){
    cam=walk.camera;scene=walk.scene;tick=ms/145;n=0;
    glintX=(scene?94:229)-int(cam.yaw*128.0f);
    const auto *bank=scene?lee:fields;
    unsigned count=scene?sizeof(lee)/sizeof(Sprite):sizeof(fields)/sizeof(Sprite);
    for(unsigned i=0;i<count;++i){
      const auto &s=bank[i];const auto q=cam.transform({s.x,s.z});if(q.z<0.9f)continue;
      const float k=focal/q.z;
      int w=std::max(1,int(s.w*k/2)), h=std::max(1,int(s.h*k));
      int x=int(W/2+q.x*k);
      if(x+w<0 || x-w>=W)continue;
      Projected p{q.z,x,int(horizon+eye*k)+(s.type==0?h/2:0),w,h,s.type,s.variant};
      // Painter order for camera-facing sprites at fixed world points.
      unsigned j=n++;while(j && sprites[j-1].z<p.z){sprites[j]=sprites[j-1];--j;}sprites[j]=p;
    }
    marker=walk.moving;
    if(marker){const auto q=cam.transform(walk.target);marker=q.z>0.45f;
      if(marker){markerX=int(W/2+focal*q.x/q.z);markerY=int(horizon+focal*eye/q.z);}}
  }
  static void span(uint16_t *row,int a,int b,uint16_t c){
    a=std::max(a,0);b=std::min(b,W-1);if(a<=b)std::fill(row+a,row+b+1,c);
  }
  void sprite(uint16_t *row,int y,const Projected &p) const {
    const int t=p.bottom-y;
    if(t<0||t>=p.h)return;
    int u=t*256/p.h;
    const int x=p.x,v=p.v,w=p.w;
    if(p.type==0 || p.type==3){
      int f=u<90?40+2*u:u<165?220+(u-90)/3:245-2*(u-165);
      int r=std::max(1,w*f/256);
      int shift=(u-125)*(v-1)*w/900;
      span(row,x-r+shift,x+r+shift,u<135?rgb(5+v,21+v*3,33+v*5):rgb(16+4*v,72+5*v,82+5*v));
      if(u>155 && u<208)span(row,x-r/2+shift,x+2*r/3+shift,rgb(27,93,99));
      return;
    }
    int lean=(v-1)*u*w/650;
    int ramp=u>185?(256-u)*3: u<36?180+2*u:252-(u-36)/6;
    int left=x+lean-std::max(1,w*ramp/256);
    int right=x+lean+std::max(1,w*ramp/275);
    int spine=x+lean+w/6+(u-120)*w/1100;
    int boost=std::max(0,12-int(p.z/6));
    span(row,left,right,rgb(25+v*12+boost,101+v*14+boost,125+v*14+boost));
    span(row,left,spine,rgb(53+v*15+boost,164+v*14+boost,170+v*13+boost));
    if(u>22)span(row,spine,spine+std::max(0,w/9),rgb(151+v*12,222+v*5,225+v*7));
    if(u>178)span(row,left,std::min(right,spine),rgb(126+v*18,217+v*5,221+v*8));
    if(w>4 && u>46+v*10 && u<135+v*8){
      const int seam=left+(spine-left)*(u-v*10-30)/125;
      span(row,left+1,seam,rgb(44+v*12,135+v*14,148+v*13));
      if(w>10)span(row,seam,seam+1,rgb(73+v*10,184+v*8,193+v*9));
    }
  }
  void row(int y,uint16_t *dst) const {
    if(y<=horizon){
      int glow=clip(1200-(y-35)*(y-35),0,1200)/110;
      std::fill(dst,dst+W,rgb(4+y/22,12+y/4+glow,29+y/4+glow));
      for(int i=0;i<48;++i){
        auto h=hash(i+817);int sx=int(h%W)-int(cam.yaw*80),sy=int((h>>13)%87);
        if(y==sy && sx>=0 && sx<W)dst[sx]=i%8?rgb(42,86,103):rgb(137,176,162);
      }
      int dy=y-33;
      if(std::abs(dy)<28){
        for(int x=std::max(0,glintX-28);x<std::min(W,glintX+29);++x){
          int dx=x-glintX,q=dx*dx+dy*dy;
          if(q<784){int a=(784-q)/40;dst[x]=q<83?rgb(186+(q%13),240,217):rgb(8+a,33+a*3,54+a*2);}
        }
      }
      if(y>90 && y%3==0)span(dst,0,W-1,rgb(8,42+(y-90),63+(y-90)));
    }else{
      const float depth=eye*focal/(y-horizon);
      const auto left=cam.world(-W*0.5f*depth/focal,depth);
      const float step=depth/focal;
      int xf=int(std::lround(left.x*64)),zf=int(std::lround(left.z*64));
      // A subcell fixed-point step avoids repeated full-width rounding drift.
      int xi=xf*1024,zi=zf*1024;
      int ix=int(std::lround(cam.c*step*65536)),iz=int(std::lround(-cam.s*step*65536));
      const int gleam=glintX+int(hash(unsigned(y)*31+tick/3)%23)-11;
      int dist=y-horizon;
      for(int x=0;x<W;++x,xi+=ix,zi+=iz){
        xf=xi/1024;zf=zi/1024;
        auto noise=hash(uint32_t(xf/14)*131u+uint32_t(zf/12)*6043u);
        int ed=std::abs(x-gleam);
        bool ripple=((hash(unsigned(y)*71+tick/4)>>((x/16)%24))&1u) && ((y+(x/29))%5<2);
        int wave=ripple?4+int(noise%7):0;
        int sheen=(ripple&& ed<dist/3+12)?34-ed*29/(dist/3+12):0;
        int sx=xf*100/704,sz=(zf-576)*100/1408,edge=sx*sx+sz*sz;
        if(edge<10000){
          int rock=int(noise%7)+int((noise>>9)%5), seam=(xf+zf/2+(zf/80)*13)%113;
          bool path=std::abs(xf-(zf*13/64-80))<48+int(noise%20);
          int gx=xf-301,gz=zf-1485; int ds=gx*gx+gz*gz;
          if(edge>9180+int(noise%420))dst[x]=rgb(45+rock,115+rock,112+rock);
          else if(ds>6200&&ds<12600)dst[x]=rgb(45+rock,121+rock,128+rock);
          else if(path)dst[x]=rgb(38+rock,83+rock,89+rock);
          else dst[x]=scene?rgb(22+rock,47+rock,66+rock):rgb(17+rock,54+rock+(seam<4&&seam>=0?7:0),64+rock);
        }else{
          dst[x]=rgb(5+wave/2+sheen/3,44+dist/7+wave+sheen,67+dist/8+wave+sheen);
        }
      }
    }
    for(unsigned i=0;i<n;++i)sprite(dst,y,sprites[i]);
    int m=std::abs(y-markerY);
    if(marker && (m==0||m==2)) {
      const int w=m==0?6:4;
      span(dst,markerX-w,markerX-w+1,rgb(143,237,212));
      span(dst,markerX+w-1,markerX+w,rgb(143,237,212));
    }
  }
};
inline bool selfTest(){
  Walk w;
  if(w.tap(160,horizon) || w.tap(300,119))return false;
  if(!w.tap(160,155))return false;
  for(int k=0;k<500&&w.moving;++k){w.step(0.05f);if(!walkable(w.camera.p))return false;}
  if(w.moving||w.arrivals!=1||w.changes!=0)return false;
  w=Walk{};
  for(int cycle=0;cycle<2;++cycle){
    w.needsRelease=false;
    const auto g=w.camera.transform(gate);
    const int x=int(std::lround(W/2+focal*g.x/g.z)), y=int(std::lround(horizon+eye*focal/g.z));
    if(!w.tap(x,y))return false;
    for(int k=0;k<500&&w.moving;++k){w.step(0.05f);if(!walkable(w.camera.p))return false;}
    if(w.moving||!w.needsRelease||w.scene!=unsigned((cycle+1)%2)||w.tap(160,180))return false;
  }
  return w.changes==2;
}
}

