#include "isometric.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace tangents::isometric {
namespace {
constexpr float Speed=3.0f,Acceleration=9.0f;
float approach(float value,float target,float step) {
  return value<target?std::min(value+step,target):std::max(value-step,target);
}
float mix(float a,float b,float t) { return a+(b-a)*t; }
uint32_t hash(uint32_t x) {
  x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);
}
int floorCell(float value) { return static_cast<int>(std::floor(value)); }
float squared(float x,float z) { return x*x+z*z; }
}

void Isometric::reset(uint8_t, uint32_t seed) {
  seed_=seed;ticks_=0;collisions_=0;relayMask_=0;complete_=false;
  targetActive_=targetBlocked_=collisionLastTick_=false;
  checkpointX_=LaunchX;checkpointZ_=LaunchZ;
  state_=State{};previous_=state_;
  buildWorld();
  prepare(1.0f,RenderSettings{});
}

bool Isometric::isRoad(int x,int z) const {
  // All road columns are solid. The two river crossings are causeways, not
  // bridges with invented empty space under a heightfield surface.
  return ((z==8||z==9)&&x>=5&&x<=18)
      || ((x==17||x==16)&&z>=8&&z<=26)
      || ((z==21||z==22)&&x>=16&&x<=27)
      || ((z==25||z==26)&&x>=7&&x<=17)
      || ((x==7||x==8)&&z>=8&&z<=26)
      || ((x==5||x==6)&&z>=5&&z<=9);
}

void Isometric::buildWorld() {
  for(int z=0;z<WorldSize;++z)for(int x=0;x<WorldSize;++x) {
    const int i=z*WorldSize+x;
    int h=x>=23?7:(x>=13?4:2);
    uint8_t material=x>=23?Crystal:(x>=13?Basalt:(z>=19?Moss:Ochre));
    if(x<2||z<2||x>29||z>29) h=0;
    // Two broad, explicit one-height steps connect the lower and middle mesa.
    if((z>=6&&z<=11)||(z>=23&&z<=28)) {
      if(x==12)h=3;
      if(x==13)h=4;
    }
    // The eastern high mesa is only accessible along its three-column ramp.
    if(z>=19&&z<=24) {
      if(x==21)h=4;
      if(x==22)h=5;
      if(x==23)h=6;
      if(x==24)h=7;
    }
    // A real impassable tidal cut separates the two western districts.
    if(z>=15&&z<=17&&x>=2&&x<=20) {
      h=0;
      if(x==7||x==8)h=2;
      if(x==16||x==17)h=4;
    }
    // A deep quarry is solid to its lower floor; there are no hidden caves.
    if(x>=26&&x<=28&&z>=5&&z<=10) {h=2;material=Basalt;}
    // Authored rock columns, away from every through route and relay approach.
    if((x==4&&z==12)||(x==10&&z==4)||(x==19&&z==12)) {h+=3;material=Basalt;}
    if((x==27&&z==16)||(x==28&&z==26)||(x==25&&z==27)) {h+=2;material=Crystal;}
    if(isRoad(x,z)&&h>0)material=Road;
    if(x>=4&&x<=6&&z>=4&&z<=6) {h=2;material=Launch;}
    heights_[i]=static_cast<uint8_t>(h);
    materials_[i]=h?material:static_cast<uint8_t>(Water);
  }
}

uint8_t Isometric::heightAt(int x,int z) const {
  return x>=0&&z>=0&&x<WorldSize&&z<WorldSize?heights_[z*WorldSize+x]:0;
}
uint8_t Isometric::materialAt(int x,int z) const {
  return x>=0&&z>=0&&x<WorldSize&&z<WorldSize?materials_[z*WorldSize+x]:static_cast<uint8_t>(Water);
}

int Isometric::supportHeight(float x,float z) const {
  if(!std::isfinite(x)||!std::isfinite(z)||x<RoverRadius||z<RoverRadius||
     x>WorldSize-RoverRadius||z>WorldSize-RoverRadius) return -1;
  int low=255,high=0;
  for(int j=-1;j<=1;j+=2)for(int i=-1;i<=1;i+=2) {
    const int h=heightAt(floorCell(x+i*RoverRadius),floorCell(z+j*RoverRadius));
    if(!h)return -1;
    low=std::min(low,h);high=std::max(high,h);
  }
  return high-low<=1?high:-1;
}
bool Isometric::traversable(float x,float z,int fromHeight) const {
  if(fromHeight<0||fromHeight>255)return false;
  const int support=supportHeight(x,z);
  return support>0&&std::abs(support-fromHeight)<=1;
}

