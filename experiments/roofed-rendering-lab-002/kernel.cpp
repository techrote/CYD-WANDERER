#include "ray_setup_lab.hpp"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <random>
using namespace tangents::cavern::raylab;
static uint32_t bits(float f){uint32_t u;std::memcpy(&u,&f,4);return u;}
static bool same(const XZ&a,const XZ&b){return bits(a.dx)==bits(b.dx)&&bits(a.dz)==bits(b.dz)&&bits(a.tx)==bits(b.tx)&&bits(a.nx)==bits(b.nx)&&bits(a.tz)==bits(b.tz)&&bits(a.nz)==bits(b.nz);}
static XZ original(float sh,float ch,float sp,float cp,int x,int y,float lx,float hx,float lz,float hz){
 const float v=(120.f-y-.5f)/220.f,forward=cp-v*sp,u=(x+.5f-160.f)/220.f;
 const float dx=sh*forward+ch*u,dz=ch*forward-sh*u;
 XZ s{dx,dz,0,0,0,0};
 if(std::abs(dx)<1e-7f)s.tx=s.nx=1e30f;else{s.tx=std::abs(1.f/dx);s.nx=(dx>0?hx:lx)*s.tx;}
 if(std::abs(dz)<1e-7f)s.tz=s.nz=1e30f;else{s.tz=std::abs(1.f/dz);s.nz=(dz>0?hz:lz)*s.tz;}
 return s;
}
int main(){
 uint64_t zero=0,table=0,zeroFail=0,tableFail=0,shortcutFail=0,shortcutTotal=0,approxFail=0,approxTotal=0;unsigned maxulp=0;
 std::mt19937 rng(20261212);std::uniform_real_distribution<float> pos(0.f,1.f),angle(-3.1415927f,3.1415927f),dir(-1.6f,1.6f);
 for(int h=0;h<128;++h){float yaw=h<32?float(h)*3.1415927f/16.f:angle(rng),sh=std::sin(yaw),ch=std::cos(yaw);float lx=h%4==0?0:pos(rng),lz=h%5==0?0:pos(rng),hx=1-lx,hz=1-lz;
  for(float pitch:{-0.f,0.f,-.6f,.6f,.00000001f,-.00000001f,.2f}){float sp=std::sin(pitch),cp=std::cos(pitch);
   XZ cached[320];for(int x=0;x<320;++x)cached[x]=horizontal(sh,ch,1.f,(x+.5f-160.f)/220.f,lx,hx,lz,hz);
   for(int y=0;y<240;++y)for(int x=0;x<320;++x){const auto ref=original(sh,ch,sp,cp,x,y,lx,hx,lz,hz);float v=(120.f-y-.5f)/220.f;auto lut=horizontal(sh,ch,cp-v*sp,NativeU[x],lx,hx,lz,hz);++table;tableFail+=!same(ref,lut);if(sp==0.f){++zero;zeroFail+=!same(ref,cached[x]);}}
  }
 }
 for(unsigned i=0;i<1000000;++i){float d=dir(rng);if(std::abs(d)<1e-7f)continue;float delta=std::abs(1.f/d),first=pos(rng)*delta;unsigned n=rng()%144;float repeated=first;for(unsigned j=0;j<n;++j)repeated+=delta;float shortcut=first+float(n)*delta;++shortcutTotal;shortcutFail+=bits(repeated)!=bits(shortcut);
 // Deliberately approximate reciprocal: 12-bit mantissa seed + one binary32 Newton step.
 uint32_t seed=bits(delta)&0xfffff800u;float a;std::memcpy(&a,&seed,4);a=a*(2.f-std::abs(d)*a);++approxTotal;approxFail+=bits(a)!=bits(delta);maxulp=std::max(maxulp,bits(a)>bits(delta)?bits(a)-bits(delta):bits(delta)-bits(a));
 }
 std::cout<<"{\"zero_pitch_setup\":"<<zero<<",\"zero_pitch_mismatches\":"<<zeroFail<<",\"native_table_setup\":"<<table<<",\"native_table_mismatches\":"<<tableFail<<",\"repeated_add_trials\":"<<shortcutTotal<<",\"multiply_shortcut_mismatches\":"<<shortcutFail<<",\"approx_reciprocal_trials\":"<<approxTotal<<",\"approx_reciprocal_mismatches\":"<<approxFail<<",\"approx_max_ulp\":"<<maxulp<<"}\n";
 return zeroFail||tableFail?1:0;
}
