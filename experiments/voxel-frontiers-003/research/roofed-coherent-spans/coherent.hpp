#pragma once
#include "../../cavern/cavern.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
namespace roofspan {
using Vec=std::array<float,3>;
using tangents::cavern::Cavern;
struct Trace {
 uint8_t axes[96]{};
 Cavern::RayHit hit{};
 bool strict=false;
};
// Research oracle. Do not call from the shipping renderer. Endpoints with
// near ties deliberately cannot certify a span. Keep axis signs fixed and
// skip almost axis-aligned horizontal components for this experiment.
inline Trace endpoint(const Cavern& map,const Vec& origin,const Vec& ray){
 Trace out;
 constexpr double MinComponent=1e-5, MinTime=1e-4;
 const auto in=[](int val,int lim){return val>=0&&val<lim;};
 for(int a=0;a<3;++a)if(!std::isfinite(origin[a])||!std::isfinite(ray[a])||
    std::abs(ray[a])<MinComponent)return out;
 int cell[]={int(std::floor(origin[0])),int(std::floor(origin[1])),int(std::floor(origin[2]))};
 if(!in(cell[0],Cavern::SizeX)||!in(cell[1],Cavern::SizeY)||!in(cell[2],Cavern::SizeZ)||
    map.material(cell[0],cell[1],cell[2]))return out;
 int step[3];double next[3],delta[3];
 for(int a=0;a<3;++a){
  step[a]=ray[a]>0?1:-1;delta[a]=1./std::abs(double(ray[a]));
  next[a]=std::abs((double(cell[a])+(step[a]>0))-double(origin[a]))*delta[a];
 }
 for(unsigned i=0;i<96;++i){
  const unsigned a=next[0]<next[1]?(next[0]<next[2]?0:2):(next[1]<next[2]?1:2);
  const double time=next[a];
  if(time>=48.-MinTime)return out;
  // Cross-multiplied event order is affine across the row. Bound the
  // endpoint residual, not just the difference in their event times:
  // (Tb-Ta)*abs(da*db) stays above the same bound inside this block.
  for(unsigned b=0;b<3;++b) if(a!=b &&
      (next[b]-time)*std::abs(double(ray[a])*double(ray[b]))<=MinTime)return out;
  cell[a]+=step[a];next[a]+=delta[a];out.axes[i]=uint8_t(a);
  const auto m=map.material(cell[0],cell[1],cell[2]);
  if(m){
   out.hit={true,m,uint8_t(a),uint8_t(i+1),int8_t(cell[0]),int8_t(cell[1]),int8_t(cell[2]),float(time)};
   out.strict=true;return out;
  }
 }
 return out;
}
inline bool same(const Trace& a,const Trace& b,const Vec& da,const Vec& db){
 if(!a.strict||!b.strict||a.hit.steps!=b.hit.steps)return false;
 for(unsigned i=0;i<3;++i)if((da[i]>0)!=(db[i]>0))return false;
 return std::equal(a.axes,a.axes+a.hit.steps,b.axes);
}
inline std::array<unsigned,2> uvAxes(unsigned axis){
 return axis==0?std::array<unsigned,2>{2,1}:axis==1?std::array<unsigned,2>{0,2}:std::array<unsigned,2>{0,1};
}
struct UV{float u=0,v=0;};
inline UV hitUv(const Vec& p,const Vec& r,const Cavern::RayHit& h){
 const auto ab=uvAxes(h.axis);
 return {p[ab[0]]+r[ab[0]]*h.distance,p[ab[1]]+r[ab[1]]*h.distance};
}
struct Perspective {
 double iw0=0,iwStep=0,u0=0,uStep=0,v0=0,vStep=0;
 explicit Perspective(const Vec& p,const Vec& a,const Vec& b,const Cavern::RayHit& face,int interval){
  const int cell[]={face.x,face.y,face.z};
  const auto axis=face.axis;
  const double normalDelta=cell[axis]+(a[axis]<0)-double(p[axis]);
  const auto uv=uvAxes(axis);
  // Hit depth w is the ray parameter. 1/w = normal direction / plane offset.
  // u/w = originU / w + rayU. All three are affine along a camera scanline.
  const double x=a[axis]/normalDelta,y=b[axis]/normalDelta;
  const auto term=[&](unsigned i,float t,double iw){return double(p[i])*iw+t;};
  iw0=x;iwStep=(y-x)/interval;
  u0=term(uv[0],a[uv[0]],x);uStep=(term(uv[0],b[uv[0]],y)-u0)/interval;
  v0=term(uv[1],a[uv[1]],x);vStep=(term(uv[1],b[uv[1]],y)-v0)/interval;
 }
 double reciprocal(unsigned k)const{return 1./(iw0+k*iwStep);}
 UV sample(unsigned k,double w)const{return {float((u0+k*uStep)*w),float((v0+k*vStep)*w)};}
};
}
