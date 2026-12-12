#pragma once
// Original lab implementation. Mathematical algorithms are described in
// Pineda, SIGGRAPH 1988 (edge functions); no external source was copied.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace tangents::cavern::mesh {
struct V {float x,y,z;};
struct Face {int cell[3],axis,side,u,v,du,dv;bool diagonal;};
inline V operator+(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline V operator*(V a,float b){return {a.x*b,a.y*b,a.z*b};}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
struct Polygon {V p[12]{};unsigned n=0;};
// Convex polygon clipping against dot(normal,p)+offset >= 0. A triangle
// clipped by a box has at most 9 vertices; 12 leaves a checked margin.
inline bool clip(Polygon& polygon,V normal,float offset){
 Polygon out;
 if(!polygon.n)return true;
 V a=polygon.p[polygon.n-1];float da=dot(normal,a)+offset;
 for(unsigned i=0;i<polygon.n;++i){
  const V b=polygon.p[i];const float db=dot(normal,b)+offset;
  if((da>=0)!=(db>=0)){
   if(out.n==12)return false;
   const float k=da/(da-db);out.p[out.n++]=a+(b-a)*k;
  }
  if(db>=0){if(out.n==12)return false;out.p[out.n++]=b;}
  a=b;da=db;
 }
 polygon=out;return true;
}
struct Screen {int32_t x,y;};
constexpr int Subpixel=16,HalfSubpixel=8;
inline int32_t edge(Screen a,Screen b,Screen p){
 return (b.x-a.x)*(p.y-a.y)-(b.y-a.y)*(p.x-a.x);
}
inline bool topLeft(Screen a,Screen b){
 const auto dx=b.x-a.x,dy=b.y-a.y;return dy<0||(dy==0&&dx>0);
}
inline bool insideEdge(int32_t e,bool owns){return e>0||(e==0&&owns);}
// Screen-space vertices are clipped before conversion, bounding all integer
// products to less than 2^27 at 320x240 and 4-bit subpixel precision.
inline Screen project(V p,float focal=220.f,float cx=160.f,float cy=120.f){
 return {int32_t(std::lround((cx+focal*p.x/p.z)*Subpixel)),
         int32_t(std::lround((cy-focal*p.y/p.z)*Subpixel))};
}
// Callback receives covered pixel centers. q is inverse forward depth, so
// larger positive q wins. Interpolation is supplied from the ORIGINAL plane,
// not from subpixel-rounded vertices (which would tilt merged surfaces).
template<class Hit>
inline void triangle(Screen a,Screen b,Screen c,unsigned first,unsigned last,
                     float q0,float qx,float qy,Hit&& hit,bool conservative=false){
 auto area=edge(a,b,c);if(!area&&!conservative)return;if(area<0){std::swap(b,c);area=-area;}
 const int pad=conservative?Subpixel:0;
 const int minX=std::max(0,(std::min({a.x,b.x,c.x})-HalfSubpixel-pad+Subpixel-1)/Subpixel);
 const int maxX=std::min(319,(std::max({a.x,b.x,c.x})-HalfSubpixel+pad)/Subpixel);
 const int minY=std::max(int(first),(std::min({a.y,b.y,c.y})-HalfSubpixel-pad+Subpixel-1)/Subpixel);
 const int maxY=std::min(int(last)-1,(std::max({a.y,b.y,c.y})-HalfSubpixel+pad)/Subpixel);
 if(minX>maxX||minY>maxY)return;
 const bool ownA=topLeft(b,c),ownB=topLeft(c,a),ownC=topLeft(a,b);
 const auto biasA=std::abs(c.x-b.x)+std::abs(c.y-b.y)+2,biasB=std::abs(a.x-c.x)+std::abs(a.y-c.y)+2,biasC=std::abs(b.x-a.x)+std::abs(b.y-a.y)+2;
 const int32_t eaX=-(c.y-b.y)*Subpixel,ebX=-(a.y-c.y)*Subpixel,ecX=-(b.y-a.y)*Subpixel;
 for(int y=minY;y<=maxY;++y){
  const Screen p{minX*Subpixel+HalfSubpixel,y*Subpixel+HalfSubpixel};
  int32_t ea=edge(b,c,p),eb=edge(c,a,p),ec=edge(a,b,p);
  float q=q0+float(minX)*qx+float(y)*qy;
  for(int x=minX;x<=maxX;++x){
   const bool nominal=insideEdge(ea,ownA)&&insideEdge(eb,ownB)&&insideEdge(ec,ownC);
   const bool near=ea<=biasA||eb<=biasB||ec<=biasC||!area;
   if(conservative?(!area||(ea>=-biasA&&eb>=-biasB&&ec>=-biasC)):nominal)
    hit(unsigned(x),unsigned(y),q,conservative&&near);
   ea+=eaX;eb+=ebX;ec+=ecX;q+=qx;
  }
 }
}
}