void Isometric::cancelInput() {
  targetActive_=false;
  state_.vx=state_.vz=0;
  previous_=state_;
}

void Isometric::restoreCheckpoint() {
  state_.x=checkpointX_;state_.z=checkpointZ_;
  state_.ground=state_.visualHeight=static_cast<float>(supportHeight(state_.x,state_.z));
  state_.cameraX=state_.x;state_.cameraZ=state_.z;state_.cameraHeight=state_.ground;
  state_.vx=state_.vz=0;targetActive_=targetBlocked_=false;
  previous_=state_;
}

void Isometric::survey() {
  for(unsigned i=0;i<4;++i) {
    if(!(relayMask_&(1u<<i))&&std::abs(state_.ground-heightAt(floorCell(Relays[i].x),floorCell(Relays[i].z)))<=1&&
       squared(state_.x-Relays[i].x,state_.z-Relays[i].z)<1.35f*1.35f) {
      relayMask_|=static_cast<uint8_t>(1u<<i);
      checkpointX_=Relays[i].x;checkpointZ_=Relays[i].z;
      return;
    }
  }
  if(relayMask_==15&&squared(state_.x-LaunchX,state_.z-LaunchZ)<1.35f*1.35f)
    complete_=true;
}

void Isometric::tick(const Input& input) {
  previous_=state_;++ticks_;
  if(input.pressed&Alternate)restoreCheckpoint();
  if(input.pressed&Recenter) {
    state_.cameraX=state_.x;state_.cameraZ=state_.z;state_.cameraHeight=state_.visualHeight;
    previous_.cameraX=state_.cameraX;previous_.cameraZ=state_.cameraZ;
    previous_.cameraHeight=state_.cameraHeight;
  }
  if(input.pressed&Action)survey();
  if(input.pointerPressed&&input.pointerY>=16&&input.pointerY<216) {
    int x=0,z=0;
    targetActive_=false;
    if(pick(input.pointerX,input.pointerY,x,z)&&heightAt(x,z)>0) {
      targetX_=x+0.5f;targetZ_=z+0.5f;
      targetActive_=true;targetBlocked_=false;
      if(squared(state_.x-targetX_,state_.z-targetZ_)<1.35f*1.35f)survey();
    } else {
      state_.vx=state_.vz=0;targetBlocked_=true;
    }
  }
  float sx=std::isfinite(input.x)?clamp(input.x,-1.0f,1.0f):0;
  float sy=std::isfinite(input.y)?clamp(input.y,-1.0f,1.0f):0;
  float dx=0,dz=0;
  if(sx!=0||sy!=0) {
    // Keyboard arrows are screen-relative. Up heads away from the camera.
    dx=sx-sy;dz=-sx-sy;targetActive_=targetBlocked_=false;
  } else if(targetActive_) {
    dx=targetX_-state_.x;dz=targetZ_-state_.z;
    const float distance=std::sqrt(squared(dx,dz));
    if(distance<0.12f) {dx=dz=0;targetActive_=false;survey();}
    else if(distance<0.55f) {dx*=distance/0.55f;dz*=distance/0.55f;}
  }
  const float length=std::sqrt(squared(dx,dz));
  // Pointer targets slow smoothly near arrival; keyboard diagonals retain the
  // same world speed as cardinal movement.
  float magnitude=std::min(1.0f,std::sqrt(squared(sx,sy)));
  if(targetActive_)magnitude=std::min(1.0f,length*2.0f);
  if(length>0) {dx=dx/length*Speed*magnitude;dz=dz/length*Speed*magnitude;}
  if(input.held&Brake) {dx=dz=0;targetActive_=false;}
  state_.vx=approach(state_.vx,dx,Acceleration*TickSeconds);
  state_.vz=approach(state_.vz,dz,Acceleration*TickSeconds);
  const float speedSquared=squared(state_.vx,state_.vz);
  if(speedSquared>Speed*Speed) {
    const float scale=Speed/std::sqrt(speedSquared);
    state_.vx*=scale;state_.vz*=scale;
  }
  bool hit=false;
  // Two sweeps cap each move below 0.025 cells, far smaller than a column or
  // rover radius. Axis separation permits a forgiving slide along cliff faces.
  for(int step=0;step<2;++step) {
    const float nx=state_.x+state_.vx*TickSeconds*0.5f;
    if(traversable(nx,state_.z,static_cast<int>(state_.ground))) {
      state_.x=nx;state_.ground=static_cast<float>(supportHeight(state_.x,state_.z));
    } else if(state_.vx!=0) {state_.vx=0;hit=true;}
    const float nz=state_.z+state_.vz*TickSeconds*0.5f;
    if(traversable(state_.x,nz,static_cast<int>(state_.ground))) {
      state_.z=nz;state_.ground=static_cast<float>(supportHeight(state_.x,state_.z));
    } else if(state_.vz!=0) {state_.vz=0;hit=true;}
  }
  if(hit&&!collisionLastTick_&&collisions_!=std::numeric_limits<uint16_t>::max())++collisions_;
  collisionLastTick_=hit;
  if(hit&&targetActive_) {targetActive_=false;targetBlocked_=true;}
  state_.visualHeight=mix(state_.visualHeight,state_.ground,0.22f);
  state_.cameraX=mix(state_.cameraX,state_.x,0.09f);
  state_.cameraZ=mix(state_.cameraZ,state_.z,0.09f);
  state_.cameraHeight=mix(state_.cameraHeight,state_.visualHeight,0.09f);
}

