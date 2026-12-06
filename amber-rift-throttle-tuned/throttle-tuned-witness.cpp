#include "worlds_probe.inc"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace visions;
using namespace visions::population;

int main(){
  RiftThrottle t; CourseControl c; c.active=true;
  constexpr int F=RiftThrottle::full;
  auto touch=[&](int x,int y,bool down,uint32_t ms){assert(t.touch(c,x,y,down,ms));};
  auto step=[&](){int dx=0,dy=0;t.delta(32767,0,24,dx,dy);assert(dy==0);return dx;};
  assert(t.speedAt(0)==2*F && t.speedAt(62)==F && t.speedAt(239)==-F && t.speedAt(120)==0);
  for(int y=1;y<240;++y)assert(t.speedAt(y)<=t.speedAt(y-1));
  touch(160,28,true,10);assert(t.target==F);touch(0,0,false,60);
  assert(t.target==0 && t.resume==F);
  for(int i=0;i<24;++i){int old=t.current;step();assert(t.current<old&&t.current>=0);}
  assert(t.current==0 && step()==0);
  touch(160,212,true,100);touch(0,0,false,166);assert(t.target==F);
  for(int i=0;i<24;++i){int old=t.current;step();assert(t.current>old&&t.current<=F);}
  assert(t.current==F);
  touch(155,100,true,200);touch(180,205,true,250);touch(300,205,true,280);
  assert(t.target==t.speedAt(205)&&t.target<0 && c.steer==0);
  touch(0,0,false,315);
  const int saved=t.target;
  bool zero=false;
  for(int i=0;i<48;++i){const int old=t.current;step();assert(t.current<=old);if(t.current<=0)zero=true;}
  assert(zero&&t.current==saved);
  touch(160,60,true,350);touch(0,0,false,400);
  for(int i=0;i<24;++i)step();
  assert(t.current==0 && t.resume==saved);
  touch(160,60,true,410);touch(-1,-1,false,0);assert(t.target==0);
  touch(160,60,true,500);touch(0,0,false,900);assert(t.target==0);
  touch(160,60,true,910);touch(0,0,false,960);assert(t.target==saved);
  touch(16,120,true,1000);assert(c.steer==-1 && t.target==saved);
  touch(160,180,true,1020);assert(c.steer==0 && t.target==saved);
  touch(300,180,true,1050);assert(c.steer==1 && t.target==saved);
  touch(0,0,false,1100);assert(!c.down && !c.steer && t.target==saved);
  touch(160,84,true,1200);touch(160,120,true,1230);touch(0,0,false,1260);
  assert(t.target==0);
  RiftThrottle fast; fast.target=2*F;
  int fastDist=0;
  for(int i=0;i<24;++i){int dx,dy; fast.delta(32767,0,24,dx,dy);}
  assert(fast.current==2*F);
  for(int i=0;i<256;++i){
    int dx,dy; fast.delta(32767,0,24,dx,dy);
    assert(dx>=47 && dx<=48 && dy==0); fastDist+=dx;
  }
  assert(fastDist>=12286 && fastDist<=12288);
  uint32_t h=65000; RiftThrottle turn;
  for(int i=1;i<=10;++i){
    const uint32_t old=h; turn.rotate(h,1);
    assert(((h-old)&65535u)==unsigned(i==10?196:20*i));
  }
  assert(h<65000); // wrapped
  turn.rotate(h,1); assert(turn.turnRate==196);
  for(int i=1;i<=10;++i){
    turn.rotate(h,0); assert(turn.turnRate==(i==10?0:196-20*i));
  }
  auto settled=h; turn.rotate(h,0); assert(h==settled);
  for(int i=0;i<10;++i)turn.rotate(h,-1);
  assert(turn.turnRate==-196);
  for(int i=0;i<20;++i)turn.rotate(h,1);
  assert(turn.turnRate==196);
  turn.touch(c,-1,-1,false,0); assert(turn.turnRate==0);
  CourseControl stock;RiftThrottle full;
  for(unsigned i=0;i<4096;++i){
    int x,y,u,v;
    const auto a=i*997;
    stock.delta(sine(a),sine(a+16384),24,x,y);
    full.delta(sine(a),sine(a+16384),24,u,v);
    assert(x==u && y==v);
  }
  std::vector<uint8_t> buf(110000);
  Arena arena(buf.data(),buf.size()); Worlds w(0,false);
  constexpr uint32_t seed=1464816204u;
  assert(w.init(arena,seed,1));
  w.carveRiftChasms(seed);
  assert(w.beginTravel());
  FrameContext frame{};frame.defer_projection=true;
  w.angle_=0;
  w.camera_x_=9*256+128;w.camera_y_=riftCenterCell(seed,9)*256+128;
  auto advance=[&](int ticks){while(ticks--)w.update(frame);};
  const int x=w.camera_x_;
  advance(6);assert(w.camera_x_>x);
  assert(w.travelTouch(160,50,true,30));assert(w.travelTouch(0,0,false,60));
  advance(25);const int stopped=w.camera_x_;assert(stopped>x);
  advance(60);assert(w.camera_x_==stopped);
  assert(w.travelTouch(160,165,true,400));assert(w.travelTouch(0,0,false,450));
  advance(24);assert(w.camera_x_>stopped);
  assert(w.travelTouch(160,130,true,600));
  assert(w.travelTouch(160,235,true,625));
  assert(w.travelTouch(0,0,false,650));
  advance(52);const int rev=w.camera_x_;advance(9);
  assert(w.camera_x_<rev && w.angle_==0 && w.course_.reverse);
  assert(w.travelTouch(160,120,true,700));
  assert(w.travelTouch(0,0,false,750));
  advance(24);
  const int cx=w.camera_x_, cy=w.camera_y_;
  assert(w.travelTouch(310,120,true,850));advance(6);
  assert(w.angle_==420 && w.camera_x_==cx && w.camera_y_==cy);
  assert(w.travelTouch(0,0,false,950));advance(10);
  const uint32_t finalAngle=w.angle_;
  assert(finalAngle==720 && w.camera_x_==cx && w.camera_y_==cy);
  advance(20);assert(w.angle_==finalAngle);
  // Run actual scene at 2x toward a blocking canyon bank.
  w.angle_=16384;
  assert(w.travelTouch(160,120,true,1100) && w.travelTouch(160,0,true,1160));
  assert(w.travelTouch(0,0,false,1210));
  const int bankStart=w.camera_y_;
  advance(150);const int bankStop=w.camera_y_;
  assert(w.throttle_.current==2*F && bankStop!=bankStart);
  assert(!w.blocksCamera(w.camera_x_,bankStop,88));
  const int ahead=(bankStop+48)&32767;
  assert(w.blocksCamera(w.camera_x_,ahead,88));advance(15);
  assert(w.camera_y_==bankStop);
  assert(w.travelTouch(160,120,true,1400) && w.travelTouch(0,0,false,1450));
  advance(48);assert(w.throttle_.current==0 && w.throttle_.resume==2*F);
  assert(w.travelTouch(160,120,true,1570) && w.travelTouch(0,0,false,1620));
  advance(48);assert(w.throttle_.current==2*F);
  printf("PASS: +200/0/-100 slider and +100 midpoint, 2x displacement, full-rate yaw ramp/release/reversal/wrap/cancel, stationary smooth turning and stable heading, 2x bank collision and tap-stop/resume. Also passed previous 4096 stock displacement comparisons and signed gesture regressions.\n");
}
