#pragma once
#include <algorithm>
#include <cmath>
namespace tangents::cavern::local_shape {
struct V {float x,y,z;};
inline V minus(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline float signedPlane(V p,int sx,int sz){
 return (sx>0?p.x:1-p.x)+(sz>0?p.z:1-p.z)-1;
}
inline bool triangle(V o,V d,V a,V b,V c,float& t){
 const V ab=minus(b,a),ac=minus(c,a),p=cross(d,ac),q=minus(o,a),r=cross(q,ab);
 const float drag=dot(ab,p);
 if(std::abs(drag)<1e-6f)return false;
 const float inv=1.f/drag,u=dot(q,p)*inv,v=dot(d,r)*inv;
 if(u<-.00002f||v<-.00002f||u+v>1.00002f)return false;
 t=dot(ac,r)*inv;return true;
}
// Process the only non-axis-aligned face. Remaining faces are handled by
// grid entry. The half-prism's diagonal quad has two actual triangles.
inline bool clip(V o,V d,int sx,int sz,unsigned mode,float& enter,float leave,bool& diagonal){
 const V entry{o.x+enter*d.x,o.y+enter*d.y,o.z+enter*d.z};
 const float v=signedPlane(entry,sx,sz), slope=sx*d.x+sz*d.z;
 diagonal=false;
 if(v<=.00002f)return true;
 if(slope>=-1e-6f)return false;
 float t;
 if(mode==2){
  const float x=sx>0?1.f:0.f,z=sz>0?1.f:0.f;
  const V a{x,0,1-z},b{1-x,0,z},c{x,1,1-z},q{1-x,1,z};
  if(!triangle(o,d,a,b,c,t)&&!triangle(o,d,b,q,c,t))return false;
 }else t=enter-v/slope;
 if(t<enter-.00002f||t>leave+.00002f)return false;
 enter=std::max(enter,std::min(t,leave));diagonal=true;return true;
}
inline bool meetsBox(float xmin,float xmax,float zmin,float zmax,int sx,int sz){
 return signedPlane({sx>0?xmin:xmax,0,sz>0?zmin:zmax},sx,sz)<=0;
}
}