void Isometric::project(float worldX,float worldZ,float height,int& x,int& y) const {
  if(!std::isfinite(worldX)||!std::isfinite(worldZ)||!std::isfinite(height)||
     std::abs(worldX)>100000||std::abs(worldZ)>100000||std::abs(height)>100000) {
    x=y=-32768;return;
  }
  const float px=160+(worldX-worldZ-frameCameraX_+frameCameraZ_)*HalfWidth;
  const float py=122+(worldX+worldZ-frameCameraX_-frameCameraZ_)*HalfDepth
                      -(height-frameCameraHeight_)*HeightScale;
  x=static_cast<int>(std::floor(px+0.5f));
  y=static_cast<int>(std::floor(py+0.5f));
}
Isometric::Tile Isometric::projectTile(int x,int z) const {
  Tile tile;int sx=0,sy=0;
  tile.cellX=static_cast<uint8_t>(x);tile.cellZ=static_cast<uint8_t>(z);
  tile.height=heightAt(x,z);tile.material=materialAt(x,z);
  project(x+0.5f,z+0.5f,tile.height,sx,sy);
  tile.x=static_cast<int16_t>(sx);tile.y=static_cast<int16_t>(sy);
  return tile;
}

void Isometric::prepare(float alpha,const RenderSettings& settings) {
  settings_=settings;
  alpha=std::isfinite(alpha)?clamp(alpha,0.0f,1.0f):0;
  frameRoverX_=mix(previous_.x,state_.x,alpha);
  frameRoverZ_=mix(previous_.z,state_.z,alpha);
  frameRoverHeight_=mix(previous_.visualHeight,state_.visualHeight,alpha);
  frameCameraX_=mix(previous_.cameraX,state_.cameraX,alpha);
  frameCameraZ_=mix(previous_.cameraZ,state_.cameraZ,alpha);
  frameCameraHeight_=mix(previous_.cameraHeight,state_.cameraHeight,alpha);
  // Calm and ordinary modes share the same level orthographic projection. The
  // ordinary mode adds only a very small velocity look-ahead, never banking.
  if(!settings.calm) {frameCameraX_+=state_.vx*0.15f;frameCameraZ_+=state_.vz*0.15f;}
  tileCount_=0;work_={};
  for(int depth=0;depth<2*WorldSize-1;++depth)for(int x=0;x<WorldSize;++x) {
    const int z=depth-x;if(z<0||z>=WorldSize)continue;
    ++work_.terrainSamples;
    const Tile tile=projectTile(x,z);
    // Include marker height above a terrain top in the visibility bound.
    if(tile.x+HalfWidth<0||tile.x-HalfWidth>=Width||tile.y+HalfDepth+tile.height*HeightScale<0||tile.y-24>=Height)continue;
    tiles_[tileCount_++]=tile;
    work_.faces+=tile.height?3:1;
    work_.spans+=static_cast<uint32_t>(std::max(0,std::min(Height-1,int(tile.y)+HalfDepth)-std::max(0,int(tile.y)-HalfDepth)+1));
    if(tile.height)work_.spans+=2u*static_cast<uint32_t>(std::max(0,std::min(Height-1,int(tile.y)+HalfDepth+tile.height*HeightScale)-std::max(0,int(tile.y))+1));
  }
  if(settings.quality==Quality::Reference)work_.terrainSamples+=Height*WorldSize*WorldSize;
  work_.pixels=Width*Height; // final output pixels; overdraw is not hidden here.
}

