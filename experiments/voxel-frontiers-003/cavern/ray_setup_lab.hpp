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
// Screen coordinates are mirror-antisymmetric in the native landscape.
// Positive-column products are exactly the sign-negated corresponding
// negative-column products for finite heading and round-to-nearest-even.
// Half a frame-local product table suffices; it never aliases image storage.
struct UProduct {float x,z;};
using UProducts=std::array<UProduct,160>;
inline void prepareUProducts(UProducts& table,float sh,float ch){
 for(unsigned x=0;x<table.size();++x)table[x]={ch*NativeU[x],sh*NativeU[x]};
}
inline UProduct readUProduct(const UProducts& table,unsigned x){
 if(x<160)return table[x];
 const auto p=table[319-x];return {-p.x,-p.z};
}
static_assert(sizeof(UProducts)==1280,"half-column cache layout");
}
