#include "field_rows.hpp"
#include "cavern.hpp"
#include <new>
#include "local_shape.hpp"
#include "../common/progress.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <limits>
#if defined(CAVERN_LAB_HOST_TRACE)
#if defined(__XTENSA__)
#error Host-only offline material trace is forbidden in firmware
#endif
namespace tangents::cavern::raylab {void traceMaterial(unsigned index,int y);}
#endif
namespace tangents::cavern {
namespace {
constexpr float Pi=3.14159265358979323846f,Eye=1.35f,Radius=.22f,Body=1.65f;
constexpr float Ladders[3][2]={{8.5f,7.5f},{25.5f,11.5f},{25.5f,23.5f}};
constexpr float Sites[3][3]={{27.5f,5,8.5f},{21.5f,1,12.5f},{27.5f,1,25.5f}};
constexpr float Archives[2][3]={{4.5f,1,25.5f},{22.5f,5,25.5f}};
constexpr float Checkpoints[4][3]={{4.5f,1,4.5f},{26.5f,5,8.5f},{21.5f,1,11.5f},{27.5f,1,24.5f}};
float wrap(float a){while(a>Pi)a-=2*Pi;while(a<-Pi)a+=2*Pi;return a;}
float approach(float a,float b,float d){return a<b?std::min(a+d,b):std::max(a-d,b);}
float dist2(float x,float z,float a,float b){return (x-a)*(x-a)+(z-b)*(z-b);}
float sane(float x){return std::isfinite(x)?clamp(x,-1.f,1.f):0;}
}
#if defined(CAVERN_LAB_MATERIAL_LUT)
namespace {
constexpr uint8_t decodeColumnTrait(uint8_t trait,int y){
 if(!y)return trait&7;
 if((trait&64)&&y>=2&&y<=4)return 5;
 if(y<=3)return (trait>>3)&7;
 return (trait&128)&&y<=7?3:7;
}
constexpr auto makeColumnTraitTable(){
 std::array<uint8_t,Cavern::SizeY*256> table{};
 for(int y=0;y<Cavern::SizeY;++y)for(unsigned trait=0;trait<256;++trait)
  table[unsigned(y)*256+trait]=decodeColumnTrait(uint8_t(trait),y);
 return table;
}
alignas(4) constexpr auto ColumnTraitTable=makeColumnTraitTable();
}
#endif
uint8_t Cavern::columnMaterial(unsigned column,int y)const{
 if(!(occupied_[column]&(1u<<y)))return 0;
 const uint8_t trait=cells_[column];
#if defined(CAVERN_LAB_MATERIAL_LUT)
 if(unsigned(y)<SizeY)return ColumnTraitTable[unsigned(y)*256+trait];
#endif
 if(!y)return trait&7;
 if((trait&64)&&y>=2&&y<=4)return 5;
 if(y<=3)return (trait>>3)&7;
 return (trait&128)&&y<=7?3:7;
}
uint8_t Cavern::material(int x,int y,int z)const {
 if(x<0||y<0||z<0||x>=SizeX||y>=SizeY||z>=SizeZ)return 1;
 if constexpr(LongForest)return columnMaterial(unsigned(z*SizeX+x),y);
 const unsigned i=unsigned((y*SizeZ+z)*SizeX+x);return uint8_t((cells_[i/2]>>((i&1)*4))&15);
}
void Cavern::set(int x,int y,int z,uint8_t value){
 if(x<0||y<0||z<0||x>=SizeX||y>=SizeY||z>=SizeZ)return;
 if constexpr(LongForest){
  const unsigned c=unsigned(z*SizeX+x);
  if(!value){occupied_[c]&=uint16_t(~(1u<<y));return;}
  occupied_[c]|=uint16_t(1u<<y);
  if(y==0)cells_[c]=uint8_t((cells_[c]&~7u)|(value&7u));
  if(y<=3&&y>0){
   if(value==5)cells_[c]=uint8_t(cells_[c]|64u);
   else cells_[c]=uint8_t((cells_[c]&~56u)|((value&7u)<<3));
  }
  if((y==4||y==5)&&value==3)cells_[c]=uint8_t(cells_[c]|128u);
  return;
 }
 const unsigned i=unsigned((y*SizeZ+z)*SizeX+x),shift=(i&1)*4;
 cells_[i/2]=uint8_t((cells_[i/2]&~(15u<<shift))|((value&15u)<<shift));
#if defined(CAVERN_ATLAS_FAST)
 byteCells_[i]=value&15u;
#endif
}
void Cavern::carve(int x0,int y0,int z0,int x1,int y1,int z1){
 for(int y=y0;y<=y1;++y)for(int z=z0;z<=z1;++z)for(int x=x0;x<=x1;++x)set(x,y,z,0);
}
unsigned Cavern::rangePreset(unsigned index){
 constexpr unsigned distance[]={48,32,24,18,12,64,96,128};
 return index<RangeCount?distance[index]:0;
}
void Cavern::drawDistance(unsigned value){
 for(unsigned i=0;i<RangeCount;++i)if(rangePreset(i)==value){drawDistance_=uint8_t(value);return;}
}
bool Cavern::geometryMode(unsigned value){
 if(!ShapeLab||value>(CrystalRun?3u:2u))return false;
 const auto old=geometryMode_;geometryMode_=uint8_t(value);
 if(!traversable(state_.x,state_.feet,state_.z)){geometryMode_=old;return false;}
 return true;
}
bool Cavern::shapedCell(int x,int y,int z,uint8_t m)const{
 return ShapeLab&&m==3&&y>=1&&y<=7&&(CrystalRun||
   ((x>=52&&x<=59&&(z==14||z==18))||(x>=62&&((x*17+z*11)&3)==0)));
}
namespace {
int shapeX(int x){return (x&1)?-1:1;}
int shapeZ(int z){return ((z>>2)&1)?1:-1;}
// The Crystal Run specialization otherwise trips Xtensa GCC 8.4 postreload
// while spilling the four clamp operands. Isolate the infrequent shaped-cell test.
[[gnu::noinline]] bool crystalBody(float x,float z,float radius,int cx,int cz){
 return local_shape::meetsBox(clamp(x-radius-cx,0.f,1.f),clamp(x+radius-cx,0.f,1.f),
   clamp(z-radius-cz,0.f,1.f),clamp(z+radius-cz,0.f,1.f),shapeX(cx),shapeZ(cz));
}
}
bool Cavern::shapedRay(RayHit& h,const int* c,uint8_t m,float x,float y,float z,float dx,float dy,float dz,float entry,float leave,unsigned mode,unsigned& checks)const{
 if(!m)return false;
 if constexpr(ShapeLab)if(mode&&shapedCell(c[0],c[1],c[2],m)){
  ++checks;bool diagonal;
  const unsigned kernel=mode==3?1u+unsigned((c[0]^c[2])&1):mode;
  if(!local_shape::clip({x-c[0],y-c[1],z-c[2]},{dx,dy,dz},shapeX(c[0]),shapeZ(c[2]),kernel,entry,leave,diagonal))return false;
  if(diagonal)h.axis=std::abs(dx)>=std::abs(dz)?0:2;
  h.diagonal=diagonal;h.triangulated=diagonal&&kernel==2;
 }
 h.hit=true;h.material=m;h.x=RayCell(c[0]);h.y=RayCell(c[1]);h.z=RayCell(c[2]);h.distance=entry;
 return true;
}
bool Cavern::forestView(unsigned id){
 if(!NightForest)return false;
 if constexpr(CrystalRun){
  static constexpr Pose shots[]={{4.5f,14.5f,1,Pi*.5f,.12f,0},{44.5f,5.5f,1,Pi*.5f,.07f,0},
   {64.5f,14.5f,1,Pi*.5f,.22f,0},{80.5f,22.5f,1,Pi*.5f,.10f,0},
   {106.5f,14.5f,1,Pi*.5f,.12f,0},{130.5f,14.5f,1,-Pi*.5f,.10f,0},
   {62.5f,14.5f,1,Pi*.41f,.14f,0}};
  if(id>=sizeof(shots)/sizeof(*shots))return false;
  const auto next=shots[id];if(!traversable(next.x,next.feet,next.z))return false;
  state_=previous_=next;climbDirection_=0;ladder_=-1;collisionLast_=false;return true;
 }
 // Start along the old tram cut, inside thick trunks, or at the clearing.
 static constexpr Pose views[]={{3.5f,16.5f,1,Pi*.5f,.03f,0},
  {11.5f,16.5f,1,0,.10f,0},{24.5f,16.5f,1,Pi*.5f,.18f,0},
  {4.5f,4.5f,1,Pi*.25f,.06f,0},{LongForest?52.5f:15.5f,16.5f,1,Pi*.5f,.03f,0},{84.5f,14.5f,1,Pi,-.06f,0},{55.5f,15.7f,1,-Pi*.72f,.04f,0}};
 if(id>=(ShapeLab?7u:LongForest?6u:4u))return false;
 const auto next=views[id];if(!traversable(next.x,next.feet,next.z))return false;
 state_=previous_=next;climbDirection_=0;ladder_=-1;collisionLast_=false;return true;
}
void Cavern::build(){
 cornerOcclusionDirty_=true;
 if constexpr(CrystalRun){
  std::memset(cells_,0,sizeof(cells_));std::memset(occupied_,0,sizeof(occupied_));
  const auto noise=[](unsigned x,unsigned z)->unsigned{unsigned n=x*0x9e3779b1u^z*0x85ebca77u;n^=n>>13;n*=0xc2b2ae35u;return n^(n>>16);};
  const auto ell=[](int x,int z,int a,int b,int rx,int rz)->bool{
    const int dx=x-a,dz=z-b;return dx*dx*rz*rz+dz*dz*rx*rx<=rx*rx*rz*rz;
  };
  // Centre track is at least seven cells wide. Each branch has a continuous
  // floor and positively overlaps the main passage at both ends.
  const auto bend=[](int x,int low,int high)->int{
    return std::min(8,std::max(0,std::min(x-low,high-x)));
  };
  const auto open=[&](int x,int z)->bool{
    if(x<1||x>=SizeX-2||z<1||z>=SizeZ-1)return false;
    const int main=14+(x/17%3==1?1:0);
    return std::abs(z-main)<=3||
      (x>=21&&x<=109&&std::abs(z-(14-bend(x,21,109)))<=3)||
      (x>=46&&x<=123&&std::abs(z-(14+bend(x,46,123)))<=3)||
      ell(x,z,17,14,9,7)||ell(x,z,45,7,12,6)||ell(x,z,64,14,12,10)||
      ell(x,z,90,22,10,5)||ell(x,z,107,13,11,9)||ell(x,z,132,14,9,9);
  };
  for(int z=0;z<SizeZ;++z)for(int x=0;x<SizeX;++x){
    const unsigned n=noise(x,z);
    const bool inside=open(x,z);
    const bool core=z>=12&&z<=16;
    set(x,0,z,inside?((n&15u)==0||((z<=9||z>=20)&&(n&3u)==0)?6:2):1);
    if(!inside){
      for(int y=1;y<SizeY;++y)set(x,y,z,1);
      continue;
    }
    const bool high=ell(x,z,64,14,12,10)||ell(x,z,107,13,11,9)||ell(x,z,132,14,9,9);
    const int roof=high?10:core?8+int((x/11)%2):6+int((n>>7)&1u);
    for(int y=roof;y<SizeY;++y)set(x,y,z,(n&3u)==0?1:7);
    // Inlays creep into the basalt at the passage edges, never its centre.
    const bool edge=!open(x+1,z)||!open(x-1,z)||!open(x,z+1)||!open(x,z-1);
    if(edge&&!core&&(n&15u)==2)for(int y=1;y<=3+int((n>>11)&3u);++y)set(x,y,z,3);
  }
  struct Clump{int x,z,h;};
  constexpr Clump groups[]={{9,10,5},{15,20,6},{21,10,4},{30,6,6},{37,10,6},{45,3,5},
    {55,10,7},{60,19,7},{62,10,6},{67,18,7},{70,10,5},{77,19,6},{86,24,6},
    {92,18,6},{97,8,5},{103,18,7},{110,7,7},{115,19,6},{122,10,5},{130,20,7},{134,8,7},{138,18,6}};
  for(const auto& c:groups)for(int dz=-1;dz<=1;++dz)for(int dx=-1;dx<=1;++dx){
    const int x=c.x+dx,z=c.z+dz;
    if(!open(x,z)||(z>=12&&z<=16)||((x==44||x==45)&&z==5))continue;
    const int height=std::max(1,c.h-(std::abs(dx)+std::abs(dz))*2);
    for(int y=1;y<=height;++y)set(x,y,z,3);
  }
  // Paired amber markers are side-wall waypoints rather than invisible blockers.
  for(int x:{18,44,75,105,135})for(int z:{10,18})if(open(x,z)&&!material(x,1,z)){
   set(x,1,z,4);set(x,2,z,5);
  }
  return;
 }
 if constexpr(NightForest){
  std::memset(cells_,0,sizeof(cells_));
  if constexpr(LongForest)std::memset(occupied_,0,sizeof(occupied_));
  const auto noise=[](unsigned x,unsigned z)->unsigned{unsigned q=x*73856093u^z*19349663u^0x9575a7u;q^=q>>15;q*=0x85ebca6bu;return q^(q>>13);};
  const auto trail=[](int x,int z)->bool{
   if constexpr(LongForest){
    const auto disc=[&](int gx,int gz,int r)->bool{return (x-gx)*(x-gx)+(z-gz)*(z-gz)<=r*r;};
    return (z>=15&&z<=17)||(x>=13&&x<=15)||(x>=3&&x<=5&&z<=16)||(z>=4&&z<=6&&x<=14)||
      (x>=39&&x<=42&&z>=9&&z<=24)||(x>=40&&x<=63&&z>=8&&z<=11)||
      (x>=59&&x<=63&&z>=9&&z<=17)||(x>=74&&x<=95&&z>=23&&z<=25)||
      ((x>=73&&x<=76)||(x>=92&&x<=95))&&z>=16&&z<=24||
      disc(24,16,4)||disc(49,9,4)||disc(74,23,4)||disc(104,16,5)||(ShapeLab&&disc(136,16,4))||(x>=82&&x<=86&&z>=10&&z<=16);
   }
   return (z>=15&&z<=17)||(x>=13&&x<=15)||(x>=3&&x<=5&&z<=16)||
    (z>=4&&z<=6&&x<=14)||((x-24)*(x-24)+(z-16)*(z-16)<=20);
  };
  const auto pond=[](int x,int z)->bool{return LongForest&&((x-84)*(x-84)+2*(z-10)*(z-10)<29);};
  for(int z=0;z<SizeZ;++z)for(int x=0;x<SizeX;++x){
   const auto n=noise(x,z);
   const bool worn=(z==16)||(x==14)||(x==4&&z<=16)||(z==5&&x<=14);
   set(x,0,z,pond(x,z)?6:trail(x,z)&&(worn||(n&3u)!=0)?2:((n&7u)==0?1:7));
  }
  // Staggered conifer stands around an old straight cut and a bypass loop.
  for(int z=2;z<31;z+=3)for(int x=2;x<SizeX-1;x+=3){
   const auto n=noise(x,z);const int tx=x+int(n%3)-1,tz=z+int((n>>6)%3)-1;
   if(trail(tx,tz)||pond(tx,tz)||(n&31)==1)continue;
   const int top=7+int((n>>14)%4),wide=2+int((n>>20)&1u);
   for(int y=1;y<=top;++y)set(tx,y,tz,LongForest&&tx>39&&(n&7)==2&&y<=3?4:y<=2&&(n&4)?4:3);
   if constexpr(LongForest){
    if((n&15u)==3&&!trail(tx+1,tz)&&!pond(tx+1,tz)){
     set(tx+1,1,tz,3);set(tx+1,2,tz,3);
    }
    if((n&7)==1&&!trail(tx,tz+1)&&!pond(tx,tz+1))set(tx,1,tz+1,7);
   }
   // Open understory, clustered branch tiers, tapering needles above.
   for(int y=4;y<=top+1;++y){
    int r=wide-(y-4)/3;if(y%3==0)--r;if(r<0)r=0;
    for(int dz=-r;dz<=r;++dz)for(int dx=-r;dx<=r;++dx){
     if(!dx&&!dz)continue;
     if(dx*dx+dz*dz>r*r+1)continue;
     // Narrower, broken lower boughs frame the track instead of roofing it.
     if(y<=6&&(trail(tx+dx,tz+dz)||(y==5&&dx&&dz)))continue;
     if(y>=7&&((tz+dz)==16||(tx+dx)==14)&&(n&3u)!=0)continue;
     if constexpr(LongForest)if(tz+dz>=15&&tz+dz<=17&&x>27&&x<(ShapeLab?139:106))continue;
     if((noise(tx+dx+64,(tz+dz+64)*17+y)&7u)==0)continue;
     set(tx+dx,y,tz+dz,((n+y+dx)&7u)==0?1:7);
    }
   }
  }
  // The Split Stone and low amber survey markers define east and west.
  for(int x=22;x<=26;++x)if(x!=24){set(x,1,20,1);if(x==22||x==26)set(x,2,20,4);}
  set(22,3,20,5);set(26,3,20,5);
  for(int x:{6,18,28}){set(x,1,14,4);set(x,2,14,5);}
  for(int x:{8,19,27}){set(x,1,19,1);set(x,1,20,7);}
  if constexpr(LongForest){
   // Amber uprights distinguish lengths without a painted HUD or screen layer.
   for(auto x:{34,61,79,98,107})for(int z:{14,18}){
    set(x,1,z,4);set(x,2,z,x==79||x==98?5:4);
    if(x==98||x==107)set(x,3,z,5);
   }
   // Dry stones and a break in the berm link the northern survey spur.
   for(int x:{46,49,51,63,72,87,97})for(int z:{6,26})set(x,1,z,1);
   for(int x=82;x<=86;++x){set(x,1,6,1);if(x!=84)set(x,1,14,1);}
   if constexpr(ShapeLab){
    for(int x:{52,54,57,59})for(int z:{14,18})for(int y=1;y<=7;++y)set(x,y,z,3);
    for(int x:{117,128,137})for(int z:{14,18}){
     set(x,1,z,4);set(x,2,z,5);set(x,3,z,5);
    }
   }
  }
  return;
 }
 std::memset(cells_,0x11,sizeof(cells_));
#if defined(CAVERN_ATLAS_FAST)
 std::memset(byteCells_,1,sizeof(byteCells_));
#endif
 for(int z=0;z<SizeZ;++z)for(int x=0;x<SizeX;++x)set(x,0,z,2);
 carve(2,1,2,10,4,10);carve(10,1,5,19,2,7);
 // A low mint-lit field camp has a framed east doorway and copper roof beams.
 for(int z:{3,8})for(int x=2;x<=10;++x)set(x,4,z,4);
 for(int z:{4,8})for(int y=1;y<=3;++y)set(9,y,z,3);
 for(int z=5;z<=7;++z)set(9,3,z,3);
 set(4,4,4,6);
 carve(18,1,3,29,8,14);carve(25,1,13,27,3,21);
 // The nave rises to a stepped vault; four actual piers frame the suspended
 // bridge without occupying either legal lower approach or upper deck.
 for(int x=20;x<=27;++x)carve(x,9,3,x,(x>=22&&x<=25)?10:9,14);
 for(int x:{19,28})for(int z:{4,13})for(int y=1;y<=8;++y)set(x,y,z,y==3||y==7?3:4);
 for(int x=18;x<=29;++x)for(int z:{3,14})set(x,8,z,4);
 carve(20,1,19,29,3,29);carve(3,1,23,22,3,27);carve(3,1,9,5,2,24);
 // A copper transmission beam and a recessed pump wall distinguish the east
 // chamber. The loft above retains a continuous solid floor and its own roof.
 for(int x=21;x<=28;++x)set(x,3,21,7);
 for(int y=1;y<=3;++y)for(int z=24;z<=27;++z)set(29,y,z,(restored_&4)?6:7);
 for(int x=26;x<=28;++x)for(int z=24;z<=27;++z)set(x,0,z,7);
 // First real upper chamber, a roofed bridge, and balcony above the nave.
 carve(7,5,6,12,7,10);carve(10,5,7,24,7,9);carve(23,5,6,29,7,13);
 for(int z=6;z<=10;++z)for(int x=7;x<=12;++x)set(x,4,z,4);
 for(int z=7;z<=9;++z)for(int x=10;x<=24;++x)set(x,4,z,4);
 for(int z=6;z<=13;++z)for(int x=23;x<=29;++x){set(x,4,z,4);set(x,8,z,1);}
 // Third ladder reaches a separate roofed loft over the eastern pump chamber.
 carve(21,5,21,29,7,28);
#if !defined(CAVERN_RETAINED_GEOMETRY)
 // Crown Return connects that loft back to the west upper room. Its balcony
 // and the old lower return share horizontal space but have independent floors.
 // The central rainwell is a real vertical void through the balcony slab.
 carve(10,5,9,12,7,26);carve(12,5,24,22,7,26);
 carve(9,1,14,16,3,21);carve(9,5,14,16,8,21);
 carve(5,1,19,10,2,21);carve(13,4,16,14,7,19);
 // A solid rail makes the open shaft legible and prevents walking into an
 // unsupported edge; the west balcony remains a continuous two-cell route.
 for(int z=16;z<=19;++z)set(12,5,z,4);
 for(int x=13;x<=14;++x){set(x,5,15,4);set(x,5,20,4);}
 for(int z=15;z<=20;++z){set(9,7,z,3);set(16,7,z,3);}
 for(int x=10;x<=15;++x)set(x,8,18,4);
 // The existing pump restoration opens actual occupied shutter cells, making
 // a new high return possible without adding a mechanism bit or journal byte.
 for(int y=5;y<=7;++y)for(int z=24;z<=26;++z)set(18,y,z,(restored_&4)?0:7);
 for(int x=13;x<=21;++x)set(x,4,25,(restored_&4)?6:7);
 set(17,7,25,(restored_&4)?6:5);
#endif
 for(const auto& l:Ladders){const int x=int(l[0]),z=int(l[1]);carve(x,1,z,x,7,z);
  for(int y=1;y<=7;++y){set(x-1,y,z,6);set(x-1,y,z+1,6);}}
 // Mineral buttress and a perforated high slab: occupied surfaces with air on
 // both sides, visible from below and from the bridge, never a heightfield.
 for(int y=1;y<=7;++y)set(20,y,5,3);
 for(int z=4;z<=6;++z)for(int x=21;x<=23;++x)set(x,6,z,4);
 for(int y=1;y<=2;++y)for(int x=3;x<=5;++x)set(x,y,17,(restored_&1)?0:7);
 for(unsigned i=0;i<3;++i){const int x=int(Sites[i][0]),y=int(Sites[i][1]),z=int(Sites[i][2]);set(x,y,z,(restored_&(1u<<i))?6:5);}
 for(unsigned i=0;i<2;++i)set(int(Archives[i][0]),int(Archives[i][1])-1,int(Archives[i][2]),(discoveries_&(1u<<i))?6:3);
 // Restrained strata mark genuinely different chambers. Only existing rock
 // changes material: no hidden collision is introduced by surface decoration.
 for(int y=1;y<9;++y)for(int z=2;z<30;++z)for(int x=2;x<30;++x){
  if(material(x,y,z)!=1)continue;
  const bool exposed=!material(x-1,y,z)||!material(x+1,y,z)||!material(x,y-1,z)||!material(x,y+1,z)||!material(x,y,z-1)||!material(x,y,z+1);
  if(!exposed)continue;
  if(z>=19&&x>=20&&(y==2||y==6))set(x,y,z,7);
  else if(x>=18&&z<15&&(y==3||y==7)&&((x+z)%4!=0))set(x,y,z,3);
  else if(x<7&&z>17&&y==2)set(x,y,z,4);
 }
 // Camp and lower-corridor route marks have physical coordinates and stable ink.
 for(int x=3;x<=5;++x)for(int z=3;z<=5;++z)set(x,0,z,6);
 for(int x=11;x<18;x+=2)set(x,0,6,3);
}
void Cavern::reset(){
#if defined(CAVERN_EMPTY_BRICKS)
 emptySkipped_=emptyBoxChecks_=emptyBoxCells_=0;
#endif
 state_=Pose{};if constexpr(NightForest)state_={3.5f,16.5f,1,Pi*.5f,.03f,0};
 if constexpr(CrystalRun){state_={4.5f,14.5f,1,Pi*.5f,.12f,0};geometryMode_=3;drawDistance_=64;}
 previous_=state_;cruise_=CrystalRun?8.f:2.1f;ticks_=revision_=frameSteps_=0;collisions_=0;
 restored_=discoveries_=checkpoint_=maxRaySteps_=0;climbDirection_=0;ladder_=-1;complete_=collisionLast_=false;build();
 // The controlled 003 renderer comparison keeps its original scene palette.
#ifdef CAVERN_RETAINED_GEOMETRY
 constexpr unsigned floorR=79,floorG=102,floorB=113;
#else
 constexpr unsigned floorR=138,floorG=111,floorB=77;
#endif
 constexpr unsigned caveColors[8][3]={{8,14,23},{91,127,146},{floorR,floorG,floorB},{184,118,79},{122,106,164},{248,184,88},{104,225,184},{178,94,74}};
 constexpr unsigned forestColors[8][3]={{11,22,33},{68,89,94},{108,97,75},{102,75,59},{125,124,107},{244,168,68},{104,225,184},{57,87,71}};
 constexpr unsigned longColors[8][3]={{11,22,33},{79,92,99},{108,91,74},{109,75,61},{152,150,129},{253,183,91},{38,74,91},{53,95,76}};
 constexpr unsigned crystalColors[8][3]={{13,17,27},{63,81,104},{88,97,109},{116,219,251},{152,125,122},{251,172,78},{62,123,165},{69,66,107}};
 const auto& colors=CrystalRun?crystalColors:LongForest?longColors:NightForest?forestColors:caveColors;
 constexpr unsigned lights[4]={213,255,177,135};
 for(unsigned m=0;m<8;++m)for(unsigned a=0;a<4;++a)for(unsigned fog=0;fog<8;++fog){
  const unsigned k=lights[a]*(256-fog*22)/256;
  palette_[m*32+a*8+fog]=rgb565(colors[m][0]*k/256,colors[m][1]*k/256,colors[m][2]*k/256);
  // Alternate namespace: 1..144 three tint ramps per lit material,
  // 145..240 original pixel-exact ink, backing and rung palettes.
  if(m==0){if(a==0&&fog==0)accentPalette_[0]=palette_[0];}
  else{
   const unsigned legacy=m==1?0:m==3?1:m==6?2:3;
   if(legacy<3)accentPalette_[145+legacy*32+a*8+fog]=palette_[m*32+a*8+fog];
   if(m!=6&&a<3){
    constexpr unsigned tint[3][3]={{49,111,180},{195,152,98},{255,166,56}};
    constexpr unsigned mix[3]={160,117,183};
    const unsigned v=256-fog*23;
    const auto channel=[&](unsigned c){return ((colors[m][c]*(256-mix[a])+tint[a][c]*mix[a])/256)*v/256;};
    accentPalette_[1+(m-1-(m>6))*24+a*8+fog]=rgb565(channel(0),channel(1),channel(2));
   }
  }
 }
 if constexpr(NightForest){
  // Indices unused by material lighting: night sky and distance haze.
  for(unsigned i=0;i<8;++i)palette_[i]=rgb565(9+i/3,16+i*2,28+i*2);
  for(unsigned i=8;i<16;++i)palette_[i]=rgb565(11+(15-i)*2,25+(15-i)*2,39+(15-i)*2);
  palette_[16]=rgb565(128,155,172);palette_[17]=rgb565(57,92,117);
 }
 prepare(1);
}
int Cavern::nearLadder(float x,float z)const{
 for(unsigned i=0;i<3;++i)if(dist2(x,z,Ladders[i][0],Ladders[i][1])<.78f*.78f)return int(i);
 return -1;
}
bool Cavern::traversable(float x,float feet,float z,bool support)const{
 if(!std::isfinite(x)||!std::isfinite(feet)||!std::isfinite(z)||x<Radius||z<Radius||feet<1||
    x>=SizeX-Radius||z>=SizeZ-Radius||feet+Body>=SizeY)return false;
 const int y0=int(std::floor(feet+.001f)),y1=int(std::floor(feet+Body-.001f));
 if constexpr(ShapeLab)if(geometryMode_){
  const int minX=int(std::floor(x-Radius)),maxX=int(std::floor(x+Radius));
  const int minZ=int(std::floor(z-Radius)),maxZ=int(std::floor(z+Radius));
  for(int cx=minX;cx<=maxX;++cx)for(int cz=minZ;cz<=maxZ;++cz){
   for(int cy=y0;cy<=y1;++cy){
    const uint8_t m=material(cx,cy,cz);
    if(!m)continue;
    if(!shapedCell(cx,cy,cz,m)||(CrystalRun?crystalBody(x,z,Radius,cx,cz):local_shape::meetsBox(
       clamp(x-Radius-cx,0.f,1.f),clamp(x+Radius-cx,0.f,1.f),
       clamp(z-Radius-cz,0.f,1.f),clamp(z+Radius-cz,0.f,1.f),shapeX(cx),shapeZ(cz))))return false;
   }
   if(support&&!material(cx,int(std::floor(feet-.01f)),cz))return false;
  }
  return true;
 }
 for(int ix:{-1,1})for(int iz:{-1,1}){
  const int cx=int(std::floor(x+ix*Radius)),cz=int(std::floor(z+iz*Radius));
  for(int cy=y0;cy<=y1;++cy)if(material(cx,cy,cz))return false;
  if(support&&!material(cx,int(std::floor(feet-.01f)),cz)&&nearLadder(x,z)<0)return false;
 }
 return true;
}
void Cavern::cruiseSpeed(float value){if(std::isfinite(value)){cruise_=clamp(value,.6f,MaxCruise);++revision_;}}
void Cavern::cancelInput(){state_.speed=0;if(climbing())climbDirection_=int8_t(climbDirection_*2);previous_=state_;}
void Cavern::recover(){if constexpr(NightForest){forestView(0);return;}const auto& p=Checkpoints[checkpoint_];state_.x=p[0];state_.feet=p[1];state_.z=p[2];state_.speed=0;climbDirection_=0;ladder_=-1;previous_=state_;}
void Cavern::inspect(const Input& input){
 if constexpr(NightForest){
  constexpr unsigned n=RangeCount;
  for(unsigned i=0;i<n;++i)if(rangePreset(i)==drawDistance_){drawDistance(rangePreset((i+1)%n));break;}
  return;
 }
 for(unsigned i=0;i<3;++i)if(!(restored_&(1u<<i))&&std::abs(state_.feet-Sites[i][1])<.1f&&dist2(state_.x,state_.z,Sites[i][0],Sites[i][2])<1.65f*1.65f){
  restored_|=uint8_t(1u<<i);checkpoint_=uint8_t(i+1);++revision_;build();return;
 }
 if(restored_==7&&state_.feet<2&&dist2(state_.x,state_.z,4.5f,4.5f)<2.0f){complete_=true;checkpoint_=0;++revision_;return;}
 const int ladder=nearLadder(state_.x,state_.z);
 if(ladder>=0){
  const int suspended=ladder==ladder_?suspendedClimbDirection():0;const float vertical=sane(input.y);
  climbDirection_=int8_t(vertical<-.2f?-1:vertical>.2f?1:suspended?suspended:state_.feet<3?1:-1);
  ladder_=int8_t(ladder);state_.speed=0;
 }
}
void Cavern::tick(const Input& input){
 previous_=state_;++ticks_;
 if(input.pressed&Alternate){recover();return;}
 if(input.pressed&Recenter)state_.pitch=0;
 // STOP owns this tick, including an overlapping fresh INSPECT. Its release
 // never supplies a new Action edge, so a suspended climb stays deliberate.
 if(input.held&Brake)cancelInput();else if(input.pressed&Action)inspect(input);
 const float turn=sane(input.x),drive=sane(input.y),look=sane(input.throttle);
 state_.heading=wrap(state_.heading+turn*1.65f*TickSeconds);
 state_.pitch=clamp(state_.pitch+look*.7f*TickSeconds,-.6f,.6f);
 bool hit=false;
 if(climbing()&&ladder_>=0){
  const auto& l=Ladders[unsigned(ladder_)];
  const float x=approach(state_.x,l[0],3.f*TickSeconds),z=approach(state_.z,l[1],3.f*TickSeconds);
  const float y=approach(state_.feet,climbDirection_>0?5.f:1.f,1.6f*TickSeconds);
  if(traversable(x,y,z,false)){state_.x=x;state_.z=z;state_.feet=y;}
  else {climbDirection_=0;ladder_=-1;hit=true;}
  if(state_.feet==1||state_.feet==5){climbDirection_=0;ladder_=-1;}
 }else if(suspendedClimbDirection()){
  // Pending ladder intent remains attached to its column: stale W/S must not
  // slide the body sideways while the owner is preparing a fresh INSPECT.
  state_.speed=0;
 }else{
  const float goal=(input.held&Brake)?0:drive*cruise_;
  state_.speed=approach(state_.speed,goal,(CrystalRun?(goal==0?28.f:20.f):7.f)*TickSeconds);
  const float dx=std::sin(state_.heading)*state_.speed*TickSeconds*.5f,dz=std::cos(state_.heading)*state_.speed*TickSeconds*.5f;
  for(unsigned i=0;i<2;++i){
   if(traversable(state_.x+dx,state_.feet,state_.z))state_.x+=dx;else if(dx!=0)hit=true;
   if(traversable(state_.x,state_.feet,state_.z+dz))state_.z+=dz;else if(dz!=0)hit=true;
  }
 }
 if(hit){state_.speed=0;if(!collisionLast_&&collisions_!=65535)++collisions_;}collisionLast_=hit;
 if(!NightForest)for(unsigned i=0;i<2;++i)if(!(discoveries_&(1u<<i))&&std::abs(state_.feet-Archives[i][1])<.1f&&dist2(state_.x,state_.z,Archives[i][0],Archives[i][2])<1.2f){discoveries_|=uint8_t(1u<<i);++revision_;build();}
}
Cavern::RayHit Cavern::ray(float x,float y,float z,float dx,float dy,float dz)const{
 return rayLimited(x,y,z,dx,dy,dz,drawDistance_);
}
Cavern::RayHit Cavern::rayLimited(float x,float y,float z,float dx,float dy,float dz,float limitDepth)const{
 RayHit hit;
 if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||!std::isfinite(dx)||!std::isfinite(dy)||!std::isfinite(dz)||
  x<0||y<0||z<0||x>=SizeX||y>=SizeY||z>=SizeZ||std::abs(dx)>100||std::abs(dy)>100||std::abs(dz)>100||std::abs(dx)+std::abs(dy)+std::abs(dz)<1e-7f)return hit;
 int cell[3]={int(std::floor(x)),int(std::floor(y)),int(std::floor(z))};
 const float origin[3]={x,y,z},direction[3]={dx,dy,dz};float next[3],delta[3];int step[3];
 for(unsigned a=0;a<3;++a){step[a]=direction[a]>=0?1:-1;
  if(std::abs(direction[a])<1e-7f){delta[a]=next[a]=1e30f;continue;}
  delta[a]=std::abs(1.f/direction[a]);next[a]=(direction[a]>0?float(cell[a]+1)-origin[a]:origin[a]-float(cell[a]))*delta[a];}
 const unsigned mode=geometryMode_;
 unsigned ignored=0;
 const auto fill=[&](float t){
  const auto m=material(cell[0],cell[1],cell[2]);
  return shapedRay(hit,cell,m,x,y,z,dx,dy,dz,t,std::min({next[0],next[1],next[2],limitDepth}),mode,ignored);
 };
 if(fill(0))return hit;
 for(unsigned count=0;count<MaxSteps;++count){
  const unsigned axis=next[0]<next[1]?(next[0]<next[2]?0:2):(next[1]<next[2]?1:2);
  const float distance=next[axis];if(distance>limitDepth)break;
  cell[axis]+=step[axis];next[axis]+=delta[axis];hit.steps=uint8_t(count+1);
  if constexpr(NightForest){const unsigned lim[]={SizeX,SizeY,SizeZ};if(unsigned(cell[axis])>=lim[axis])return hit;}
  hit.axis=uint8_t(axis);if(fill(distance))return hit;hit.axis=0;
 }return hit;
}
// Private camera-only path. Frame origin and vertical row setup are immutable
// under Session ownership. Finite sine/cosine and the fixed image plane bound
// every generated direction well below the public ray guard; ray() remains the
// conservative external oracle and the defensive invalid-frame fallback.
#if defined(CAVERN_LAB_XZ_CACHE)
raylab::XZ Cavern::readLabXZ(unsigned px)const{
 raylab::XZ value;
 std::memcpy(&value,image_+LabXZOffset+px*sizeof(value),sizeof(value));
 return value;
}
#endif
#if defined(CAVERN_ATLAS_FAST)
Cavern::RayHit Cavern::rayAtlasScalar(const RayOrigin& o,const RayY& row,float dx,float dz,float range,const raylab::XZ* hz)const{
 RayHit hit{};
 int x=o.cell[0],y=o.cell[1],z=o.cell[2];
 if(o.material){hit.hit=true;hit.material=o.material;hit.x=x;hit.y=y;hit.z=z;return hit;}
 const int sx=dx>=0?1:-1,sy=row.step,sz=dz>=0?1:-1;
 const auto t=hz?*hz:raylab::XZ{};
 const float tx=hz?t.tx:std::abs(dx)<1e-7f?1e30f:std::abs(1.f/dx);
 const float tz=hz?t.tz:std::abs(dz)<1e-7f?1e30f:std::abs(1.f/dz);
 float nx=hz?t.nx:std::abs(dx)<1e-7f?1e30f:(dx>0?o.high[0]:o.low[0])*tx;
 float nz=hz?t.nz:std::abs(dz)<1e-7f?1e30f:(dz>0?o.high[2]:o.low[2])*tz;
 float ny=row.next;
 int i=(y*32+z)*32+x;
 // A packed reference branch remains on the same firmware. Atlas sphere-
 // free cells use an independently incremented byte address and no per-ray
 // decoder. Do not change the canonical map, collision, or latching controls.
 for(unsigned k=0;k<MaxSteps;++k){
  unsigned axis;float time;bool inside;
  if(nx<ny&&nx<nz){axis=0;time=nx;if(time>range)break;nx+=tx;x+=sx;i+=sx;inside=unsigned(x)<32;}
  else if(ny<nz){axis=1;time=ny;if(time>range)break;ny+=row.delta;y+=sy;i+=sy*1024;inside=unsigned(y)<12;}
  else {axis=2;time=nz;if(time>range)break;nz+=tz;z+=sz;i+=sz*32;inside=unsigned(z)<32;}
  hit.steps=uint8_t(k+1);
  const auto value=inside?byteCells_[unsigned(i)]:uint8_t(1);
  if(value){hit.hit=true;hit.axis=axis;hit.material=value;hit.x=x;hit.y=y;hit.z=z;hit.distance=time;return hit;}
 }
 return hit;
}
#endif
Cavern::RayHit Cavern::rayPrepared(const RayOrigin& origin,const RayY& row,float dx,float dz,float limitDepth,unsigned mode,unsigned& checks
#if defined(CAVERN_LAB_XZ_CACHE)
 ,const raylab::XZ* horizontal
#endif
#if defined(CAVERN_LAB_COST)
 ,raylab::Cost* cost
#endif
#if defined(CAVERN_LAB_LEAN_COST) && CAVERN_LAB_LEAN_COST>=1 && CAVERN_LAB_LEAN_COST<=4
 ,raylab::LeanRow* lean
#endif
 )const{
#if defined(CAVERN_ATLAS_FAST)
 // If a certified empty prism exists, retain the exact original prefix
 // implementation and its tie behavior, not two subtly different proofs.
 if(atlasFast_&&!origin.emptyCertified&&!mode)return rayAtlasScalar(origin,row,dx,dz,limitDepth,horizontal);
#endif
#if defined(CAVERN_LAB_LEAN_COST) && CAVERN_LAB_LEAN_COST>=1 && CAVERN_LAB_LEAN_COST<=4
 raylab::LeanTraversal leanTraversal(lean);
#endif
#if defined(CAVERN_LAB_COST)
 if(cost)++cost->ddaRays;
 raylab::Scope phase(cost,raylab::Reciprocal);
#endif
#if defined(CAVERN_SCALAR_DDA)
 // Isolated Longwood/Crystal experiment: scalar axis state and explicit
 // updates. Retain the exact old axis tie rule, step count, clipping and
 // occupancy/material reads. CAVERN_EMPTY_BRICKS adds only the certified
 // empty prefix below; its suffix remains this scalar control.
 if constexpr(LongForest){
  RayHit hit;
  int cell[3]={origin.cell[0],origin.cell[1],origin.cell[2]};
  float nx=0,ny=row.next,nz=0,tx=0,ty=row.delta,tz=0;
  const int sx=dx>=0?1:-1,sy=row.step,sz=dz>=0?1:-1;
#if defined(CAVERN_LAB_XZ_CACHE)
  if(horizontal){tx=horizontal->tx;nx=horizontal->nx;tz=horizontal->tz;nz=horizontal->nz;}
  else
#endif
  {
  if(std::abs(dx)<1e-7f)tx=nx=1e30f;else{
   tx=std::abs(1.f/dx);nx=(dx>0?origin.high[0]:origin.low[0])*tx;
  }
  if(std::abs(dz)<1e-7f)tz=nz=1e30f;else{
   tz=std::abs(1.f/dz);nz=(dz>0?origin.high[2]:origin.low[2])*tz;
  }
  }
#if defined(CAVERN_LAB_COST)
  phase.mark(raylab::Suffix);
#endif
#if defined(CAVERN_LAB_LEAN_COST) && CAVERN_LAB_LEAN_COST>=1 && CAVERN_LAB_LEAN_COST<=4
 leanTraversal.mark<raylab::Suffix>();
#endif
  int index=cell[2]*SizeX+cell[0];
#if defined(CAVERN_LAB_FIXED_DDA) || defined(CAVERN_LAB_BIT_DDA) || defined(CAVERN_LAB_EVENT_DDA)
  #if defined(CAVERN_LAB_BIT_DDA)
  raylab::BitTimes fixed;
#elif defined(CAVERN_LAB_EVENT_DDA)
  raylab::ExactEventTimes fixed;
#else
  raylab::FixedTimes<CAVERN_LAB_FIXED_DDA> fixed;
#endif
#endif
  const auto fill=[&](uint8_t material,float t)->bool{
   if constexpr(ShapeLab)if(mode&&shapedCell(cell[0],cell[1],cell[2],material)){
#if defined(CAVERN_LAB_COST)
    if(cost)++cost->shapedCalls;
    raylab::Scope shape(cost,raylab::Shape);
#endif
#if defined(CAVERN_LAB_LEAN_COST) && CAVERN_LAB_LEAN_COST==4
 raylab::LeanProbe<raylab::Shape> leanShape(lean);
#endif
    return shapedRay(hit,cell,material,origin.cell[0]+origin.low[0],origin.cell[1]+origin.low[1],
                     origin.cell[2]+origin.low[2],dx,row.dy,dz,t,
#if defined(CAVERN_LAB_FIXED_DDA) || defined(CAVERN_LAB_BIT_DDA) || defined(CAVERN_LAB_EVENT_DDA)
                     fixed.active?fixed.leave(limitDepth):
#endif
                     std::min({nx,ny,nz,limitDepth}),mode,checks);
   }
   hit.hit=true;hit.material=material;hit.x=RayCell(cell[0]);hit.y=RayCell(cell[1]);hit.z=RayCell(cell[2]);hit.distance=t;return true;
  };
  if(origin.material&&fill(origin.material,0))return hit;
  unsigned count=0;
#if defined(CAVERN_LAB_SHARED_Y) && !defined(CAVERN_LAB_FAST_Y)
  unsigned yIndex=0;
#endif
#if defined(CAVERN_LAB_COST)
  phase.mark(raylab::Prefix);
#endif
#if defined(CAVERN_LAB_LEAN_COST) && CAVERN_LAB_LEAN_COST>=1 && CAVERN_LAB_LEAN_COST<=4
 leanTraversal.mark<raylab::Prefix>();
#endif
#if defined(CAVERN_EMPTY_BRICKS)
  if(origin.emptyCertified){
   const unsigned ex=unsigned(sx>0?origin.emptyHigh[0]-cell[0]+1:cell[0]-origin.emptyLow[0]+1);
   const unsigned ey=unsigned(sy>0?origin.emptyHigh[1]-cell[1]+1:cell[1]-origin.emptyLow[1]+1);
   const unsigned ez=unsigned(sz>0?origin.emptyHigh[2]-cell[2]+1:cell[2]-origin.emptyLow[2]+1);
#if defined(CAVERN_LAB_FAST_Y)
   const float boundY=row.boundPrepared?row.prefixBound:ny+float(ey-1)*ty;
   const float bound=std::min({nx+float(ex-1)*tx,boundY,nz+float(ez-1)*tz});
#else
   const float bound=std::min({nx+float(ex-1)*tx,ny+float(ey-1)*ty,nz+float(ez-1)*tz});
#endif
   // 2^-12 exceeds gamma_144 plus product/sum rounding error. The strict
   // interior stop excludes every box boundary, including diagonal ties.
   // Per-axis additions remain in their original order and precision.
   const float stop=std::min(limitDepth,bound-bound*(1.f/4096.f));
#if defined(CAVERN_LAB_SHARED_Y) || defined(CAVERN_LAB_GROUPED_PREFIX) || defined(CAVERN_LAB_BIN_PREFIX)
   unsigned ax=0,ay=0,az=0;
#if defined(CAVERN_LAB_BIN_PREFIX)
   ax=raylab::binadeAdvance(nx,tx,stop);
   az=raylab::binadeAdvance(nz,tz,stop);
#elif defined(CAVERN_LAB_GROUPED_PREFIX)
   ax=raylab::groupedAdvance(nx,tx,stop);
   az=raylab::groupedAdvance(nz,tz,stop);
#else
   while(nx<stop){nx+=tx;++ax;}
   while(nz<stop){nz+=tz;++az;}
#endif
#if defined(CAVERN_LAB_SHARED_Y)
   if(row.prepared)
#if defined(CAVERN_LAB_FAST_Y)
    ay=raylab::fastSharedAdvance(row.events,ny,ty,stop);
#else
    ay=raylab::sharedAdvance(row.events,ny,ty,stop);
#endif
   else
#endif
#if defined(CAVERN_LAB_BIN_PREFIX)
    ay=raylab::binadeAdvance(ny,ty,stop);
#elif defined(CAVERN_LAB_GROUPED_PREFIX)
    ay=raylab::groupedAdvance(ny,ty,stop);
#else
    while(ny<stop){ny+=ty;++ay;}
#endif
#else
   unsigned ax=0,ay=0,az=0;
   while(nx<stop){nx+=tx;++ax;}
   while(ny<stop){ny+=ty;++ay;}
   while(nz<stop){nz+=tz;++az;}
#endif
#if defined(CAVERN_LAB_SHARED_Y) && !defined(CAVERN_LAB_FAST_Y)
   yIndex=ay;
#endif
   cell[0]+=sx*int(ax);cell[1]+=sy*int(ay);cell[2]+=sz*int(az);
   index+=sx*int(ax)+sz*int(az)*SizeX;count=ax+ay+az;hit.steps=uint8_t(count);hit.emptySkipped=uint8_t(count);
  }
#endif
#if defined(CAVERN_LAB_COST)
  phase.mark(raylab::Suffix);
#endif
#if defined(CAVERN_LAB_LEAN_COST) && CAVERN_LAB_LEAN_COST>=1 && CAVERN_LAB_LEAN_COST<=4
 leanTraversal.mark<raylab::Suffix>();
#endif
#if defined(CAVERN_LAB_FIXED_DDA) || defined(CAVERN_LAB_BIT_DDA) || defined(CAVERN_LAB_EVENT_DDA)
  // Independent integer event suffixes: the approximate arm uses Q
  // recurrence; exact bit/event arms preserve each binary32 time. Range
  // tests compare ordered keys, hit and shape depths decode as floats.
  fixed.begin(nx,ny,nz,tx,ty,tz);
  const auto qLimit=fixed.encode(limitDepth);
  for(;count<MaxSteps;++count){
   const unsigned axis=fixed.axis();const auto event=fixed.next[axis];
   #if defined(CAVERN_LAB_BIT_DDA) || defined(CAVERN_LAB_EVENT_DDA)
   if(fixed.exceeds(event,qLimit))break;
#else
   if(event>qLimit)break;
#endif
   bool inside;
   if(axis==0){cell[0]+=sx;index+=sx;inside=unsigned(cell[0])<SizeX;}
   else if(axis==1){cell[1]+=sy;inside=unsigned(cell[1])<SizeY;}
   else{cell[2]+=sz;index+=sz*SizeX;inside=unsigned(cell[2])<SizeZ;}
   fixed.advance(axis);hit.steps=uint8_t(count+1);
   if(!inside)return hit;
   const uint8_t value=columnMaterial(unsigned(index),cell[1]);
   if(value){hit.axis=uint8_t(axis);if(fill(value,fixed.decode(event)))return hit;hit.axis=0;}
  }
#else
#if defined(CAVERN_LAB_MIXED_DDA)
  raylab::MixedTimes mixed;mixed.begin(nx,ny,nz);
#endif
  for(;count<MaxSteps;++count){
   unsigned axis;float distance;bool inside;
   // Exactly equivalent to nx<ny?(nx<nz?0:2):(ny<nz?1:2).
#if defined(CAVERN_LAB_MIXED_DDA)
   const unsigned selected=mixed.axis(nx,ny,nz);
   if(selected==0){
#else
   if(nx<ny&&nx<nz){
#endif
    axis=0;distance=nx;if(distance>limitDepth)break;
    cell[0]+=sx;index+=sx;nx+=tx;inside=unsigned(cell[0])<SizeX;
#if defined(CAVERN_LAB_MIXED_DDA)
   }else if(selected==1){
#else
   }else if(!(nx<ny)&&ny<nz){
#endif
    axis=1;distance=ny;if(distance>limitDepth)break;
    cell[1]+=sy;
#if defined(CAVERN_LAB_SHARED_Y) && !defined(CAVERN_LAB_FAST_Y)
    if(row.prepared&&yIndex<SizeY)ny=row.events[++yIndex];else ny+=ty;
#else
    ny+=ty;
#endif
    inside=unsigned(cell[1])<SizeY;
   }else{
    axis=2;distance=nz;if(distance>limitDepth)break;
    cell[2]+=sz;index+=sz*SizeX;nz+=tz;inside=unsigned(cell[2])<SizeZ;
   }
#if defined(CAVERN_LAB_MIXED_DDA)
   mixed.refresh(axis,axis==0?nx:axis==1?ny:nz);
#endif
   hit.steps=uint8_t(count+1);
   if(!inside)return hit;
#if defined(CAVERN_LAB_COST)
   if(cost)++cost->materialReads;
#endif
#if defined(CAVERN_LAB_HOST_TRACE)
   raylab::traceMaterial(unsigned(index),cell[1]);
#endif
   const uint8_t value=columnMaterial(unsigned(index),cell[1]);
   if(value){hit.axis=uint8_t(axis);if(fill(value,distance))return hit;hit.axis=0;}
  }
#endif // integer-only approximate / exact float or mixed suffix
  return hit;
 }
#endif

 RayHit hit;
 int cell[3]={origin.cell[0],origin.cell[1],origin.cell[2]};
 float next[3]={0,row.next,0},delta[3]={0,row.delta,0};int step[3]={0,row.step,0};
 const float direction[3]={dx,0,dz};
#if defined(CAVERN_LAB_XZ_CACHE)
 if(horizontal){
  step[0]=dx>=0?1:-1;step[2]=dz>=0?1:-1;
  delta[0]=horizontal->tx;next[0]=horizontal->nx;
  delta[2]=horizontal->tz;next[2]=horizontal->nz;
 }else
#endif
 {
 for(unsigned a=0;a<3;a+=2){step[a]=direction[a]>=0?1:-1;
  if(std::abs(direction[a])<1e-7f){delta[a]=next[a]=1e30f;continue;}
  delta[a]=std::abs(1.f/direction[a]);next[a]=(direction[a]>0?origin.high[a]:origin.low[a])*delta[a];}
 }
 // The validated origin starts inside the packed volume. A DDA step changes
 // one coordinate only, so its bound check is sufficient; the other two keep
 // their previous validity. Increment the flat address instead of recomputing
 // three coordinates through material() at every empty-cell visit.
#if defined(CAVERN_LAB_COST)
 phase.mark(raylab::Suffix);
#endif
#if defined(CAVERN_LAB_LEAN_COST) && CAVERN_LAB_LEAN_COST>=1 && CAVERN_LAB_LEAN_COST<=4
 leanTraversal.mark<raylab::Suffix>();
#endif
 int index=((LongForest?0:cell[1]*SizeZ)+cell[2])*SizeX+cell[0];
 const int increment[3]={step[0],LongForest?0:step[1]*SizeX*SizeZ,step[2]*SizeX};
 const unsigned limit[3]={SizeX,SizeY,SizeZ};
#if defined(CAVERN_LAB_FIXED_DDA) || defined(CAVERN_LAB_BIT_DDA) || defined(CAVERN_LAB_EVENT_DDA)
 #if defined(CAVERN_LAB_BIT_DDA)
  raylab::BitTimes fixed;
#elif defined(CAVERN_LAB_EVENT_DDA)
  raylab::ExactEventTimes fixed;
#else
  raylab::FixedTimes<CAVERN_LAB_FIXED_DDA> fixed;
#endif
#endif
 const auto fill=[&](uint8_t material,float t){
  if constexpr(ShapeLab)if(mode&&shapedCell(cell[0],cell[1],cell[2],material)){
#if defined(CAVERN_LAB_COST)
   if(cost)++cost->shapedCalls;
   raylab::Scope shape(cost,raylab::Shape);
#endif
#if defined(CAVERN_LAB_LEAN_COST) && CAVERN_LAB_LEAN_COST==4
 raylab::LeanProbe<raylab::Shape> leanShape(lean);
#endif
   return shapedRay(hit,cell,material,origin.cell[0]+origin.low[0],origin.cell[1]+origin.low[1],
                    origin.cell[2]+origin.low[2],dx,row.dy,dz,t,
#if defined(CAVERN_LAB_FIXED_DDA) || defined(CAVERN_LAB_BIT_DDA) || defined(CAVERN_LAB_EVENT_DDA)
                    fixed.active?fixed.leave(limitDepth):
#endif
                    std::min({next[0],next[1],next[2],limitDepth}),mode,checks);
  }
  hit.hit=true;hit.material=material;hit.x=RayCell(cell[0]);hit.y=RayCell(cell[1]);hit.z=RayCell(cell[2]);hit.distance=t;return true;
 };
 if(origin.material&&fill(origin.material,0))return hit;
 unsigned count=0;
#if defined(CAVERN_LAB_SHARED_Y) && !defined(CAVERN_LAB_FAST_Y)
 unsigned yIndex=0;
#endif
#if defined(CAVERN_LAB_COST)
 phase.mark(raylab::Prefix);
#endif
#if defined(CAVERN_LAB_LEAN_COST) && CAVERN_LAB_LEAN_COST>=1 && CAVERN_LAB_LEAN_COST<=4
 leanTraversal.mark<raylab::Prefix>();
#endif
#if defined(CAVERN_EMPTY_BRICKS)
 if(origin.emptyCertified){
  // Same certified prefix as the scalar specialization, including its strict
  // conservative binary32 interior bound. Keep the original array DDA suffix.
  float bound=limitDepth;
  for(unsigned a=0;a<3;++a){
   const unsigned n=unsigned(step[a]>0?origin.emptyHigh[a]-cell[a]+1:cell[a]-origin.emptyLow[a]+1);
#if defined(CAVERN_LAB_FAST_Y)
   const float eventBound=a==1&&row.boundPrepared?row.prefixBound:next[a]+float(n-1)*delta[a];
   bound=std::min(bound,eventBound);
#else
   bound=std::min(bound,next[a]+float(n-1)*delta[a]);
#endif
  }
  const float stop=bound-bound*(1.f/4096.f);
  for(unsigned a=0;a<3;++a){
#if defined(CAVERN_LAB_SHARED_Y) || defined(CAVERN_LAB_GROUPED_PREFIX) || defined(CAVERN_LAB_BIN_PREFIX)
   unsigned n=0;
#if defined(CAVERN_LAB_SHARED_Y)
   if(a==1&&row.prepared)
#if defined(CAVERN_LAB_FAST_Y)
    n=raylab::fastSharedAdvance(row.events,next[a],delta[a],stop);
#else
    n=raylab::sharedAdvance(row.events,next[a],delta[a],stop);
#endif
   else
#endif
#if defined(CAVERN_LAB_BIN_PREFIX)
    n=raylab::binadeAdvance(next[a],delta[a],stop);
#elif defined(CAVERN_LAB_GROUPED_PREFIX)
    n=raylab::groupedAdvance(next[a],delta[a],stop);
#else
    while(next[a]<stop){next[a]+=delta[a];++n;}
#endif
   cell[a]+=step[a]*int(n);count+=n;
#if defined(CAVERN_LAB_SHARED_Y) && !defined(CAVERN_LAB_FAST_Y)
   if(a==1)yIndex=n;
#endif
#else
   while(next[a]<stop){next[a]+=delta[a];cell[a]+=step[a];++count;}
#endif
  }
  index=((LongForest?0:cell[1]*SizeZ)+cell[2])*SizeX+cell[0];
  hit.steps=hit.emptySkipped=uint8_t(count);
 }
#endif
#if defined(CAVERN_LAB_COST)
 phase.mark(raylab::Suffix);
#endif
#if defined(CAVERN_LAB_LEAN_COST) && CAVERN_LAB_LEAN_COST>=1 && CAVERN_LAB_LEAN_COST<=4
 leanTraversal.mark<raylab::Suffix>();
#endif
#if defined(CAVERN_LAB_FIXED_DDA) || defined(CAVERN_LAB_BIT_DDA) || defined(CAVERN_LAB_EVENT_DDA)
 fixed.begin(next[0],next[1],next[2],delta[0],delta[1],delta[2]);
 const auto qLimit=fixed.encode(limitDepth);
 for(;count<MaxSteps;++count){
  const unsigned axis=fixed.axis();const auto event=fixed.next[axis];
  #if defined(CAVERN_LAB_BIT_DDA) || defined(CAVERN_LAB_EVENT_DDA)
   if(fixed.exceeds(event,qLimit))break;
#else
   if(event>qLimit)break;
#endif
  cell[axis]+=step[axis];index+=increment[axis];fixed.advance(axis);hit.steps=uint8_t(count+1);
  if constexpr(NightForest){if(unsigned(cell[axis])>=limit[axis])return hit;}
  const uint8_t value=LongForest?columnMaterial(unsigned(index),cell[1]):
    unsigned(cell[axis])>=limit[axis]?1:uint8_t((cells_[unsigned(index)/2]>>((index&1)*4))&15);
  if(value){hit.axis=uint8_t(axis);if(fill(value,fixed.decode(event)))return hit;hit.axis=0;}
 }
#else
#if defined(CAVERN_LAB_MIXED_DDA)
 raylab::MixedTimes mixed;mixed.begin(next[0],next[1],next[2]);
#endif
 for(;count<MaxSteps;++count){
#if defined(CAVERN_LAB_MIXED_DDA)
  const unsigned axis=mixed.axis(next[0],next[1],next[2]);
#else
  const unsigned axis=next[0]<next[1]?(next[0]<next[2]?0:2):(next[1]<next[2]?1:2);
#endif
  const float distance=next[axis];if(distance>limitDepth)break;
  cell[axis]+=step[axis];index+=increment[axis];
#if defined(CAVERN_LAB_SHARED_Y) && !defined(CAVERN_LAB_FAST_Y)
  if(axis==1&&row.prepared&&yIndex<SizeY)next[1]=row.events[++yIndex];
  else
#endif
  next[axis]+=delta[axis];
#if defined(CAVERN_LAB_MIXED_DDA)
  mixed.refresh(axis,next[axis]);
#endif
  hit.steps=uint8_t(count+1);
  if constexpr(NightForest){if(unsigned(cell[axis])>=limit[axis])return hit;}
#if defined(CAVERN_LAB_COST)
  if(cost&&unsigned(cell[axis])<limit[axis])++cost->materialReads;
#endif
#if defined(CAVERN_LAB_HOST_TRACE)
  if(unsigned(cell[axis])<limit[axis])raylab::traceMaterial(unsigned(index),cell[1]);
#endif
  const uint8_t value=LongForest?columnMaterial(unsigned(index),cell[1]):
    unsigned(cell[axis])>=limit[axis]?1:uint8_t((cells_[unsigned(index)/2]>>((index&1)*4))&15);
  if(value){hit.axis=uint8_t(axis);if(fill(value,distance))return hit;hit.axis=0;}
 }
#endif
 return hit;
}
// The shared ordered grid walk is a conservative visibility certificate for a
// horizontal span. With fixed component signs, each pairwise event ordering
// cross-multiplies to an affine inequality in screen x. If both endpoints
// satisfy it, the interior does too. Reject float near-ties and steep slope
// ratios rather than assuming two matching endpoint hits imply visibility.
bool Cavern::certifyScanSpan(const RayOrigin& o,const RayY& row,float ax,float az,float bx,float bz,float limitDepth,ScanSpan& span)const{
 if(o.material||row.delta>100.f)return false;
 const float left[3]={ax,0,az},right[3]={bx,0,bz};
 float a[3]={0,row.next,0},b[3]={0,row.next,0},invA[3]={0,row.delta,0},invB[3]={0,row.delta,0};
 int step[3]={0,row.step,0},cell[3]={o.cell[0],o.cell[1],o.cell[2]};
 for(unsigned axis=0;axis<3;axis+=2){
  const float la=std::abs(left[axis]),lb=std::abs(right[axis]);
  if(la<.01f||lb<.01f||(left[axis]>0)!=(right[axis]>0)||la>4*lb||lb>4*la)return false;
  step[axis]=left[axis]>0?1:-1;
  const float first=step[axis]>0?o.high[axis]:o.low[axis];
  invA[axis]=1.f/la;invB[axis]=1.f/lb;
  a[axis]=first*invA[axis];b[axis]=first*invB[axis];
 }
 int index=((LongForest?0:cell[1]*SizeZ)+cell[2])*SizeX+cell[0];
 const int increment[3]={step[0],LongForest?0:step[1]*SizeX*SizeZ,step[2]*SizeX};
 const unsigned limit[3]={SizeX,SizeY,SizeZ};
 uint8_t crosses[3]={};
 for(unsigned i=0;i<40;++i){
  const unsigned axis=a[0]<a[1]?(a[0]<a[2]?0:2):(a[1]<a[2]?1:2);
  const auto m=(axis+1)%3,n=(axis+2)%3;
  constexpr float gap=.001f;
  if(a[axis]>limitDepth-.01f||b[axis]>limitDepth-.01f||a[axis]+gap>=a[m]||a[axis]+gap>=a[n]||
     b[axis]+gap>=b[m]||b[axis]+gap>=b[n])return false;
  cell[axis]+=step[axis];index+=increment[axis];++crosses[axis];
  if(unsigned(cell[axis])>=limit[axis])return false;
  const uint8_t value=LongForest?columnMaterial(unsigned(index),cell[1]):uint8_t((cells_[unsigned(index)/2]>>((index&1)*4))&15);
  if(value){
   if(value==6)return false;
   span.face={true,value,uint8_t(axis),uint8_t(i+1),RayCell(cell[0]),RayCell(cell[1]),RayCell(cell[2]),0};
   span.axisCrossings=crosses[axis];return true;
  }
  a[axis]+=invA[axis];b[axis]+=invB[axis];
 }
 return false;
}
uint8_t Cavern::rayColor(const RayHit& h,float x,float y,float z,float dx,float dy,float dz)const{
 if(!h.hit)return 0;
 const float p[3]={x+dx*h.distance,y+dy*h.distance,z+dz*h.distance};bool edge=false;
 for(unsigned a=0;a<3;++a)if(a!=h.axis){const float f=p[a]-std::floor(p[a]);edge|=f<.023f||f>.977f;}
 unsigned material=h.material;
 if(material==6&&!LongForest){
  bool ladder=false;for(const auto& l:Ladders)ladder|=h.x==int(l[0])-1&&(h.z==int(l[1])||h.z==int(l[1])+1);
  if(ladder&&h.axis!=1){const float along=h.axis==0?p[2]:p[0],f=along-std::floor(along),height=p[1]*2.f-std::floor(p[1]*2.f);
   // Mint rails and copper rungs distinguish climbable shafts from restored
   // instrument cubes, while retaining the same real support geometry.
   material=f<.13f||f>.87f?6:height<.19f?3:1;
  }
 }
 return uint8_t(std::min<unsigned>(7,material)*32+(edge?3:h.axis)*8+unsigned(clamp(int(h.distance/3.f),0,7)));
}
namespace {
constexpr int vertexDark(int x,int y,int z){
 const int p=(x*5+z*3)&31,q=(z*3-y*9)&31;
 const int a=p<16?p:31-p,b=q<16?q:31-q;
 return a*9+b*7+(12-y)*9;
}
// The field is 32-periodic in x and z, including boundary faces. Store
// immutable values in flash, not per-session SRAM or on a worker stack.
constexpr auto bakeCorners(){
 std::array<int16_t,(Cavern::SizeY+3)*1024> c{};
 for(int y=-1;y<=Cavern::SizeY+1;++y)for(int z=0;z<32;++z)for(int x=0;x<32;++x)
  c[(y+1)*1024+z*32+x]=int16_t(vertexDark(x,y,z));
 return c;
}
alignas(4) constexpr auto CornerLight=bakeCorners();
inline int cachedCorner(int x,int y,int z){
 if(unsigned(y+1)>=Cavern::SizeY+3)return vertexDark(x,y,z);
 return CornerLight[(y+1)*1024+(z&31)*32+(x&31)];
}
#if defined(CAVERN_LAB_CORNER_STRIDE)
inline bool cornerTriangle(const int (&corner)[3],int u,int v,int s,int t,int& lo,int& mid,int& hi){
 const int y=corner[1]+1,top=y+int(u==1||v==1);
 if(unsigned(y)>=Cavern::SizeY+3||unsigned(top)>=Cavern::SizeY+3)return false;
 const int x=corner[0]&31,z=corner[2]&31;
 const int stride[3]={x==31?-31:1,1024,z==31?-992:32};
 const int du=stride[u],dv=stride[v],base=y*1024+z*32+x;
 lo=CornerLight[base];mid=CornerLight[base+(s>=t?du:dv)];hi=CornerLight[base+du+dv];return true;
}
#endif
uint8_t shadeVertexLit(const Cavern::RayHit& hit,float x,float y,float z,float dx,float dy,float dz,bool cache){
 // A face's four shared grid vertices carry an inexpensive baked light
 // field. Interpolate on the two face triangles, then quantize only at
 // the palette boundary. No new framebuffer, LUT, or procedural grid.
 const int axis=hit.axis,u=(axis+1)%3,v=(axis+2)%3;
 const float direction[3]={dx,dy,dz},origin[3]={x,y,z};
 int corner[3]={hit.x,hit.y,hit.z};
 if(direction[axis]<0)++corner[axis];
 const int s=clamp(int((origin[u]+direction[u]*hit.distance-float(corner[u]))*256.f),0,256);
 const int t=clamp(int((origin[v]+direction[v]*hit.distance-float(corner[v]))*256.f),0,256);
 int lit;
 if(cache){
  const int lo=cachedCorner(corner[0],corner[1],corner[2]);
  ++corner[s>=t?u:v];const int mid=cachedCorner(corner[0],corner[1],corner[2]);
  ++corner[s>=t?v:u];const int hi=cachedCorner(corner[0],corner[1],corner[2]);
  const int major=std::max(s,t),minor=std::min(s,t);
  lit=(lo*(256-major)+mid*(major-minor)+hi*minor)/256;
 }else{
  const auto light=[&](){return vertexDark(corner[0],corner[1],corner[2]);};
  const int lo=light();++corner[u];const int right=light();++corner[v];const int hi=light();--corner[u];const int left=light();
  lit=s>=t?(lo*(256-s)+right*(s-t)+hi*t)/256:(lo*(256-t)+left*(t-s)+hi*s)/256;
 }
 // Existing face direction/material palette and fog; signed only relative
 // to the light field's neutral midpoint. Material 6 takes the grid path.
 const int band=clamp((clamp(int(hit.distance*(256.f/3.f)),0,1792)+lit*2-256+128)/256,0,7);
 return uint8_t(std::min<unsigned>(7,hit.material)*32+hit.axis*8+unsigned(band));
}
// 2x2 world-cell octaves, not coordinates in the framebuffer or camera.
// Authored 8x8 masks: staggered floor slabs, interrupted copper seams,
// branching mineral fibres and a damp basalt/oxidized-metal patch.
constexpr uint8_t Seam[8]={255,0,1,1,255,0,16,16};
constexpr uint8_t Flake[8]={2,4,8,28,48,162,64,128};
constexpr uint8_t Damp[8]={0,0,24,60,120,56,16,0};
int surfaceMask(const Cavern::RayHit& h,int su,int tv,int a,int b,int fog){
 if(fog>=768)return 0; // only the first 9 world units, faded over 3â€“9.
 const unsigned col=((a&1)*4+(su>>6))&7,row=((b&1)*4+(tv>>6))&7;
 const unsigned bit=1u<<col;
 int amount=0;
 switch(h.material){
  case 2: case 3: if(Seam[row]&bit)amount=110; break;
  case 4: if(Flake[row]&bit)amount=-121; break;
  case 1: case 7: if(Damp[row]&bit)amount=87; break;
 }
 return (amount*clamp(768-fog,0,512))/512;
}
// Periodic world-space texture, not screen noise. Coarse bedding persists
// farther than scratches; use a separate orientation for the floor slabs.
// Each stored signed byte is a material-relief weight, not RGB or geometry.
constexpr auto makeStrata(){
 std::array<int8_t,64*32> a{};
 constexpr int layers[32]={-24,-22,-19,-16,-14,-11,-9,-8,9,10,12,15,18,20,22,20,
  -10,-13,-16,-19,-22,-21,-18,-14,-9,-5,8,11,14,16,18,20};
 for(int y=0;y<32;++y)for(int x=0;x<64;++x){
  const int dip=(x<32?x:64-x)/4;
  const unsigned grain=(unsigned(x*13+y*87)^unsigned((x/3)*29+y*15))&15u;
  const bool seam=(y+dip)%16==0;
  const bool fracture=(x+2*y)%31<=1&&(y/8==1||y/8==3);
  a[y*64+x]=int8_t(layers[(y+dip)&31]+(seam?25:0)-(fracture?27:0)+int(grain)-7);
 }
 return a;
}
alignas(4) constexpr auto BedLut=makeStrata();
int wallTexture(const Cavern::RayHit& h,const int (&corner)[3],int u,int v,int s,int t,int fog){
 if(fog>=1792||h.material==6||!h.material)return 0;
 int q[]={corner[0]*8,corner[1]*8,corner[2]*8};
 q[u]+=(s+16)>>5;q[v]+=(t+16)>>5;
 int coarse=0,detail=0;
 if(h.axis!=1){
  const unsigned x=unsigned(q[h.axis==0?2:0])&63u,y=unsigned(q[1])&31u;
  coarse=int(BedLut[y*64+x])*29;
  // Sparse longer etches, not random per-pixel speckle.
  detail=((x+3*y)%17==1&&y%9<5)?-285:((x+2*y)%23==4&&y%7<3)?248:0;
  if(h.material==3||h.material==5||h.material==7){coarse/=2;detail/=2;}
 }else{
  const unsigned z=unsigned(q[2]),x=unsigned(q[0])+((z>>4)&1u)*8u;
  const unsigned r=x&15u,c=z&15u;
  coarse=(r==0||c==0)?540:(r==1||c==1)?-344:((x^z)&16u)?178:-190;
  detail=((x+11*z)&31u)==0?-240:0;
 }
 const int macro=clamp(1792-fog,0,1024),fine=clamp(900-fog,0,512);
 return (coarse*macro)/1024+(detail*fine)/512;
}
// Refined draft: continuous bedding with narrow mineral seams and larger
// asymmetrical patches. 64x32 table; compute/interpolate at the first hit.
constexpr auto makeWeathering(){
 std::array<int8_t,64*32> a{};
 constexpr int ridge[16]={0,1,2,2,3,3,2,1,0,-1,-2,-3,-4,-3,-2,-1};
 constexpr int bed[32]={-6,-9,-14,-24,-35,-24,-12,-3,5,11,16,22,30,21,13,8,
  4,-1,-6,-11,-19,-29,-21,-12,-6,2,8,15,21,13,6,0};
 for(int y=0;y<32;++y)for(int x=0;x<64;++x){
  const int wave=ridge[x>>2]+ridge[((x+(y&24))>>2)&15];
  const int seam=(x+((y+8)&31)*3+ridge[x>>2])&31;
  const int fleck=((x*173+y*113)^((x>>2)*99+y*17))&7;
  a[y*64+x]=int8_t(bed[(y+wave)&31]+(seam==8?19:seam==9?10:seam==10?-15:0)+fleck-3);
 }
 return a;
}
alignas(4) constexpr auto WeatherLut=makeWeathering();
#if defined(CAVERN_LAB_AXIS_SHADE)
template<int Axis=-1>
int reworkedTexture(const Cavern::RayHit& h,const int (&corner)[3],int u,int v,int s,int t,int fog){
 const int face=Axis>=0?Axis:h.axis;
 if(fog>=1792||(h.material==6&&!Cavern::LongForest)||!h.material)return 0;
 if constexpr(Cavern::NightForest){
  const int a=corner[u]*32+(s>>3),b=corner[v]*32+(t>>3);
  const unsigned x=unsigned(a),y=unsigned(b);
  const unsigned n=(x*113u^y*37u^(x>>3)*137u^(y>>4)*79u);
  const int fine=int((n^(n>>5))&31u)-15;
  if constexpr(Cavern::CrystalRun){
   const unsigned seam=(x+(y>>1)*3u+(x>>4)*7u)&31u;
   int crystal=(seam<2?-245:seam<5?200:0)+fine*7;
   if(h.material==3){
    const unsigned ray=(x+(y>>1)+((y>>3)&4u))&31u;
    crystal+=(ray<2?-740:ray<5?-405:ray<9?240:0);
    if(h.diagonal)crystal-=210;
   }else if(h.material==6)crystal+=((y+(x>>2))&15u)<2?-245:70;
   return (crystal*clamp(1792-fog,0,1024))/1024;
  }
  int relief;
  if(face==1){
   const unsigned lo=(x>>3)+(y>>3)*61u;
   relief=(int((lo^(lo>>3))&15u)-7)*29+fine*8;
   if constexpr(Cavern::LongForest)if(h.material==6){
    const unsigned ripple=(y+(x>>2)+(x>>4)*3u)&31u;relief=(ripple<2?315:ripple<5?105:-77)+fine*4;
   }
  }else if(h.material==3){
   const unsigned ridged=(x+unsigned(h.y*7)+(y>>4))&15u;
   relief=(ridged<2?-440:ridged<6?165:-90)+fine*12;
  }else if(Cavern::LongForest&&h.material==4){
   const unsigned lenticel=(y+(x>>4)*7u)&31u;
   relief=(lenticel<2&&((x>>2)&7u)<6?-430:115)+fine*10;
  }else{
   relief=(int(WeatherLut[((y>>2)&31u)*64+((x>>2)&63u)])*17)+fine*7;
  }
  return (relief*clamp(1792-fog,0,1024))/1024;
 }
 int q[]={corner[0]*32,corner[1]*32,corner[2]*32};
 q[u]+=(s+4)>>3;q[v]+=(t+4)>>3;
 int relief;
 if(face!=1){
  const unsigned side=face==0?2:0;
  const unsigned ux=unsigned(q[side]+corner[face]*5)&255u,vy=unsigned(q[1]+corner[face]*7)&127u;
  const unsigned x=ux>>2,y=vy>>2,xx=(x+1)&63u,yy=(y+1)&31u;
  const int a=WeatherLut[y*64+x],b=WeatherLut[y*64+xx],c=WeatherLut[yy*64+x],d=WeatherLut[yy*64+xx];
  const int i=a*4+(b-a)*int(ux&3u),j=c*4+(d-c)*int(ux&3u);
  relief=(i*4+(j-i)*int(vy&3u))*26/16;
  if(h.material==3||h.material==5||h.material==7)relief/=2;
 }else{
  const unsigned z=unsigned(q[2]),x=unsigned(q[0])+((z>>6)&1u)*32u;
  const unsigned r=x&63u,c=z&63u;
  relief=(r<2||c<2)?390:(r<5||c<5)?-315:((x^z)&64u)?135:-175;
  relief+=WeatherLut[((z>>4)&31u)*64+((x>>3)&63u)]*5;
 }
 return (relief*clamp(1792-fog,0,1024))/1024;
}
template<int Axis>
uint8_t shadeReworkedAxis(const Cavern::RayHit& hit,float x,float y,float z,float dx,float dy,float dz){
 constexpr int u=(Axis+1)%3,v=(Axis+2)%3;
 const float direction[3]={dx,dy,dz},origin[3]={x,y,z};
 int corner[3]={hit.x,hit.y,hit.z};
 if(direction[Axis]<0)++corner[Axis];
 const int s=clamp(int((origin[u]+direction[u]*hit.distance-float(corner[u]))*256.f),0,256);
 const int t=clamp(int((origin[v]+direction[v]*hit.distance-float(corner[v]))*256.f),0,256);
 const int fog=clamp(int(hit.distance*(256.f/3.f)),0,1792);
 const int relief=reworkedTexture<Axis>(hit,corner,u,v,s,t,fog);
#if defined(CAVERN_LAB_CORNER_STRIDE)
 int lo,mid,hi;
 if(!cornerTriangle(corner,u,v,s,t,lo,mid,hi)){
  lo=cachedCorner(corner[0],corner[1],corner[2]);
  ++corner[s>=t?u:v];mid=cachedCorner(corner[0],corner[1],corner[2]);
  ++corner[s>=t?v:u];hi=cachedCorner(corner[0],corner[1],corner[2]);
 }
#else
 const int lo=cachedCorner(corner[0],corner[1],corner[2]);
 ++corner[s>=t?u:v];const int mid=cachedCorner(corner[0],corner[1],corner[2]);
 ++corner[s>=t?v:u];const int hi=cachedCorner(corner[0],corner[1],corner[2]);
#endif
 const int major=std::max(s,t),minor=std::min(s,t);
 const int lit=(lo*(256-major)+mid*(major-minor)+hi*minor)/256;
 const int band=clamp((fog+lit*2-256+128+relief)/256,0,7);
 return uint8_t(std::min<unsigned>(7,hit.material)*32+Axis*8+unsigned(band));
}
#else
int reworkedTexture(const Cavern::RayHit& h,const int (&corner)[3],int u,int v,int s,int t,int fog){
 if(fog>=1792||(h.material==6&&!Cavern::LongForest)||!h.material)return 0;
 if constexpr(Cavern::NightForest){
  const int a=corner[u]*32+(s>>3),b=corner[v]*32+(t>>3);
  const unsigned x=unsigned(a),y=unsigned(b);
  const unsigned n=(x*113u^y*37u^(x>>3)*137u^(y>>4)*79u);
  const int fine=int((n^(n>>5))&31u)-15;
  if constexpr(Cavern::CrystalRun){
   const unsigned seam=(x+(y>>1)*3u+(x>>4)*7u)&31u;
   int crystal=(seam<2?-245:seam<5?200:0)+fine*7;
   if(h.material==3){
    const unsigned ray=(x+(y>>1)+((y>>3)&4u))&31u;
    crystal+=(ray<2?-740:ray<5?-405:ray<9?240:0);
    if(h.diagonal)crystal-=210;
   }else if(h.material==6)crystal+=((y+(x>>2))&15u)<2?-245:70;
   return (crystal*clamp(1792-fog,0,1024))/1024;
  }
  int relief;
  if(h.axis==1){
   const unsigned lo=(x>>3)+(y>>3)*61u;
   relief=(int((lo^(lo>>3))&15u)-7)*29+fine*8;
   if constexpr(Cavern::LongForest)if(h.material==6){
    const unsigned ripple=(y+(x>>2)+(x>>4)*3u)&31u;relief=(ripple<2?315:ripple<5?105:-77)+fine*4;
   }
  }else if(h.material==3){
   const unsigned ridged=(x+unsigned(h.y*7)+(y>>4))&15u;
   relief=(ridged<2?-440:ridged<6?165:-90)+fine*12;
  }else if(Cavern::LongForest&&h.material==4){
   const unsigned lenticel=(y+(x>>4)*7u)&31u;
   relief=(lenticel<2&&((x>>2)&7u)<6?-430:115)+fine*10;
  }else{
   relief=(int(WeatherLut[((y>>2)&31u)*64+((x>>2)&63u)])*17)+fine*7;
  }
  return (relief*clamp(1792-fog,0,1024))/1024;
 }
 int q[]={corner[0]*32,corner[1]*32,corner[2]*32};
 q[u]+=(s+4)>>3;q[v]+=(t+4)>>3;
 int relief;
 if(h.axis!=1){
  const unsigned side=h.axis==0?2:0;
  const unsigned ux=unsigned(q[side]+corner[h.axis]*5)&255u,vy=unsigned(q[1]+corner[h.axis]*7)&127u;
  const unsigned x=ux>>2,y=vy>>2,xx=(x+1)&63u,yy=(y+1)&31u;
  const int a=WeatherLut[y*64+x],b=WeatherLut[y*64+xx],c=WeatherLut[yy*64+x],d=WeatherLut[yy*64+xx];
  const int i=a*4+(b-a)*int(ux&3u),j=c*4+(d-c)*int(ux&3u);
  relief=(i*4+(j-i)*int(vy&3u))*26/16;
  if(h.material==3||h.material==5||h.material==7)relief/=2;
 }else{
  const unsigned z=unsigned(q[2]),x=unsigned(q[0])+((z>>6)&1u)*32u;
  const unsigned r=x&63u,c=z&63u;
  relief=(r<2||c<2)?390:(r<5||c<5)?-315:((x^z)&64u)?135:-175;
  relief+=WeatherLut[((z>>4)&31u)*64+((x>>3)&63u)]*5;
 }
 return (relief*clamp(1792-fog,0,1024))/1024;
}
#endif
struct Lamp { int x,y,z,r,power; };
// Established fixtures and their immediate pools. Visibility beyond corners
// is not solved: this is a local falloff preview, not shadowed direct light.
constexpr Lamp Lamps[]={{4,4,4,5,90},{27,6,8,5,83},{21,2,12,4,91},{28,3,26,5,88}};
constexpr auto bakeLamps(){
 constexpr int xCount=Cavern::SizeX+1,yCount=Cavern::SizeY+1,zCount=Cavern::SizeZ+1;
 std::array<uint8_t,xCount*yCount*zCount> a{};
 for(int y=0;y<yCount;++y)for(int z=0;z<zCount;++z)for(int x=0;x<xCount;++x){
  int bright=0;
  for(const auto& l:Lamps){
   const int dx=x-l.x,dy=y-l.y,dz=z-l.z;
   const int d2=dx*dx+dy*dy+dz*dz,r2=l.r*l.r;
   if(d2<r2)bright+=l.power*(r2-d2)/r2;
  }
  a[(y*zCount+z)*xCount+x]=uint8_t(bright>120?120:bright);
 }
 return a;
}
alignas(4) constexpr auto LampLight=bakeLamps();
}
void Cavern::bakeOcclusion(){
 if constexpr(LongForest)return;
 std::memset(cornerOcclusion_,0,sizeof(cornerOcclusion_));
 for(int y=0;y<CornerY;++y)for(int z=0;z<CornerZ;++z)for(int x=0;x<CornerX;++x){
  unsigned solid=0;
  for(int dy=-1;dy<1;++dy)for(int dz=-1;dz<1;++dz)for(int dx=-1;dx<1;++dx)
   solid+=material(x+dx,y+dy,z+dz)!=0;
  // A flat wall is 4/8; >4 identifies recessed corners. Interior solid
  // vertices may never be hit; don't mark them as a lighting surface.
  const unsigned i=(y*CornerZ+z)*CornerX+x;
#if defined(CAVERN_ATLAS_FAST)
  atlasLight_[i]=int16_t(cachedCorner(x,y,z)+int(solid>4&&solid<8)*36-int(LampLight[i]));
#endif
  if(solid>4&&solid<8){
   cornerOcclusion_[i>>3]|=1u<<(i&7);
  }
 }
 cornerOcclusionDirty_=false;
}
int Cavern::cornerOcclusion(const int (&p)[3])const{
 if constexpr(LongForest)return 0;
 if(unsigned(p[0])>=CornerX||unsigned(p[1])>=CornerY||unsigned(p[2])>=CornerZ)return 0;
 const unsigned i=(p[1]*CornerZ+p[2])*CornerX+p[0];
 return ((cornerOcclusion_[i>>3]>>(i&7))&1u)*36-int(LampLight[i]);
}
#if defined(CAVERN_ATLAS_FAST)
template<unsigned Axis>
uint8_t Cavern::shadeAtlas(const RayHit& hit,float x,float y,float z,float dx,float dy,float dz)const {
 constexpr int U=(Axis+1)%3,V=(Axis+2)%3;
 const float d[]={dx,dy,dz},o[]={x,y,z};
 int p[]={hit.x,hit.y,hit.z};const bool negative=d[Axis]<0;
 p[Axis]+=int(negative);
 const int s=clamp(int((o[U]+d[U]*hit.distance-float(p[U]))*256.f),0,256);
 const int t=clamp(int((o[V]+d[V]*hit.distance-float(p[V]))*256.f),0,256);
 const int fog=clamp(int(hit.distance*(256.f/3.f)),0,1792);
 const int relief=reworkedTexture<Axis>(hit,p,U,V,s,t,fog);
 constexpr int stride[]={1,CornerX*CornerZ,CornerX};
 const int base=(p[1]*CornerZ+p[2])*CornerX+p[0];
 const int lo=atlasLight_[base],mid=atlasLight_[base+(s>=t?stride[U]:stride[V])],hi=atlasLight_[base+stride[U]+stride[V]];
 const int major=std::max(s,t),minor=std::min(s,t);
 const int lit=(lo*(256-major)+mid*(major-minor)+hi*minor)/256;
 int tone=0;
 if(hit.x>=14&&hit.x<=28&&hit.z>=5&&hit.z<=19&&hit.y<=6){
  int q[]={hit.x*4,hit.y*4,hit.z*4};q[Axis]+=int(negative)*4;q[U]+=(s+32)>>6;q[V]+=(t+32)>>6;
  const int ax=q[0]-86,ay=(q[1]-7)*2,az=q[2]-50;const int d2=ax*ax+ay*ay+az*az;
  tone=d2<169?2:d2<529?1:0;
 }
 const int band=clamp((fog+lit*2-256+128+relief-tone*150+int(Axis==2)*140)/256,0,7);
 const unsigned m=std::min<unsigned>(7,hit.material);
 return m?uint8_t(1+(m-1-(m>6))*24+unsigned(tone*8+band)):0;
}
#endif
uint8_t Cavern::shadeSurfaceVertexLit(const RayHit& hit,float x,float y,float z,float dx,float dy,float dz,bool cache,uint8_t surface)const{
#if defined(CAVERN_ATLAS_FAST)
 if(atlasFast_&&cache&&surface==(SurfaceReworked|SurfaceLamps|SurfaceAccent)&&hit.axis<3){
  const float d[]={dx,dy,dz};const int p[]={hit.x,hit.y,hit.z};constexpr int limits[]={SizeX,SizeY,SizeZ};
  bool safe=true;for(unsigned i=0;i<3;++i){const int k=p[i]+int(hit.axis==i&&d[i]<0);safe&=unsigned(k)<unsigned(limits[i]+int(hit.axis==i));}
  if(safe){switch(hit.axis){case 0:return shadeAtlas<0>(hit,x,y,z,dx,dy,dz);case 1:return shadeAtlas<1>(hit,x,y,z,dx,dy,dz);default:return shadeAtlas<2>(hit,x,y,z,dx,dy,dz);}}
 }
#endif
#if defined(CAVERN_LAB_FOG_SHORTCUT)
 // At distance>=21 fog is clamped to1792, reworked relief is zero.
 // All three interpolated vertex heights <=4 imply vertexDark>=72,
 // so the original integer band is already saturated at 7. Restrict
 // to cached surface32 and a valid axis; the generic path stays intact.
 static_assert(21.f*(256.f/3.f)>=1792.f,"fog threshold must be conservative");
 if(cache&&surface==SurfaceReworked&&hit.axis<=2&&hit.distance>=21.f){
  const int maxY=int(hit.y)+(hit.axis==1?int(dy<0):1);
  if(maxY<=4)return uint8_t(std::min<unsigned>(7,hit.material)*32+hit.axis*8+7);
 }
#endif
#if defined(CAVERN_LAB_AXIS_SHADE)
 if(cache&&surface==SurfaceReworked){
  switch(hit.axis){
   case 0:return shadeReworkedAxis<0>(hit,x,y,z,dx,dy,dz);
   case 1:return shadeReworkedAxis<1>(hit,x,y,z,dx,dy,dz);
   case 2:return shadeReworkedAxis<2>(hit,x,y,z,dx,dy,dz);
   default:break;
  }
 }
#endif
 // All effects share the first-hit world UV, so neither effect adds a ray.
 const int axis=hit.axis,u=(axis+1)%3,v=(axis+2)%3;
 const float direction[3]={dx,dy,dz},origin[3]={x,y,z};
 int corner[3]={hit.x,hit.y,hit.z};
 if(direction[axis]<0)++corner[axis];
 const int s=clamp(int((origin[u]+direction[u]*hit.distance-float(corner[u]))*256.f),0,256);
 const int t=clamp(int((origin[v]+direction[v]*hit.distance-float(corner[v]))*256.f),0,256);
 const int fog=clamp(int(hit.distance*(256.f/3.f)),0,1792);
 const int relief=((surface&SurfaceMasks)?surfaceMask(hit,s,t,corner[u],corner[v],fog):0)
     +((surface&SurfaceReworked)?reworkedTexture(hit,corner,u,v,s,t,fog):
       (surface&SurfaceStrata)?wallTexture(hit,corner,u,v,s,t,fog):0);
 int lit;
 if(cache){
  const auto light=[&](){const int base=cachedCorner(corner[0],corner[1],corner[2]);return (surface&SurfaceLamps)?base+cornerOcclusion(corner):base;};
#if defined(CAVERN_LAB_CORNER_STRIDE)
  int lo,mid,hi;
  if(surface!=SurfaceReworked||!cornerTriangle(corner,u,v,s,t,lo,mid,hi)){
   lo=light();
   ++corner[s>=t?u:v];mid=light();
   ++corner[s>=t?v:u];hi=light();
  }
#else
  const int lo=light();
  ++corner[s>=t?u:v];const int mid=light();
  ++corner[s>=t?v:u];const int hi=light();
#endif
  const int major=std::max(s,t),minor=std::min(s,t);
  lit=(lo*(256-major)+mid*(major-minor)+hi*minor)/256;
 }else{
  const auto light=[&](){const int base=vertexDark(corner[0],corner[1],corner[2]);return (surface&SurfaceLamps)?base+cornerOcclusion(corner):base;};
  const int lo=light();++corner[u];const int right=light();++corner[v];const int hi=light();--corner[u];const int left=light();
  lit=s>=t?(lo*(256-s)+right*(s-t)+hi*t)/256:(lo*(256-t)+left*(t-s)+hi*s)/256;
 }
 if(surface&SurfaceAccent){
  // Closed-form accent in world quarter-cell units, anchored to the existing
  // lower nave survey lamp (21.5, 1.75, 12.5). No view-dependent screen mask.
  int tone=0;
  if(hit.x>=14&&hit.x<=28&&hit.z>=5&&hit.z<=19&&hit.y<=6){
   int q[3]={int(hit.x)*4,int(hit.y)*4,int(hit.z)*4};
   if(direction[axis]<0)q[axis]+=4;
   q[u]+=(s+32)>>6;q[v]+=(t+32)>>6;
   const int ax=q[0]-86,ay=(q[1]-7)*2,az=q[2]-50;
   const int d=ax*ax+ay*ay+az*az;
   tone=d<169?2:d<529?1:0;
  }
  const int band=clamp((fog+lit*2-256+128+relief-tone*150+int(axis==2)*140)/256,0,7);
  const unsigned m=std::min<unsigned>(7,hit.material);
  return m?uint8_t(1+(m-1-(m>6))*24+unsigned(tone*8+band)):0;
 }
 const int band=clamp((fog+lit*2-256+128+relief)/256,0,7);
 return uint8_t(std::min<unsigned>(7,hit.material)*32+hit.axis*8+unsigned(band));
}
void Cavern::prepare(float alpha,void (*service)(void*),void* context,bool flatFaces,visions::ComputeExecutor* compute,bool vertexLight,bool cornerCache,unsigned jobRows,uint8_t surface){
 Projection f;
 startProjection(f,alpha,service,context,flatFaces,compute,vertexLight,cornerCache,jobRows,surface);
 projectThrough(f,RenderHeight);
}
void Cavern::startProjection(Projection& f,float alpha,void (*service)(void*),void* context,bool flatFaces,visions::ComputeExecutor* compute,bool vertexLight,bool cornerCache,unsigned jobRows,uint8_t surface,int field,Raster raster){
#if defined(CAVERN_LAB_COST)
 labCost_={};raylab::Scope frameSetup(&labCost_,raylab::FrameSetup);
 // Measure the overhead floor without subtracting it from phases.
 for(unsigned i=0;i<32;++i){const auto t=raylab::now();labCost_.ticks[raylab::ClockPair]+=uint32_t(raylab::now()-t);}
#endif
#if defined(CAVERN_LAB_LEAN_COST)
 leanCost_={};
 for(unsigned i=0;i<32;++i){const auto t=raylab::now();leanCost_.clockPair+=uint32_t(raylab::now()-t);}
#if CAVERN_LAB_LEAN_COST==7
 const auto leanFrameStart=raylab::now();
#endif
#endif
 surface=vertexLight?uint8_t(surface&(SurfaceMasks|SurfaceLamps|SurfaceAccent|SurfaceStrata|SurfaceScanline|SurfaceReworked)):uint8_t(SurfaceNone);
 if constexpr(NightForest)surface&=~(SurfaceAccent|SurfaceLamps);
 accentFrame_=(surface&SurfaceAccent)!=0;
 if((surface&SurfaceLamps)&&cornerOcclusionDirty_)bakeOcclusion();
 alpha=std::isfinite(alpha)?clamp(alpha,0.f,1.f):0;
 const float x=previous_.x+(state_.x-previous_.x)*alpha,z=previous_.z+(state_.z-previous_.z)*alpha;
 const float eye=previous_.feet+(state_.feet-previous_.feet)*alpha+Eye;
 const float h=previous_.heading+wrap(state_.heading-previous_.heading)*alpha,p=previous_.pitch+(state_.pitch-previous_.pitch)*alpha;
 const float sh=std::sin(h),ch=std::cos(h),sp=std::sin(p),cp=std::cos(p);
 const bool validOrigin=std::isfinite(sh)&&std::isfinite(ch)&&std::isfinite(sp)&&std::isfinite(cp)&&std::isfinite(x)&&std::isfinite(eye)&&std::isfinite(z)&&x>=0&&eye>=0&&z>=0&&x<SizeX&&eye<SizeY&&z<SizeZ;
 RayOrigin origin{};
 if(validOrigin){const float position[3]={x,eye,z};for(unsigned a=0;a<3;++a){origin.cell[a]=int(std::floor(position[a]));origin.low[a]=position[a]-float(origin.cell[a]);origin.high[a]=float(origin.cell[a]+1)-position[a];}origin.material=material(origin.cell[0],origin.cell[1],origin.cell[2]);}
#if defined(CAVERN_EMPTY_BRICKS)
 emptySkipped_=emptyBoxChecks_=emptyBoxCells_=0;
 static_assert(SizeX+SizeY+SizeZ<MaxSteps,"empty prefix cannot exhaust logical step budget");
 static_assert(SizeX<=144&&SizeY<=144&&SizeZ<=144,"recheck binary32 skip error bound for a larger world");
 if(validOrigin&&!origin.material){
  // A conservative empty brick around this frozen camera; scene mutation is
  // fenced by Session. Grow only through faces certified by real material().
  int lo[3]={origin.cell[0],origin.cell[1],origin.cell[2]};
  int hi[3]={lo[0],lo[1],lo[2]};
  const int lim[3]={SizeX,SizeY,SizeZ};
  const unsigned order[3]={0,2,1};
  for(unsigned a:order)for(int direction:{-1,1}){
   for(;;){
    const int edge=direction>0?hi[a]+1:lo[a]-1;
    if(edge<0||edge>=lim[a])break;
    bool empty=true;const unsigned b=(a+1)%3,c=(a+2)%3;
    for(int ib=lo[b];empty&&ib<=hi[b];++ib)for(int ic=lo[c];ic<=hi[c];++ic){
     int p[3];p[a]=edge;p[b]=ib;p[c]=ic;
     ++emptyBoxChecks_;
     if(material(p[0],p[1],p[2])){empty=false;break;}
    }
    if(!empty)break;
    (direction>0?hi[a]:lo[a])=edge;
   }
  }
  for(unsigned a=0;a<3;++a){origin.emptyLow[a]=lo[a];origin.emptyHigh[a]=hi[a];}
  emptyBoxCells_=unsigned((hi[0]-lo[0]+1)*(hi[1]-lo[1]+1)*(hi[2]-lo[2]+1));
  // Profitability only: a 3x3 ray sample estimates how much of the native
  // viewport is inside the certified prism. This cannot change correctness;
  // a false positive only costs time, a false negative uses scalar traversal.
  float useful=0;
  for(float v:{-.36f,0.f,.36f})for(float u:{-.48f,0.f,.48f}){
   const float forward=cp-v*sp,dy=sp+v*cp;
   const float d[3]={sh*forward+ch*u,dy,ch*forward-sh*u};
   const float p[3]={x,eye,z};float end=float(drawDistance_);
   for(unsigned a=0;a<3;++a)if(std::abs(d[a])>=1e-7f)
    end=std::min(end,(float(d[a]>0?hi[a]+1:lo[a])-p[a])/d[a]);
   useful+=end*(std::abs(d[0])+std::abs(d[1])+std::abs(d[2]));
  }
  origin.emptyCertified=useful>=54.f;
#if defined(CAVERN_LAB_FORCE_EMPTY)
  origin.emptyCertified=true;
#endif
 }
#endif
 f.owner_=this;f.origin_=origin;f.x_=x;f.eye_=eye;f.z_=z;f.sh_=sh;f.ch_=ch;f.sp_=sp;f.cp_=cp;
 f.raster_=(CrystalRun||LabNative)?raster:Raster::Full;imageRaster_=f.raster_;
 const bool native=nativeRaster(f.raster_),half=halfRaster(f.raster_),portrait=portraitRaster(f.raster_);
 const bool portraitCoarseHalf=half
#if defined(CAVERN_ATLAS_VIEW180)
    &&f.raster_!=Raster::PortraitEdges
#endif
    ;
 f.width_=portrait?(native?PortraitView:PortraitView/(portraitCoarseHalf?4:2)):native?Width:RenderWidth;
 f.height_=portrait?(native?Height:Height/2):native?Height:half?RenderHeight/2:RenderHeight;
 f.repeat_=native?1:half&&!portrait?4:2;
#if defined(CAVERN_ATLAS_VIEWPORTS)
 if(portrait){
  f.width_=native?portraitView():scaledAxis(portraitView(),atlasFixed(f.raster_)?atlasDivisor(f.raster_):2u);
  if(atlasFixed(f.raster_)){f.repeat_=atlasDivisor(f.raster_);f.height_=scaledAxis(Height,f.repeat_);}
 }
#endif
#if defined(CAVERN_ATLAS_COMPARE)
 if(atlasLandscape(f.raster_)){
  f.repeat_=atlasDivisor(f.raster_);
  f.width_=scaledAxis(Width,f.repeat_);f.height_=scaledAxis(Height,f.repeat_);
 }
#endif
 f.focalY_=native?220.f:half&&!portrait?55.f:110.f;
 f.field_=(CrystalRun&&f.raster_==Raster::Full&&(field==0||field==1))
#if defined(CAVERN_ATLAS_VIEW180)
        ||(f.raster_==Raster::PortraitNative&&field>=0&&field<=5)
#endif
        ?field:-1;f.next_=f.edgeNext_=0;f.quantum_=jobRows==8?8:4;f.valid_=validOrigin;f.flat_=flatFaces;f.vertexLight_=vertexLight;f.cache_=cornerCache;f.surface_=surface;f.limit_=drawDistance_;lastDrawDistance_=f.limit_;f.geometry_=geometryMode_;lastGeometryMode_=f.geometry_;
 f.service_=service;f.context_=context;f.compute_=compute;
#if defined(CAVERN_PORTRAIT_DEMO)
 if(f.raster_==Raster::PortraitNative){
  auto* cache=new(static_cast<void*>(image_+PortraitCacheOffset)) PortraitCache{};
  for(unsigned i=0;i<f.width_;++i){
   auto & axis=cache->axes[i];
   const float v=(i+.5f-f.width_*.5f)/220.f;
   axis.forward=f.cp_-v*f.sp_;
   auto & y=axis.vertical;
   y.dy=f.sp_+v*f.cp_; y.step=y.dy>=0?1:-1;
   if(std::abs(y.dy)<1e-7f)y.delta=y.next=1e30f;
   else {y.delta=std::abs(1.f/y.dy);y.next=(y.dy>0?origin.high[1]:origin.low[1])*y.delta;}
#if defined(CAVERN_LAB_SHARED_Y)
   y.boundPrepared=false; y.prepared=false;
   if(validOrigin)prepareLabY(y,&origin);
#endif
  }
 }
#endif
#if defined(CAVERN_LAB_XZ_CACHE)
 // Native landscape uses only the first 8*320 image bytes. Session freezes
 // the frame and joins all writers before reuse. memcpy avoids aliasing and
 // alignment UB; the cache is overwritten each eligible frame, never temporal.
 f.xzCached_=f.raster_==Raster::Native&&f.valid_&&f.sp_==0.f&&f.cp_==1.f&&!(f.surface_&SurfaceScanline);
 if(f.xzCached_)for(unsigned px=0;px<Width;++px){
  const float u=(px+.5f-f.width_*.5f)/220.f;
  const auto value=raylab::horizontal(f.sh_,f.ch_,1.f,u,origin.low[0],origin.high[0],origin.low[2],origin.high[2]);
  std::memcpy(image_+LabXZOffset+px*sizeof(value),&value,sizeof(value));
 }
#endif
 frameSteps_=0;maxRaySteps_=0;scanReused_=0;shapeChecks_=0;edgeRays_=0;
#if defined(CAVERN_LAB_LEAN_COST) && CAVERN_LAB_LEAN_COST==7
 leanCost_.ticks+=uint32_t(raylab::now()-leanFrameStart);++leanCost_.probes;
#endif
}
void Cavern::projectThrough(Projection& f,unsigned internalEnd){
 if(f.owner_!=this)return;
 constexpr unsigned MaxRows=8;
 const auto quantum=f.quantum_,end=std::min(f.height_,internalEnd);
 // Per-job output belongs to disjoint indexed rows. Both cores join
 // before the caller reduces counters, polls touch, or converts those rows.
 struct Batch {const Projection* s;Cavern* cave;unsigned first,rows;bool interleave;uint8_t selected[MaxRows]{};uint32_t sum[MaxRows]{},reused[MaxRows]{},shapeChecks[MaxRows]{};
#if defined(CAVERN_EMPTY_BRICKS)
 uint32_t emptySkipped[MaxRows]{};
#endif
#if defined(CAVERN_LAB_COST)
 raylab::Cost cost[MaxRows]{};
#endif
#if defined(CAVERN_LAB_LEAN_COST)
 raylab::LeanRow lean[MaxRows]{};
#endif
 uint8_t max[MaxRows]{};};
 const auto paint=[](void* data,unsigned begin,unsigned end){
  auto& job=*static_cast<Batch*>(data);const auto& f=*job.s;const auto& o=f.origin_;
  for(unsigned slot=begin;slot<end;++slot){
   const auto half=(job.rows+1)/2;
   const auto rowIndex=f.field_>=0?job.selected[slot]:job.interleave?(slot<half?slot*2:(slot-half)*2+1):slot;
   const int py=int(job.first+rowIndex);
#if defined(CAVERN_LAB_COST)
   auto& rowCost=job.cost[rowIndex];++rowCost.rows;
   const auto rowStart=raylab::now();
#endif
#if defined(CAVERN_LAB_LEAN_COST)
   auto& leanRow=job.lean[rowIndex];
#if CAVERN_LAB_LEAN_COST==6
   const auto leanRowStart=raylab::now();
#endif
#endif
   const bool landscapeFixed=atlasLandscape(f.raster_);
   const float v=landscapeFixed?-atlasSample(unsigned(py),Height,f.repeat_):(f.height_*.5f-py-.5f)/f.focalY_;
   const float forward=f.cp_-v*f.sp_,dy=f.sp_+v*f.cp_;
#if defined(CAVERN_LAB_ROW_BASE)
   const float baseX=f.sh_*forward,baseZ=f.ch_*forward;
#endif
   RayY row{};row.dy=dy;row.step=dy>=0?1:-1;if(std::abs(dy)<1e-7f)row.delta=row.next=1e30f;else{
    row.delta=std::abs(1.f/dy);row.next=(dy>0?o.high[1]:o.low[1])*row.delta;
   }
   uint32_t total=0,reused=0,shapeChecks=0;uint8_t maximum=0;
#if defined(CAVERN_EMPTY_BRICKS)
   uint32_t emptySkipped=0;
#endif
   constexpr int block=8;
   static_assert(RenderWidth%block==0,"no partial span at end");
   const bool native=nativeRaster(f.raster_),portrait=portraitRaster(f.raster_),edges=edgeRaster(f.raster_);
#if defined(CAVERN_LAB_SHARED_Y)
   if(native&&!portrait&&f.valid_)prepareLabY(row,&o);
#endif
   const bool noise=noiseRaster(f.raster_),phase=f.raster_==Raster::Noise1||f.raster_==Raster::PortraitNoise1;
   const float portraitU=atlasFixed(f.raster_)?atlasSample(unsigned(py),Height,f.repeat_):(py+.5f-f.height_*.5f)/f.focalY_;
#if defined(CAVERN_PORTRAIT_DEMO)
   const bool demoNative=f.raster_==Raster::PortraitNative;
   const auto* portraitCache=demoNative?std::launder(reinterpret_cast<const PortraitCache*>(job.cave->image_+PortraitCacheOffset)):nullptr;
   const bool levelPortrait=demoNative&&f.sp_==0.f&&f.cp_==1.f&&f.valid_;
   const auto rowHorizontal=levelPortrait?raylab::horizontal(f.sh_,f.ch_,1.f,portraitU,o.low[0],o.high[0],o.low[2],o.high[2]):raylab::XZ{};
#endif
   const auto scan=(f.surface_&SurfaceScanline)&&f.valid_&&!f.geometry_&&!noise&&!portrait;
   const uint8_t features=f.surface_&~SurfaceScanline;
   bool certified=false;
   ScanSpan span{};
#if defined(CAVERN_LAB_COST)
   rowCost.ticks[raylab::RowSetup]+=uint32_t(raylab::now()-rowStart);
#endif
#if defined(CAVERN_LAB_LEAN_COST) && CAVERN_LAB_LEAN_COST==6
   leanRow.ticks+=uint32_t(raylab::now()-leanRowStart);++leanRow.probes;
#endif
   for(int px=0;px<int(f.width_);++px){
    if(noise&&retainNoise(unsigned(px),unsigned(py),phase))continue;
#if defined(CAVERN_LAB_LEAN_COST) && CAVERN_LAB_LEAN_COST<=5
    auto* lean=((unsigned(px)+17u*unsigned(py))&63u)==0?&leanRow:nullptr;
    if(lean)++lean->samples;
#if CAVERN_LAB_LEAN_COST==0
    const auto leanDirectionStart=lean?raylab::now():0;
#endif
#endif
#if defined(CAVERN_LAB_COST)
    // Rotate sample phase per row; for landscape native exactly five of
    // 320 pixels per row. No per-ray logging, no shared worker writes.
    auto* cost=((unsigned(px)+17u*unsigned(py))&63u)==0?&rowCost:nullptr;
    const uint32_t directionStart=cost?raylab::now():0;
    if(cost)++cost->rays;
#endif
    float dx,dz,rayDy;
    const RayY* rayY=&row;
#if defined(CAVERN_LAB_XZ_CACHE)
    raylab::XZ horizontal{};
#endif
#if defined(CAVERN_PORTRAIT_DEMO)
    if(demoNative){
     const auto& axis=portraitCache->axes[px];
     rayY=&axis.vertical;
     rayDy=rayY->dy;
     dx=f.sh_*axis.forward+f.ch_*portraitU;
     dz=f.ch_*axis.forward-f.sh_*portraitU;
    }else{
#endif
#if defined(CAVERN_LAB_XZ_CACHE)
    if(f.xzCached_){horizontal=job.cave->readLabXZ(unsigned(px));dx=horizontal.dx;dz=horizontal.dz;rayDy=dy;}
    else
#endif
    {
#if defined(CAVERN_LAB_NATIVE_U_TABLE)
    const float u=landscapeFixed?atlasSample(unsigned(px),Width,f.repeat_):portrait?portraitU:native?raylab::NativeU[unsigned(px)]:(px+.5f-f.width_*.5f)/110.f;
#else
    const float u=landscapeFixed?atlasSample(unsigned(px),Width,f.repeat_):portrait?portraitU:(px+.5f-f.width_*.5f)/(native?220.f:110.f);
#endif
    const float vp=portrait?(atlasFixed(f.raster_)?atlasSample(unsigned(px),job.cave->portraitView(),f.repeat_):(px+.5f-f.width_*.5f)/(native?220.f:((halfRaster(f.raster_)
#if defined(CAVERN_ATLAS_VIEW180)
          &&f.raster_!=Raster::PortraitEdges
#endif
          )?55.f:110.f))):v;
    const float fw=portrait?f.cp_-vp*f.sp_:forward;
#if defined(CAVERN_LAB_ROW_BASE)
    if(native&&!portrait){dx=baseX+f.ch_*u;dz=baseZ-f.sh_*u;}
    else
#endif
    {dx=f.sh_*fw+f.ch_*u;dz=f.ch_*fw-f.sh_*u;}
    rayDy=portrait?f.sp_+vp*f.cp_:dy;
    }
    if(portrait){
     row.dy=rayDy;row.step=rayDy>=0?1:-1;
     if(std::abs(rayDy)<1e-7f)row.delta=row.next=1e30f;
     else{row.delta=std::abs(1.f/rayDy);row.next=(rayDy>0?o.high[1]:o.low[1])*row.delta;}
    }
#if defined(CAVERN_PORTRAIT_DEMO)
    }
#endif
#if defined(CAVERN_LAB_COST)
    if(cost)cost->ticks[raylab::Direction]+=uint32_t(raylab::now()-directionStart);
#endif
#if defined(CAVERN_LAB_LEAN_COST) && CAVERN_LAB_LEAN_COST==0
    if(lean){lean->ticks+=uint32_t(raylab::now()-leanDirectionStart);++lean->probes;}
#endif
    if(scan&&!(px&(block-1))){
     const float edge=(px+block-1+.5f-f.width_*.5f)/(native?220.f:110.f);
     certified=job.cave->certifyScanSpan(o,row,dx,dz,f.sh_*forward+f.ch_*edge,f.ch_*forward-f.sh_*edge,float(f.limit_),span);
    }
    RayHit hit{};
    if(certified){
     hit=span.face;
     float next=row.next,delta=row.delta;
     if(hit.axis!=1){
      const float d=hit.axis==0?dx:dz;
      delta=std::abs(1.f/d);next=(d>0?o.high[hit.axis]:o.low[hit.axis])*delta;
     }
     // Only accumulate along the proven hit axis. Preserves the prepared DDA
     // floating-point result bit-for-bit, including texture/fog thresholds.
     // The original per-pixel face UV is still perspective-correct; do not
     // affine-interpolate colors or texture coordinates across the screen.
     for(unsigned a=1;a<span.axisCrossings;++a)next+=delta;
     hit.distance=next;++reused;
    }else hit=f.valid_?job.cave->rayPrepared(o,*rayY,dx,dz,float(f.limit_),f.geometry_,shapeChecks
#if defined(CAVERN_LAB_XZ_CACHE)
     ,f.xzCached_?&horizontal:
#if defined(CAVERN_PORTRAIT_DEMO)
      levelPortrait?&rowHorizontal:
#endif
      nullptr
#endif
#if defined(CAVERN_LAB_COST)
     ,cost
#endif
#if defined(CAVERN_LAB_LEAN_COST) && CAVERN_LAB_LEAN_COST>=1 && CAVERN_LAB_LEAN_COST<=4
     ,lean
#endif
     ):job.cave->rayLimited(f.x_,f.eye_,f.z_,dx,rayDy,dz,float(f.limit_));
    total+=hit.steps;maximum=std::max(maximum,hit.steps);
#if defined(CAVERN_EMPTY_BRICKS)
    emptySkipped+=hit.emptySkipped;
#endif
#if defined(CAVERN_LAB_COST)
    if(cost){
     cost->logical+=hit.steps;
#if defined(CAVERN_EMPTY_BRICKS)
     cost->skipped+=hit.emptySkipped;
#endif
    }
    const auto shadeStart=cost?raylab::now():0;
#endif
#if defined(CAVERN_LAB_LEAN_COST) && CAVERN_LAB_LEAN_COST==5
    const auto leanShadeStart=lean?raylab::now():0;
#endif
    // Preserve grid arithmetic and material-6 ladder glyphs exactly.
#if defined(CAVERN_LAB_FADE_BYPASS)
    uint8_t color;
    // The established distant NightForest fade overwrites all prior
    // shade, palette and diagonal computations. Preserve its expression.
    if(NightForest&&hit.hit&&hit.distance>float(f.limit_-5))
     color=uint8_t(8+clamp(int((hit.distance-(f.limit_-5))*8.f/5),0,7));
    else{
#endif
    const bool gouraud=f.vertexLight_&&hit.hit&&(hit.material!=6||LongForest)&&hit.steps;
#if defined(CAVERN_LAB_FADE_BYPASS)
    color=gouraud?
#else
    uint8_t color=gouraud?
#endif
      (features?job.cave->shadeSurfaceVertexLit(hit,f.x_,f.eye_,f.z_,dx,rayDy,dz,f.cache_,features)
                 :shadeVertexLit(hit,f.x_,f.eye_,f.z_,dx,rayDy,dz,f.cache_)):f.flat_&&hit.material!=6
     ? (hit.hit?uint8_t(std::min<unsigned>(7,hit.material)*32+hit.axis*8+
                       unsigned(clamp(int(hit.distance/3.f),0,7))):uint8_t(0))
     : job.cave->rayColor(hit,f.x_,f.eye_,f.z_,dx,rayDy,dz);
    if(!gouraud&&(f.surface_&SurfaceAccent)){
     const unsigned m=color/32, i=color%32;
     // A material-6 ladder uses rock and copper too. Preserve their
     // original face and fog colours, not just the mint rail index.
     if(m==1||m==3||m==6)color=uint8_t(145+(m==1?0:m==3?1:2)*32+i);
     else if(m)color=uint8_t(1+(m-1-(m>6))*24+(i&7));
    }
    if constexpr(ShapeLab)if(hit.diagonal&&(color&7)<7)++color;
    if constexpr(NightForest){
     constexpr int fade=5;
     if(!hit.hit){
      color=uint8_t(clamp(int(6-rayDy*7.f),0,7));
      // Small world-direction moon, not a camera-locked decal.
      if(dx>0&&!CrystalRun){
       const float m=dz-.22f*dx,n=rayDy-.41f*dx,rad=m*m+n*n,scale=dx*dx;
       if(rad<.0013f*scale)color=16;
       else if(rad<.0026f*scale)color=17;
      }
     }else if(hit.distance>float(f.limit_-fade)){
      color=uint8_t(8+clamp(int((hit.distance-(f.limit_-fade))*8.f/fade),0,7));
     }
    }
#if defined(CAVERN_LAB_FADE_BYPASS)
    }
#endif
#if defined(CAVERN_LAB_COST)
    if(cost)cost->ticks[raylab::Shade]+=uint32_t(raylab::now()-shadeStart);
#endif
#if defined(CAVERN_LAB_LEAN_COST) && CAVERN_LAB_LEAN_COST==5
    if(lean){lean->ticks+=uint32_t(raylab::now()-leanShadeStart);++lean->probes;}
#endif
    if(edges){
     const auto index=EdgeWitnessBase+2*((unsigned(py)%EdgeWitnessRows)*f.width_+unsigned(px));
     job.cave->image_[index]=hit.hit?uint8_t(hit.material+1):0;
     job.cave->image_[index+1]=hit.hit?uint8_t(clamp(int(hit.distance*4.f),0,254)):255;
    }
    job.cave->image_[(native?unsigned(py)%NativeStripRows:unsigned(py))*f.width_+px]=color;
   }
   job.sum[rowIndex]=total;job.reused[rowIndex]=reused;job.shapeChecks[rowIndex]=shapeChecks;job.max[rowIndex]=maximum;
#if defined(CAVERN_EMPTY_BRICKS)
   job.emptySkipped[rowIndex]=emptySkipped;
#endif
  }
 };
 for(;f.next_<end;){
  const auto first=f.next_,rows=std::min(quantum,f.height_-first);
  Batch batch{&f,this,first,rows,quantum==MaxRows};
  unsigned tasks=0;
  if(f.field_<0)tasks=rows;
  else for(unsigned i=0;i<rows;++i)if(fieldSelects(f.field_,first+i))batch.selected[tasks++]=uint8_t(i);
#if defined(CAVERN_LAB_COST)
  const auto jobStart=raylab::now();
#endif
#if defined(CAVERN_LAB_LEAN_COST)
  const auto leanJobStart=raylab::now();
#endif
  if(tasks){if(f.compute_)f.compute_->forRows(tasks,paint,&batch);else paint(&batch,0,tasks);}
#if defined(CAVERN_LAB_LEAN_COST)
  leanCost_.jobWall+=uint32_t(raylab::now()-leanJobStart);++leanCost_.jobs;leanCost_.rows+=tasks;
  for(unsigned i=0;i<rows;++i)leanCost_.add(batch.lean[i]);
#endif
#if defined(CAVERN_LAB_COST)
  labCost_.ticks[raylab::JobWall]+=uint32_t(raylab::now()-jobStart);++labCost_.jobs;
  for(unsigned i=0;i<rows;++i)labCost_.add(batch.cost[i]);
#endif
  for(unsigned i=0;i<rows;++i){frameSteps_+=batch.sum[i];scanReused_+=batch.reused[i];shapeChecks_+=batch.shapeChecks[i];maxRaySteps_=std::max(maxRaySteps_,batch.max[i]);}
#if defined(CAVERN_EMPTY_BRICKS)
  for(unsigned i=0;i<rows;++i)emptySkipped_+=batch.emptySkipped[i];
#endif
  f.next_+=rows;
  if(f.service_&&rows==quantum)f.service_(f.context_);
 }
}
bool Cavern::refineEdges(Projection& f,unsigned end){
 if(!edgeRaster(f.raster_))return true;
 if(f.owner_!=this||end>Height||end<f.edgeNext_||end-f.edgeNext_>NativeStripRows)return false;
 const auto& o=f.origin_;
 const bool portrait=portraitRaster(f.raster_);
 const unsigned width=portrait?portraitView():Width, columnRepeat=portrait?
#if defined(CAVERN_ATLAS_VIEW180)
  2
#else
  4
#endif
 :2;
 auto witness=[&](int x,int y){
  x=clamp(x,0,int(f.width_)-1);y=clamp(y,0,int(f.height_)-1);
  return image_+EdgeWitnessBase+2*((unsigned(y)%EdgeWitnessRows)*f.width_+unsigned(x));
 };
 for(;f.edgeNext_<end;++f.edgeNext_){
  const unsigned y=f.edgeNext_,cy=y/f.repeat_;
  if(f.next_<=std::min(cy+1,f.height_-1)||f.next_-cy>=EdgeWitnessRows)return false;
  auto* out=image_+EdgeColorBase+(y%NativeStripRows)*width;
  for(unsigned x=0;x<width;++x)out[x]=image_[cy*f.width_+x/columnRepeat];
  bool selected[Width]{};
  unsigned spent=0;
  // Budget is evenly distributed by row; nearby depth/material boundaries win.
  constexpr unsigned passes=
#if defined(CAVERN_ATLAS_VIEW180)
     3;
#else
     2;
#endif
  for(unsigned pass=0;pass<passes&&spent<8;++pass)for(unsigned i=0;i<width&&spent<8;++i){
   const unsigned x=(i*37+y*29)%width;if(selected[x])continue;
   const int cx=x/columnRepeat;
   const auto* a=witness(cx,cy);
   const auto* h=witness(cx+(x%columnRepeat>=columnRepeat/2?1:-1),cy);
   const auto* vtx=witness(cx,int(cy)+(y%f.repeat_>=f.repeat_/2?1:-1));
   const auto relevant=[a,pass](const uint8_t* b){
    const int depth=std::abs(int(a[1])-int(b[1]));
    return (a[0]!=b[0]||depth>8)&&(pass>(passes==3?1u:0u)||std::min(a[1],b[1])<=64);
   };
   const bool hDiff=relevant(h),vDiff=relevant(vtx);
   if(passes==3&&pass==0?!(hDiff&&vDiff):!(hDiff||vDiff))continue;
   selected[x]=true;++spent;++edgeRays_;
   const float v=portrait?(x+.5f-width*.5f)/220.f:(Height*.5f-y-.5f)/220.f;
   const float u=portrait?(y+.5f-Height*.5f)/220.f:(x+.5f-width*.5f)/220.f;
   const float fw=f.cp_-v*f.sp_,dy=f.sp_+v*f.cp_,dx=f.sh_*fw+f.ch_*u,dz=f.ch_*fw-f.sh_*u;
   RayY row{};row.dy=dy;row.step=dy>=0?1:-1;
   if(std::abs(dy)<1e-7f)row.delta=row.next=1e30f;
   else {row.delta=std::abs(1.f/dy);row.next=(dy>0?o.high[1]:o.low[1])*row.delta;}
   unsigned checks=0;
   const auto h2=f.valid_?rayPrepared(o,row,dx,dz,float(f.limit_),f.geometry_,checks):rayLimited(f.x_,f.eye_,f.z_,dx,dy,dz,float(f.limit_));
   #if defined(CAVERN_EMPTY_BRICKS)
   emptySkipped_+=h2.emptySkipped;
#endif
   frameSteps_+=h2.steps;shapeChecks_+=checks;maxRaySteps_=std::max(maxRaySteps_,h2.steps);
   const uint8_t features=f.surface_&~SurfaceScanline;
   uint8_t ink=f.vertexLight_&&h2.hit&&(h2.material!=6||LongForest)&&h2.steps?
     (features?shadeSurfaceVertexLit(h2,f.x_,f.eye_,f.z_,dx,dy,dz,f.cache_,features)
              :shadeVertexLit(h2,f.x_,f.eye_,f.z_,dx,dy,dz,f.cache_)):
     f.flat_&&h2.material!=6?
       (h2.hit?uint8_t(std::min<unsigned>(7,h2.material)*32+h2.axis*8+unsigned(clamp(int(h2.distance/3.f),0,7))):uint8_t(0)):
       rayColor(h2,f.x_,f.eye_,f.z_,dx,dy,dz);
   if(h2.diagonal&&(ink&7)<7)++ink;
   if constexpr(NightForest){
     if(!h2.hit)ink=uint8_t(clamp(int(6-dy*7.f),0,7));
     else if(h2.distance>float(f.limit_-5))ink=uint8_t(8+clamp(int((h2.distance-(f.limit_-5))*8.f/5),0,7));
   }else if(!(f.vertexLight_&&h2.hit&&h2.material!=6&&h2.steps)&&(f.surface_&SurfaceAccent)){
     const unsigned m=ink/32,i=ink%32;
     if(m==1||m==3||m==6)ink=uint8_t(145+(m==1?0:m==3?1:2)*32+i);
     else if(m)ink=uint8_t(1+(m-1-(m>6))*24+(i&7));
   }
   out[x]=ink;
  }
 }
 return true;
}
void Cavern::renderRow(int y,int x,int count,uint16_t* out)const{
 if(!out||count<=0||x<0||y<0||y>=Height||x>=Width||count>Width-x)return;
 const auto* activePalette=accentFrame_?accentPalette_:palette_;
 if constexpr(CrystalRun||LabNative){
  if(imageRaster_==Raster::HalfEdges){
   const auto* row=image_+EdgeColorBase+(unsigned(y)%NativeStripRows)*Width+x;
   for(int i=0;i<count;++i)out[i]=activePalette[row[i]];
   return;
  }
  if(portraitRaster(imageRaster_)){
   const bool native=nativeRaster(imageRaster_),edges=edgeRaster(imageRaster_),half=halfRaster(imageRaster_);
   const unsigned repeat=native||edges?1:atlasFixed(imageRaster_)?atlasDivisor(imageRaster_):half?4:2;
   const unsigned rowRepeat=atlasFixed(imageRaster_)?repeat:2u;
   const auto view=portraitView(); const int panel=int(Width-view);
   const auto* row=(native||edges)?image_+(edges?EdgeColorBase:0)+(unsigned(y)%NativeStripRows)*view
                                  :image_+(y/rowRepeat)*scaledAxis(view,repeat);
   for(int i=0;i<count;++i)out[i]=x+i<panel?0:activePalette[row[(x+i-panel)/repeat]];
   return;
  }
  if(atlasLandscape(imageRaster_)){
   const unsigned repeat=atlasDivisor(imageRaster_);
   const auto* row=image_+(unsigned(y)/repeat)*scaledAxis(Width,repeat);
   for(int i=0;i<count;++i)out[i]=activePalette[row[unsigned(x+i)/repeat]];
   return;
  }
  if(imageRaster_==Raster::Native){
   const auto* row=image_+(unsigned(y)%NativeStripRows)*Width+x;
   for(int i=0;i<count;++i)out[i]=activePalette[row[i]];
   return;
  }
 }
 const auto* row=image_+(y/(CrystalRun&&imageRaster_==Raster::Half?4:2))*RenderWidth;
 // At aligned spans, duplicate each palette conversion rather than indexing
 // the same source twice. Odd/clipped spans retain their exact output.
 if(!(x&1)){
  const auto* src=row+x/2;
  int i=0;for(;i+1<count;i+=2){const auto c=activePalette[*src++];out[i]=c;out[i+1]=c;}
  if(i<count)out[i]=activePalette[*src];return;
 }
 for(int i=0;i<count;++i)out[i]=activePalette[row[(x+i)/2]];
}
Status Cavern::status()const{
 Status s;s.title=CrystalRun?"CRYSTAL RUN":NightForest?"NIGHTWOOD":"THE ROOFED ATLAS";s.ticks=ticks_;s.total=3;s.collected=(restored_&1)+((restored_>>1)&1)+((restored_>>2)&1);s.complete=complete_;s.collisions=collisions_;
 s.x=state_.x;s.y=state_.feet;s.z=state_.z;s.heading=state_.heading;s.pitch=state_.pitch;s.speed=state_.speed;s.grounded=!climbing();
 s.objective=suspendedClimbDirection()>0?"LADDER PAUSED - INSPECT TO RESUME UP":suspendedClimbDirection()<0?"LADDER PAUSED - INSPECT TO RESUME DOWN":
  complete_?"ATLAS RESTORED - FREE EXPLORATION":climbing()?"LADDER - KEEP LOOKING AROUND WHILE YOU CLIMB":
  restored_==7?(state_.feet>=5&&state_.z>=19?"PUMP RESTORED - FOLLOW THE HIGH WESTERN RETURN":"RETURN TO THE MINT CAMP TILE AND INSPECT"):!(restored_&1)?"CLIMB THE WEST LADDER - DIVERT THE HIGH REGULATOR":
  !(restored_&2)?"INSPECT THE MINERAL INSTRUMENT BELOW THE BRIDGE":"FOLLOW THE EAST TUNNEL TO THE PUMP CHAMBER";
 return s;
}
uint32_t Cavern::stateHash()const{
 uint32_t h=2166136261u;const auto add=[&](const void* p,size_t n){const auto* b=static_cast<const uint8_t*>(p);for(size_t i=0;i<n;++i){h^=b[i];h*=16777619u;}};
 for(float x:{state_.x,state_.z,state_.feet,state_.heading,state_.pitch,state_.speed,cruise_})add(&x,sizeof(x));
 add(&ticks_,sizeof(ticks_));add(&restored_,1);add(&discoveries_,1);add(&checkpoint_,1);add(&complete_,sizeof(complete_));add(&climbDirection_,1);return h;
}
bool Cavern::exportProgress(uint8_t* p,size_t n)const{
 if(!p||n!=SaveBytes)return false;
 std::memset(p,0,n);p[0]='C';p[1]='A';p[2]='V';p[3]='3';p[4]=1;p[5]=64;p[6]=restored_;p[7]=discoveries_;p[8]=checkpoint_;p[9]=complete_;
 p[10]=uint8_t(std::lround(cruise_*10));CampaignProgress::put(p+60,CampaignProgress::crc(p,60));return true;
}
bool Cavern::importProgress(const uint8_t* p,size_t n){
 if(!p||n!=SaveBytes||std::memcmp(p,CrystalRun?"CRY1":"CAV3",4)||p[4]!=1||p[5]!=64||p[6]>7||p[7]>3||p[8]>3||p[9]>1||p[10]<6||p[10]>(CrystalRun?120:30)||
  (p[9]&&p[6]!=7)||CampaignProgress::get(p+60)!=CampaignProgress::crc(p,60))return false;
 for(unsigned i=11;i<60;++i)if(p[i])return false;
 if(p[8]&&!(p[6]&(1u<<(p[8]-1))))return false;
 restored_=p[6];discoveries_=p[7];checkpoint_=p[8];complete_=p[9];cruise_=float(p[10])*.1f;build();recover();++revision_;return true;
}
}