bool Isometric::topContains(const Tile& tile,int x,int y) {
  const int dy=std::abs(y-tile.y);
  return dy<=HalfDepth&&std::abs(x-tile.x)<=HalfWidth-dy*HalfWidth/HalfDepth;
}
bool Isometric::faceContains(const Tile& tile,int x,int y) {
  const int q=y-tile.y,d=tile.height*HeightScale;
  if(d==0||q<0||q>d+HalfDepth)return false;
  const int low=std::max(0,q-d),high=std::min(HalfDepth,q);
  if(low>high)return false;
  const int a=-HalfWidth+(low*HalfWidth+HalfDepth-1)/HalfDepth;
  const int b=-HalfWidth+high*HalfWidth/HalfDepth;
  const int px=x-tile.x;
  return (px>=a&&px<=b)||(px>=-b&&px<=-a);
}
bool Isometric::pick(int screenX,int screenY,int& cellX,int& cellZ) const {
  if(screenX<0||screenY<0||screenX>=Width||screenY>=Height)return false;
  for(int i=static_cast<int>(tileCount_)-1;i>=0;--i) {
    const Tile& tile=tiles_[i];
    if(topContains(tile,screenX,screenY)) {cellX=tile.cellX;cellZ=tile.cellZ;return true;}
    if(faceContains(tile,screenX,screenY))return false;
  }
  return false;
}

uint16_t Isometric::shade(uint16_t color,unsigned factor) {
  unsigned r=((color>>11)&31)*factor/256,g=((color>>5)&63)*factor/256,b=(color&31)*factor/256;
  return static_cast<uint16_t>((r<<11)|(g<<5)|b);
}
uint16_t Isometric::topColor(uint8_t material,int x,int z,uint32_t seed) {
  constexpr uint16_t palette[]={rgb565(20,65,93),rgb565(181,126,76),rgb565(75,139,100),
      rgb565(102,123,151),rgb565(97,196,199),rgb565(205,195,148),rgb565(101,163,179)};
  const uint16_t base=palette[material<=Launch?material:static_cast<uint8_t>(Water)];
  return shade(base,238+(hash(seed^static_cast<uint32_t>(x*193+z*997))&15));
}
void Isometric::span(int begin,int end,int,int rowX,int count,uint16_t color,uint16_t* out) {
  begin=std::max(begin,rowX);end=std::min(end,rowX+count-1);
  for(int i=begin;i<=end;++i)out[i-rowX]=color;
}

void Isometric::drawTileRow(const Tile& tile,int y,int x,int count,uint16_t* out) const {
  const uint16_t top=topColor(tile.material,tile.cellX,tile.cellZ,seed_);
  const int q=y-tile.y,d=tile.height*HeightScale;
  if(d>0&&q>=0&&q<=d+HalfDepth) {
    const int low=std::max(0,q-d),high=std::min(HalfDepth,q);
    if(low<=high) {
      const int a=tile.x-HalfWidth+(low*HalfWidth+HalfDepth-1)/HalfDepth;
      const int b=tile.x-HalfWidth+high*HalfWidth/HalfDepth;
      const bool seam=(q%HeightScale)==0;
      const uint16_t left=shade(top,seam?126:167),right=shade(top,seam?102:134);
      span(a,b,y,x,count,left,out);
      span(2*tile.x-b,2*tile.x-a,y,x,count,right,out);
      if(a<=b)span(tile.x,tile.x,y,x,count,shade(top,102),out);
    }
  }
  const int dy=std::abs(q);
  if(dy<=HalfDepth) {
    const int half=HalfWidth-dy*HalfWidth/HalfDepth;
    span(tile.x-half,tile.x+half,y,x,count,top,out);
    const uint16_t edge=shade(top,205);
    span(tile.x-half,tile.x-half,y,x,count,edge,out);
    span(tile.x+half,tile.x+half,y,x,count,edge,out);
    // A quiet center rivet belongs to the actual road top, with no scrolling
    // decorative layer that can diverge from the collision geometry.
    if(tile.material==Road&&q==0)span(tile.x-1,tile.x+1,y,x,count,rgb565(239,223,169),out);
    if(targetActive_&&floorCell(targetX_)==tile.cellX&&floorCell(targetZ_)==tile.cellZ&&dy<=3) {
      const int halfTarget=6-dy*2;
      span(tile.x-halfTarget,tile.x-halfTarget,y,x,count,rgb565(255,242,139),out);
      span(tile.x+halfTarget,tile.x+halfTarget,y,x,count,rgb565(255,242,139),out);
    }
  }
  drawObjectsRow(tile,y,x,count,out);
}

