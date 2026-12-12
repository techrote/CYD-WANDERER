#pragma once
#include <array>
#include <cmath>
namespace tangents::cavern::raylab {
struct XZ { float dx,dz,tx,nx,tz,nz; };
inline void axis(float d,float low,float high,float& delta,float& next){
 if(std::abs(d)<1e-7f)delta=next=1e30f;
 else {delta=std::abs(1.f/d);next=(d>0?high:low)*delta;}
}
inline XZ horizontal(float sh,float ch,float forward,float u,float lx,float hx,float lz,float hz){
 XZ v{};v.dx=sh*forward+ch*u;v.dz=ch*forward-sh*u;
 axis(v.dx,lx,hx,v.tx,v.nx);axis(v.dz,lz,hz,v.tz,v.nz);return v;
}
constexpr std::array<float,320> makeNativeU(){
 std::array<float,320> a{};for(unsigned x=0;x<a.size();++x)a[x]=(x+.5f-160.f)/220.f;return a;
}
inline constexpr auto NativeU=makeNativeU();
}
