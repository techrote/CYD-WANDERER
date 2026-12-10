#include "cave.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
namespace tangents::volumetric {
namespace {
constexpr float Pi=3.14159265358979323846f,Eye=2.3f,Radius=.18f,MaxSpeed=1.8f;
float wrap(float a){while(a>Pi)a-=2*Pi;while(a<-Pi)a+=2*Pi;return a;}
float towards(float value,float target,float delta){return value<target?std::min(value+delta,target):std::max(value-delta,target);}
float distance2(float x,float z,float a,float b){return (x-a)*(x-a)+(z-b)*(z-b);}
}
uint8_t Cave::material(int x,int y,int z)const{
 if(x<0||y<0||z<0||x>=SizeX||y>=SizeY||z>=SizeZ)return 1;
 const unsigned i=unsigned((y*SizeZ+z)*SizeX+x);
 return uint8_t((cells_[i/2]>>((i&1)*4))&15);
}
void Cave::set(int x,int y,int z,uint8_t value){
 if(x<0||y<0||z<0||x>=SizeX||y>=SizeY||z>=SizeZ)return;
 const unsigned i=unsigned((y*SizeZ+z)*SizeX+x),shift=(i&1)*4;
 cells_[i/2]=uint8_t((cells_[i/2]&~(15u<<shift))|((value&15u)<<shift));
}
void Cave::carve(int x0,int y0,int z0,int x1,int y1,int z1){
 for(int y=y0;y<=y1;++y)for(int z=z0;z<=z1;++z)for(int x=x0;x<=x1;++x)set(x,y,z,0);
}
void Cave::build(){
 std::memset(cells_,0x11,sizeof(cells_));
 for(int z=0;z<SizeZ;++z)for(int x=0;x<SizeX;++x)set(x,0,z,2);
 carve(1,1,1,5,3,6);             // entry hall, solid roof at y4
 carve(5,1,3,10,2,4);            // lower roof through a real narrow throat
 carve(10,1,2,17,5,8);           // tall mineral nave, roof at y6
 carve(14,1,8,16,3,14);          // actual right-angle connecting corridor
 carve(7,1,13,16,4,18);          // south gallery
 carve(2,1,9,8,3,16);            // western return chamber
 carve(2,1,5,3,2,10);            // low-roof return passage completes the loop
 for(int z=5;z<=6;++z)for(int x=10;x<=17;++x)set(x,4,z,4);
 // The slab has empty volume BELOW and ABOVE it; a heightfield cannot encode it.
 for(int y=1;y<=5;++y)set(12,y,4,3);
 set(15,1,5,(relays_&1)?6:5);set(15,2,5,(relays_&1)?6:5);
 set(10,1,15,(relays_&2)?6:5);set(10,2,15,(relays_&2)?6:5);
 set(3,0,3,7);
}
void Cave::reset(){
 ticks_=frameSteps_=0;collisions_=0;relays_=maxRaySteps_=0;complete_=collisionLast_=false;
 state_=Pose{};previous_=state_;build();
 constexpr unsigned colors[8][3]={{8,13,23},{109,145,163},{96,111,132},{183,113,77},{148,119,194},{249,182,76},{99,238,190},{137,205,170}};
 constexpr unsigned axisLight[4]={220,255,178,128};
 for(unsigned material=0;material<8;++material)for(unsigned axis=0;axis<4;++axis)for(unsigned fog=0;fog<8;++fog){
  const unsigned factor=axisLight[axis]*(256-fog*24)/256;
  palette_[material*32+axis*8+fog]=rgb565(colors[material][0]*factor/256,colors[material][1]*factor/256,colors[material][2]*factor/256);
 }
 prepare(1);
}
bool Cave::traversable(float x,float z)const{
 if(!std::isfinite(x)||!std::isfinite(z)||x<Radius||z<Radius||x>=SizeX-Radius||z>=SizeZ-Radius)return false;
 for(int ix:{-1,1})for(int iz:{-1,1}){
  const int cx=int(std::floor(x+ix*Radius)),cz=int(std::floor(z+iz*Radius));
  if(!material(cx,0,cz)||material(cx,1,cz)||material(cx,2,cz))return false;
 }
 return true;
}
void Cave::cancelInput(){state_.speed=0;previous_=state_;}
void Cave::inspect(){
 const float beacons[2][2]={{15.5f,5.5f},{10.5f,15.5f}};
 for(unsigned i=0;i<2;++i)if(!(relays_&(1u<<i))&&distance2(state_.x,state_.z,beacons[i][0],beacons[i][1])<1.35f*1.35f){
  relays_|=uint8_t(1u<<i);build();return;
 }
 if(relays_==3&&distance2(state_.x,state_.z,3.5f,3.5f)<1.35f*1.35f)complete_=true;
}
void Cave::tick(const Input& input){
 previous_=state_;++ticks_;
 if(input.pressed&Alternate){state_=Pose{};previous_=state_;}
 if(input.pressed&Action)inspect();
 const float turn=std::isfinite(input.x)?clamp(input.x,-1.f,1.f):0;
 const float drive=std::isfinite(input.y)?clamp(input.y,-1.f,1.f):0;
 const float look=std::isfinite(input.throttle)?clamp(input.throttle,-1.f,1.f):0;
 state_.heading=wrap(state_.heading+turn*1.8f*TickSeconds);
 state_.pitch=clamp(state_.pitch+look*.7f*TickSeconds,-.35f,.35f);
 const float goal=(input.held&Brake)?0:drive*MaxSpeed;
 state_.speed=towards(state_.speed,goal,6.f*TickSeconds);
 const float dx=std::sin(state_.heading)*state_.speed*TickSeconds*.5f;
 const float dz=std::cos(state_.heading)*state_.speed*TickSeconds*.5f;
 bool hit=false;
 for(unsigned step=0;step<2;++step){
  if(traversable(state_.x+dx,state_.z))state_.x+=dx;else if(dx!=0)hit=true;
  if(traversable(state_.x,state_.z+dz))state_.z+=dz;else if(dz!=0)hit=true;
 }
 if(hit){state_.speed=0;if(!collisionLast_&&collisions_!=std::numeric_limits<uint16_t>::max())++collisions_;}
 collisionLast_=hit;
}
Cave::RayHit Cave::ray(float x,float y,float z,float dx,float dy,float dz)const{
 RayHit hit;
 if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||!std::isfinite(dx)||!std::isfinite(dy)||!std::isfinite(dz)||
    x<0||y<0||z<0||x>=SizeX||y>=SizeY||z>=SizeZ||
    std::abs(dx)>100||std::abs(dy)>100||std::abs(dz)>100||
    std::abs(dx)+std::abs(dy)+std::abs(dz)<1e-7f)return hit;
 int cell[3]={int(std::floor(x)),int(std::floor(y)),int(std::floor(z))};
 const float origin[3]={x,y,z},direction[3]={dx,dy,dz};float next[3],delta[3];int step[3];
 for(unsigned a=0;a<3;++a){
  step[a]=direction[a]>=0?1:-1;
  if(std::abs(direction[a])<1e-7f){delta[a]=next[a]=1e30f;continue;}
  delta[a]=std::abs(1.f/direction[a]);
  next[a]=(direction[a]>0?float(cell[a]+1)-origin[a]:origin[a]-float(cell[a]))*delta[a];
 }
 if(material(cell[0],cell[1],cell[2])){hit.hit=true;hit.material=material(cell[0],cell[1],cell[2]);hit.x=int8_t(cell[0]);hit.y=int8_t(cell[1]);hit.z=int8_t(cell[2]);return hit;}
 for(unsigned count=0;count<64;++count){
  const unsigned axis=next[0]<next[1]?(next[0]<next[2]?0:2):(next[1]<next[2]?1:2);
  const float distance=next[axis];if(distance>32)break;
  cell[axis]+=step[axis];next[axis]+=delta[axis];
  hit.steps=uint8_t(count+1);
  const uint8_t value=material(cell[0],cell[1],cell[2]);
  if(value){hit.hit=true;hit.material=value;hit.axis=uint8_t(axis);hit.x=int8_t(cell[0]);hit.y=int8_t(cell[1]);hit.z=int8_t(cell[2]);hit.distance=distance;return hit;}
 }
 return hit;
}
uint8_t Cave::rayColor(const RayHit& hit,float x,float y,float z,float dx,float dy,float dz)const{
 if(!hit.hit)return 0;
 const float p[3]={x+dx*hit.distance,y+dy*hit.distance,z+dz*hit.distance};
 bool edge=false;
 for(unsigned a=0;a<3;++a)if(a!=hit.axis){const float fraction=p[a]-std::floor(p[a]);edge=edge||fraction<.025f||fraction>.975f;}
 const unsigned axis=edge?3:hit.axis;
 const unsigned fog=unsigned(clamp(int(hit.distance/2.5f),0,7));
 return uint8_t(std::min<unsigned>(7,hit.material)*32+axis*8+fog);
}
void Cave::prepare(float alpha){
 alpha=std::isfinite(alpha)?clamp(alpha,0.f,1.f):0;
 const float x=previous_.x+(state_.x-previous_.x)*alpha,z=previous_.z+(state_.z-previous_.z)*alpha;
 const float heading=previous_.heading+wrap(state_.heading-previous_.heading)*alpha;
 const float pitch=previous_.pitch+(state_.pitch-previous_.pitch)*alpha;
 const float sh=std::sin(heading),ch=std::cos(heading),sp=std::sin(pitch),cp=std::cos(pitch);
 frameSteps_=0;maxRaySteps_=0;
 for(int py=0;py<RenderHeight;++py)for(int px=0;px<RenderWidth;++px){
  const float u=(px+.5f-RenderWidth*.5f)/110.f,v=(RenderHeight*.5f-py-.5f)/110.f;
  // Actual pitched camera rays, including roof/floor intersections. No moved
  // decorative horizon and no assumption of one height per horizontal cell.
  const float forward=cp-v*sp,dy=sp+v*cp;
  const float dx=sh*forward+ch*u,dz=ch*forward-sh*u;
  const auto hit=ray(x,Eye,z,dx,dy,dz);
  frameSteps_+=hit.steps;maxRaySteps_=std::max(maxRaySteps_,hit.steps);
  image_[py*RenderWidth+px]=rayColor(hit,x,Eye,z,dx,dy,dz);
 }
}
void Cave::renderRow(int y,int x,int count,uint16_t* out)const{
 if(!out||count<=0||x<0||y<0||y>=Height||x>=Width||count>Width-x)return;
 for(int i=0;i<count;++i)out[i]=palette_[image_[(y/2)*RenderWidth+(x+i)/2]];
}
Status Cave::status()const{
 Status s;s.title="Voxel Interior Research";s.seed=0;s.ticks=ticks_;s.total=2;s.collected=(relays_&1)+((relays_>>1)&1);
 s.collisions=collisions_;s.complete=complete_;s.grounded=true;s.x=state_.x;s.y=Eye;s.z=state_.z;s.heading=state_.heading;s.pitch=state_.pitch;s.speed=state_.speed;
 s.objective=complete_?"Roofed gallery explored - free exploration":relays_==3?"Return to the green camp tile and inspect":"Inspect two amber beacons and return to camp";
 return s;
}
uint32_t Cave::stateHash()const{
 uint32_t h=2166136261u;const auto mix=[&](const void* p,size_t n){const auto* b=static_cast<const uint8_t*>(p);for(size_t i=0;i<n;++i){h^=b[i];h*=16777619u;}};
 mix(&state_.x,sizeof(state_.x));mix(&state_.z,sizeof(state_.z));mix(&state_.heading,sizeof(state_.heading));mix(&state_.pitch,sizeof(state_.pitch));mix(&state_.speed,sizeof(state_.speed));mix(&relays_,sizeof(relays_));mix(&complete_,sizeof(complete_));mix(&ticks_,sizeof(ticks_));return h;
}
}