void Isometric::drawObjectsRow(const Tile& tile,int y,int x,int count,uint16_t* out) const {
  for(unsigned i=0;i<4;++i) {
    if(floorCell(Relays[i].x)!=tile.cellX||floorCell(Relays[i].z)!=tile.cellZ)continue;
    const bool lit=(relayMask_&(1u<<i))!=0;
    const int base=tile.y-2,head=base-15;
    if(y>=head&&y<=base)span(tile.x-1,tile.x+1,y,x,count,rgb565(49,65,77),out);
    const int dy=std::abs(y-head);
    if(dy<=4) {
      const int radius=4-dy;
      span(tile.x-radius,tile.x+radius,y,x,count,lit?rgb565(121,255,187):rgb565(255,176,79),out);
    }
    if(y==base)span(tile.x-4,tile.x+4,y,x,count,lit?rgb565(88,216,158):rgb565(150,99,60),out);
  }
  if(tile.cellX==floorCell(LaunchX)&&tile.cellZ==floorCell(LaunchZ)) {
    const int dy=std::abs(y-tile.y);
    if(dy<=3) {
      const int half=6-dy*2;
      const uint16_t color=complete_?rgb565(151,255,195):rgb565(173,220,234);
      span(tile.x-half,tile.x-half,y,x,count,color,out);
      span(tile.x+half,tile.x+half,y,x,count,color,out);
    }
  }
  if(floorCell(frameRoverX_)!=tile.cellX||floorCell(frameRoverZ_)!=tile.cellZ)return;
  int px=0,py=0;project(frameRoverX_,frameRoverZ_,frameRoverHeight_,px,py);
  const int dy=y-(py-3);
  if(dy>=-4&&dy<=3) {
    int half=dy<-1?3:(dy<2?5:4);
    uint16_t color=dy<0?rgb565(245,224,176):rgb565(212,125,79);
    if(dy==1)color=rgb565(111,76,69);
    span(px-half,px+half,y,x,count,color,out);
    if(dy==-2)span(px-2,px+2,y,x,count,rgb565(74,137,157),out);
    if(dy==2||dy==3) {
      span(px-5,px-3,y,x,count,rgb565(25,34,46),out);
      span(px+3,px+5,y,x,count,rgb565(25,34,46),out);
    }
  }
}

void Isometric::renderRow(int y,int x,int count,uint16_t* out) const {
  if(!out||count<=0||x<0||y<0||y>=Height||x>=Width||count>Width-x)return;
  const uint16_t sky=rgb565(10+static_cast<unsigned>(y/30),21+static_cast<unsigned>(y/20),39+static_cast<unsigned>(y/12));
  std::fill(out,out+count,sky);
  if(settings_.quality==Quality::Reference) {
    // Scalar reference computes every projected column again for this row.
    // Balanced/Fast reuse the same exact projected columns, without reducing
    // world size, resolution, terrain detail, visibility or material quality.
    for(int depth=0;depth<2*WorldSize-1;++depth)for(int cx=0;cx<WorldSize;++cx) {
      const int cz=depth-cx;if(cz<0||cz>=WorldSize)continue;
      const Tile tile=projectTile(cx,cz);
      if(tile.x+HalfWidth<x||tile.x-HalfWidth>=x+count||tile.y+HalfDepth+tile.height*HeightScale<y||tile.y-24>y)continue;
      drawTileRow(tile,y,x,count,out);
    }
  } else {
    for(unsigned i=0;i<tileCount_;++i) {
      const Tile& tile=tiles_[i];
      if(tile.x+HalfWidth<x||tile.x-HalfWidth>=x+count||tile.y+HalfDepth+tile.height*HeightScale<y||tile.y-24>y)continue;
      drawTileRow(tile,y,x,count,out);
    }
  }
}

Status Isometric::status() const {
  Status result;result.title="Voxel Surveyor";result.seed=seed_;result.ticks=ticks_;
  result.total=4;result.collected=static_cast<uint16_t>((relayMask_&1)+((relayMask_>>1)&1)+((relayMask_>>2)&1)+((relayMask_>>3)&1));
  result.complete=complete_;result.collisions=collisions_;result.grounded=true;
  result.x=state_.x;result.y=state_.ground;result.z=state_.z;
  result.speed=std::sqrt(squared(state_.vx,state_.vz));result.clearance=0;
  result.heading=result.speed>0.01f?std::atan2(state_.vz,state_.vx):0;
  result.objective=complete_?"Mesa surveyed - restart or keep exploring":
      targetBlocked_?"Route blocked - choose solid ground or a ramp":
      relayMask_==15?"Return to the launch pad and survey":
      "Restore 4 relay towers - survey nearby";
  return result;
}

} // namespace tangents::isometric
