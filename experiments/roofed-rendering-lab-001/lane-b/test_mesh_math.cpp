#include "cavern/mesh_raster.hpp"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <random>
using namespace tangents::cavern::mesh;
static uint64_t checks=0;
static void require(bool ok,const char* why){++checks;if(!ok){std::cerr<<"FAIL "<<why<<'\n';std::exit(1);}}
static double signedArea(double ax,double ay,double bx,double by,double px,double py){return (bx-ax)*(py-ay)-(by-ay)*(px-ax);}
int main(){
 std::array<uint8_t,320*240> count{};
 // A true full native rectangle with a diagonal, with both windings and
 // every quarter-pixel translation. Every covered pixel is owned exactly once.
 for(int winding=0;winding<2;++winding)for(int offset=-16;offset<=16;offset+=4){
  count.fill(0);Screen a{offset,offset},b{5120+offset,offset},c{5120+offset,3840+offset},d{offset,3840+offset};
  auto hit=[&](unsigned x,unsigned y,float,bool){++count[y*320+x];};
  if(winding){triangle(c,b,a,0,240,1,0,0,hit);triangle(d,c,a,0,240,1,0,0,hit);}
  else {triangle(a,b,c,0,240,1,0,0,hit);triangle(a,c,d,0,240,1,0,0,hit);}
  for(unsigned y=0;y<240;++y)for(unsigned x=0;x<320;++x){const int px=int(x)*16+8,py=int(y)*16+8;const bool in=px>=offset&&px<5120+offset&&py>=offset&&py<3840+offset;require(count[y*320+x]==unsigned(in),"shared edge ownership");}
 }
 // Adjacent quads sharing a T-junction: regular grid, exact subpixel vertices.
 count.fill(0);auto hit=[&](unsigned x,unsigned y,float,bool){++count[y*320+x];};
 for(unsigned ty=0;ty<240;ty+=8)for(unsigned tx=0;tx<320;tx+=8){const Screen a{int(tx)*16,int(ty)*16},b{int(tx+8)*16,int(ty)*16},c{int(tx+8)*16,int(ty+8)*16},d{int(tx)*16,int(ty+8)*16};triangle(a,b,c,0,240,1,0,0,hit);triangle(a,c,d,0,240,1,0,0,hit);}
 for(auto v:count)require(v==1,"adjacent tile ownership");
 // Near plane cuts a quad into a finite polygon; projection is never applied
 // to z<=0. The intersection at z=.25 remains inside its original edges.
 Polygon p;p.n=4;p.p[0]={-1,-1,-1};p.p[1]={1,-1,1};p.p[2]={1,1,1};p.p[3]={-1,1,-1};
 require(clip(p,{0,0,1},-.25f),"near clip overflow");require(p.n==4,"near clip vertex count");
 for(unsigned i=0;i<p.n;++i){require(p.p[i].z>=.25f&&std::isfinite(p.p[i].z),"near clip positivity");require(std::abs(p.p[i].x-p.p[i].z)<1e-6f,"clip left original plane");}
 // Fully behind and exactly coplanar examples.
 Polygon gone=p;require(clip(gone,{0,0,-1},-.5f)&&gone.n==0,"behind plane must disappear");
 Polygon flat;flat.n=3;flat.p[0]={0,0,.25};flat.p[1]={1,0,.25};flat.p[2]={0,1,.25};require(clip(flat,{0,0,1},-.25f)&&flat.n==3,"closed near plane");
 // Random continuous triangles, including thin/collapsed subpixel cases.
 // The conservative integer broad phase must contain every exact pixel
 // center of the original triangle. It may include extra pixels; the backend
 // validates those against the original world face before depth ownership.
 std::mt19937 random(0x43594431u);std::uniform_real_distribution<double> rx(0,320),ry(0,240);
 uint64_t exactPixels=0,candidates=0;unsigned triangles=0;
 for(unsigned trial=0;trial<1500;++trial){
  double x[3],y[3];for(unsigned i=0;i<3;++i){x[i]=rx(random);y[i]=ry(random);}
  if(trial%3==0){x[2]=(x[0]+x[1])*.5+.00001;y[2]=(y[0]+y[1])*.5-.00001;}
  double area=signedArea(x[0],y[0],x[1],y[1],x[2],y[2]);if(area<0){std::swap(x[1],x[2]);std::swap(y[1],y[2]);area=-area;}
  Screen q[3];for(unsigned i=0;i<3;++i)q[i]={int32_t(std::lround(x[i]*16)),int32_t(std::lround(y[i]*16))};count.fill(0);
  triangle(q[0],q[1],q[2],0,240,1,0,0,[&](unsigned xx,unsigned yy,float,bool){count[yy*320+xx]=1;++candidates;},true);
  for(unsigned yy=0;yy<240;++yy)for(unsigned xx=0;xx<320;++xx){const double px=xx+.5,py=yy+.5;const bool inside=area>0&&signedArea(x[0],y[0],x[1],y[1],px,py)>=0&&signedArea(x[1],y[1],x[2],y[2],px,py)>=0&&signedArea(x[2],y[2],x[0],y[0],px,py)>=0;if(inside){++exactPixels;require(count[yy*320+xx],"conservative quantization missed original coverage");}}
  ++triangles;
 }
 std::cout<<"{\"checks\":"<<checks<<",\"random_triangles\":"<<triangles<<",\"original_covered_pixels\":"<<exactPixels<<",\"broad_phase_candidates\":"<<candidates<<",\"failures\":0}\n";
}
