#pragma once
#include "../../common/contracts.hpp"
#include <cstddef>
#include <cstdint>
namespace tangents::volumetric {
// A bounded actual 3D occupancy experiment, independent of the three firmware
// games. Camera movement is planar walking; roofs/overhangs are actual voxels.
class Cave {
 public:
  static constexpr int SizeX=20,SizeZ=20,SizeY=8;
  static constexpr int RenderWidth=160,RenderHeight=120;
  static constexpr size_t WorldBytes=SizeX*SizeZ*SizeY/2;
  static constexpr size_t ImageBytes=RenderWidth*RenderHeight;
  struct RayHit {bool hit=false;uint8_t material=0,axis=0,steps=0;int8_t x=0,y=0,z=0;float distance=0;};
  struct Pose {float x=3.5f,z=3.5f,heading=1.57079632679f,pitch=0,speed=0;};
  void reset();
  void tick(const Input&);
  void cancelInput();
  void prepare(float alpha);
  void renderRow(int y,int x,int count,uint16_t*)const;
  uint8_t material(int x,int y,int z)const;
  bool traversable(float x,float z)const;
  RayHit ray(float x,float y,float z,float dx,float dy,float dz)const;
  Status status()const;
  const Pose& pose()const{return state_;}
  uint8_t relayMask()const{return relays_;}
  uint32_t frameSteps()const{return frameSteps_;}
  uint8_t maxRaySteps()const{return maxRaySteps_;}
  uint32_t stateHash()const;
 private:
  uint8_t cells_[WorldBytes]{};
  uint8_t image_[ImageBytes]{};
  uint16_t palette_[256]{};
  Pose state_{},previous_{};
  uint32_t ticks_=0,frameSteps_=0;
  uint16_t collisions_=0;
  uint8_t relays_=0,maxRaySteps_=0;
  bool complete_=false,collisionLast_=false;
  void set(int x,int y,int z,uint8_t material);
  void carve(int x0,int y0,int z0,int x1,int y1,int z1);
  void build();
  void inspect();
  uint8_t rayColor(const RayHit&,float x,float y,float z,float dx,float dy,float dz)const;
};
static_assert(Cave::WorldBytes==1600,"Compact occupancy budget changed");
static_assert(Cave::ImageBytes==19200,"Compact indexed image budget changed");
static_assert(sizeof(Cave)<=24576,"Cave research arena must remain below24KiB");
}
