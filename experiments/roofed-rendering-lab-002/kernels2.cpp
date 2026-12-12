// Independent operation-level adversaries. This is not a performance test.
#include "../roofed-rendering-lab-001/shared/workloads.hpp"
#include "cavern/ray_traversal_lab.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <iostream>
using namespace rooflab;
using namespace tangents::cavern::raylab;
static uint32_t rng=0x73e58129u;
static uint32_t random32(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static float unit(){return float(random32()>>8)*(1.f/16777216.f);}
static uint32_t bits(float f){uint32_t u;std::memcpy(&u,&f,4);return u;}
static unsigned scalar(float& n,float d,float stop){unsigned count=0;while(n<stop){n+=d;++count;}return count;}
int main(){try{
 uint64_t group=0,shared=0,fastShared=0,binade=0,binadeTies=0,mixed=0,bitEvents=0,integerEvents=0,material=0,shade=0;
 for(unsigned i=0;i<1000000;++i){
  const float delta=.001f+unit()*1024.f;
  float initial=unit()*delta;
  if(i%47==0)initial=0.f;
  if(i%101==0)initial=1e30f;
  float target=initial;
  for(unsigned k=0;k<i%145;++k)target+=delta;
  const float stop=i%3==0?target:i%3==1?std::nextafter(target,0.f):std::nextafter(target,std::numeric_limits<float>::infinity());
  // A saturated sentinel or a delta too small to change a huge float
  // must never be asked to advance past itself (outside renderer range).
  if(initial>128.f&&initial+delta==initial)continue;
  float a=initial,b=initial,c=initial,d=initial,e=initial;float events[13];events[0]=initial;
  for(unsigned k=1;k<13;++k)events[k]=events[k-1]+delta;
  const auto expected=scalar(a,delta,stop),got=groupedAdvance(b,delta,stop);
  require(expected==got&&bits(a)==bits(b),"grouped recurrence mismatch");++group;
  const auto fromRow=sharedAdvance(events,c,delta,stop);
  require(expected==fromRow&&bits(a)==bits(c),"shared recurrence mismatch");++shared;
  const auto fast=fastSharedAdvance(events,d,delta,stop);
  require(expected==fast&&bits(a)==bits(d),"fast shared recurrence mismatch");++fastShared;
  const auto jumped=binadeAdvance(e,delta,stop);
  require(expected==jumped&&bits(a)==bits(e),"binade recurrence mismatch");++binade;
  float x=unit()*128.f,y=unit()*128.f,z=unit()*128.f;
  if(i%4==0)y=std::nextafter(x,0.f);
  if(i%5==0)z=x;
  if(i%7==0)x=1e30f;
  if(i%11==0)y=-0.f;
  if(i%13==0)z=0.f;
  MixedTimes m;m.begin(x,y,z);
  require(m.axis(x,y,z)==floatAxis(x,y,z),"mixed order mismatch");++mixed;
  const unsigned axis=floatAxis(x,y,z);
  if(axis==0)x+=delta;else if(axis==1)y+=delta;else z+=delta;
  m.refresh(axis,axis==0?x:axis==1?y:z);
  require(m.axis(x,y,z)==floatAxis(x,y,z),"mixed refresh mismatch");++mixed;
 }
 // Construct exact half-ULP ties at both even and odd mantissas, including
 // near-binade boundaries. Steps are positive (at least one ULP) so every
 // scalar oracle terminates.
 for(int exp=-20;exp<=20;++exp)for(unsigned mant:{0u,1u,2u,3u,0x7ffff0u,0x7ffff1u,0x7ffffeu,0x7fffffu})
 for(unsigned whole=1;whole<=31;++whole){
  const float first=fromBits((unsigned(exp+127)<<23)|mant);
  const float delta=std::ldexp(float(whole*2+1),exp-24);
  float target=first;
  for(unsigned i=0;i<97;++i)target+=delta;
  for(float stop:{target,std::nextafter(target,0.f),std::nextafter(target,std::numeric_limits<float>::infinity())}){
   float a=first,b=first;
   require(scalar(a,delta,stop)==binadeAdvance(b,delta,stop)&&bits(a)==bits(b),"binade half-ULP tie mismatch");++binadeTies;
  }
 }
 // Exercise long, independently rounded event schedules including exact
 // ties, signed zero, sentinel and near-binade transitions.
 for(unsigned i=0;i<200000;++i){
  float t[3]={unit()*128.f,unit()*128.f,unit()*128.f};
  float d[3]={.001f+unit()*32.f,.001f+unit()*32.f,.001f+unit()*32.f};
  if(i%3==0)t[1]=t[0];
  if(i%5==0)t[2]=1e30f,d[2]=1e30f;
  if(i%7==0)t[0]=-0.f;
  if(i%11==0)t[1]=0.f;
  if(i%13==0){const int e=int(i%41)-20;t[0]=fromBits((unsigned(e+127)<<23)|unsigned(i%2));d[0]=std::ldexp(float(2*(1+i%31)+1),e-24);}
  BitTimes bt;bt.begin(t[0],t[1],t[2],d[0],d[1],d[2]);
  ExactEventTimes et;et.begin(t[0],t[1],t[2],d[0],d[1],d[2]);
  for(unsigned step=0;step<224;++step){
   const unsigned a=floatAxis(t[0],t[1],t[2]);
   require(bt.axis()==a&&et.axis()==a,"integer event order mismatch");
   for(unsigned k=0;k<3;++k)require(bits(t[k])==bt.next[k]&&bits(t[k])==et.next[k],"integer event depth mismatch");
   require(bt.exceeds(bt.next[a],bt.encode(128.f))==(t[a]>128.f)&&et.exceeds(et.next[a],et.encode(128.f))==(t[a]>128.f),"integer event range mismatch");
   require(bits(bt.leave(128.f))==bits(std::min({t[0],t[1],t[2],128.f}))&&bits(et.leave(128.f))==bits(std::min({t[0],t[1],t[2],128.f})),"integer shape leave mismatch");
   bt.advance(a);et.advance(a);t[a]+=d[a];++bitEvents;++integerEvents;
  }
 }
 require(FixedTimes<16>::encode(1e30f)==FixedTimes<16>::Max,"Q16 sentinel");
 require(FixedTimes<20>::encode(1e30f)==FixedTimes<20>::Max,"Q20 sentinel");
 FixedTimes<20> ft;ft.begin(1e30f,1e30f,1e30f,1e30f,1e30f,1e30f);ft.advance(2);
 require(ft.next[2]==FixedTimes<20>::Max,"saturating add");
 Cavern c;c.reset();
 if constexpr(Cavern::LongForest){
  for(unsigned trait=0;trait<256;++trait)for(int y=0;y<Cavern::SizeY;++y)for(unsigned present=0;present<2;++present){
   c.cells_[0]=uint8_t(trait);c.occupied_[0]=present?uint16_t(1u<<y):0;
   const unsigned expected=!present?0:!y?trait&7:(trait&64)&&y>=2&&y<=4?5:y<=3?(trait>>3)&7:(trait&128)&&y<=7?3:7;
   require(c.columnMaterial(0,y)==expected,"column decode mismatch");++material;
  }
 }
 // Cached and uncached corner fields are mathematically identical; the
 // uncached generic shade path is an independent reference for the
 // specialised cached surface32 route (no lamp/accent features).
 for(unsigned i=0;i<1000000;++i){
  Cavern::RayHit h;h.hit=true;h.steps=1;h.material=uint8_t(1+i%7);h.axis=uint8_t((i/7)%3);
  h.x=Cavern::RayCell(int(random32()%Cavern::SizeX));h.y=Cavern::RayCell(int(random32()%Cavern::SizeY));h.z=Cavern::RayCell(int(random32()%Cavern::SizeZ));
  h.diagonal=(i&1)!=0;h.triangulated=(i&2)!=0;
  h.distance=i%11==0?21.5f:unit()*128.f;
  const float dx=unit()*2-1,dy=unit()*2-1,dz=unit()*2-1;
  const float x=float(h.x)+unit()-dx*h.distance,y=float(h.y)+unit()-dy*h.distance,z=float(h.z)+unit()-dz*h.distance;
  const auto a=c.shadeSurfaceVertexLit(h,x,y,z,dx,dy,dz,true,Cavern::SurfaceReworked);
  const auto b=c.shadeSurfaceVertexLit(h,x,y,z,dx,dy,dz,false,Cavern::SurfaceReworked);
  require(a==b,"specialised shade mismatch");++shade;
 }
 std::cout<<"{\"grouped_recurrence\":"<<group<<",\"shared_recurrence\":"<<shared<<",\"fast_shared_recurrence\":"<<fastShared<<",\"binade_recurrence\":"<<binade<<",\"binade_half_ulp_ties\":"<<binadeTies<<",\"bit_events\":"<<bitEvents<<",\"integer_events\":"<<integerEvents<<",\"mixed_order\":"<<mixed<<",\"material_decode\":"<<material<<",\"shade\":"<<shade<<",\"mismatches\":0,\"host_only\":true}\n";
 return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
