#pragma once
#include "../common/contracts.hpp"
#include "visions/compute.h"
#include <cstddef>
#include <cstdint>
namespace tangents::cavern {
class Cavern {
 struct RayOrigin {int cell[3];float low[3],high[3];uint8_t material;};
public:
 static constexpr int SizeX=32,SizeZ=32,SizeY=12;
 static constexpr int RenderWidth=160,RenderHeight=120;
 static constexpr size_t WorldBytes=SizeX*SizeZ*SizeY/2,ImageBytes=RenderWidth*RenderHeight,SaveBytes=64;
 enum Surface : uint8_t { SurfaceNone=0, SurfaceMasks=1, SurfaceLamps=2, SurfaceAccent=4 };
 struct Pose {float x=4.5f,z=4.5f,feet=1,heading=1.57079632679f,pitch=0,speed=0;};
 struct RayHit {bool hit=false;uint8_t material=0,axis=0,steps=0;int8_t x=0,y=0,z=0;float distance=0;};
 void reset();void tick(const Input&);void cancelInput();
 // Optional acquisition-only service after every four completed internal rows.
 // No render/simulation state may be mutated by the callback. Session fences
 // production mutation for the whole prepare/present lifetime.
 // Caller-owned lifetime, under Session's mutation fence. Only the cursor
 // changes after startProjection; one frame's camera and settings are frozen.
#if defined(CAVERN_PROJECTION_DIAGNOSTIC)
 using ProbeClock=uint32_t(*)();
 struct ProbeTotals{uint32_t count=0,rayCycles=0,shadeCycles=0,readCycles=0;};
 void profile(ProbeClock read,unsigned phase){probeClock_=read;probePhase_=uint8_t(phase&31u);}
 const ProbeTotals& probeTotals()const{return probeTotals_;}
#endif
 class Projection {
  friend class Cavern;
  const Cavern* owner_=nullptr;
  RayOrigin origin_{};
  float x_=0,eye_=0,z_=0,sh_=0,ch_=0,sp_=0,cp_=0;
  unsigned next_=0,quantum_=4;
  bool valid_=false,flat_=false,vertexLight_=false,cache_=true;
  uint8_t surface_=SurfaceNone;
#if defined(CAVERN_PROJECTION_DIAGNOSTIC)
  uint8_t probePhase_=0;
  ProbeClock probeClock_=nullptr;
#endif
  void (*service_)(void*)=nullptr;
  void* context_=nullptr;
  visions::ComputeExecutor* compute_=nullptr;
 public:
  unsigned readyRows()const{return next_;}
 };
 void startProjection(Projection&,float,void (*)(void*),void*,bool,visions::ComputeExecutor*,bool,bool,unsigned,uint8_t surface=SurfaceNone);
 void projectThrough(Projection&,unsigned internalEnd);
 void prepare(float alpha,void (*service)(void*)=nullptr,void* context=nullptr,bool flatFaces=false,visions::ComputeExecutor* compute=nullptr,bool vertexLight=false,bool cornerCache=true,unsigned jobRows=4,uint8_t surface=SurfaceNone);
 void renderRow(int y,int x,int count,uint16_t*)const;
 uint8_t material(int x,int y,int z)const;
 bool traversable(float x,float feet,float z,bool requireSupport=true)const;
 RayHit ray(float x,float y,float z,float dx,float dy,float dz)const;
 Status status()const;const Pose& pose()const{return state_;}
 uint8_t restored()const{return restored_;}uint8_t discoveries()const{return discoveries_;}
 bool climbing()const{return climbDirection_==1||climbDirection_==-1;}
 int suspendedClimbDirection()const{return climbDirection_==2?1:climbDirection_==-2?-1:0;}
 float cruiseSpeed()const{return cruise_;}
 void cruiseSpeed(float);uint32_t stateHash()const;uint32_t revision()const{return revision_;}
 uint32_t frameSteps()const{return frameSteps_;}uint8_t maxRaySteps()const{return maxRaySteps_;}
 bool exportProgress(uint8_t*,size_t)const;bool importProgress(const uint8_t*,size_t);
private:
 struct RayY {float delta,next;int step;};
 RayHit rayPrepared(const RayOrigin&,const RayY&,float,float)const;
 // One bit per corner, generated from current packed geometry only before
 // an opt-in lighting frame; frozen for both projection lanes thereafter.
 static constexpr int CornerX=SizeX+1,CornerY=SizeY+1,CornerZ=SizeZ+1;
 static constexpr size_t OcclusionBytes=(CornerX*CornerY*CornerZ+7)/8;
 uint8_t cornerOcclusion_[OcclusionBytes]{};bool cornerOcclusionDirty_=true;
 void bakeOcclusion();
 int cornerOcclusion(const int (&p)[3])const;
 uint8_t shadeSurfaceVertexLit(const RayHit&,float,float,float,float,float,float,bool,uint8_t)const;
 uint8_t cells_[WorldBytes]{},image_[ImageBytes]{};uint16_t palette_[256]{},accentPalette_[256]{};
 bool accentFrame_=false;
#if defined(CAVERN_PROJECTION_DIAGNOSTIC)
 ProbeClock probeClock_=nullptr;
 uint8_t probePhase_=0;
 ProbeTotals probeTotals_{};
#endif
 Pose state_{},previous_{};float cruise_=2.1f;
 uint32_t ticks_=0,revision_=0,frameSteps_=0;uint16_t collisions_=0;
 uint8_t restored_=0,discoveries_=0,checkpoint_=0,maxRaySteps_=0;
 // ±1 is active, ±2 is suspended intent awaiting a fresh action, 0 is idle.
 int8_t climbDirection_=0,ladder_=-1;bool complete_=false,collisionLast_=false;
 void set(int,int,int,uint8_t);void carve(int,int,int,int,int,int);void build();void inspect(const Input&);
 int nearLadder(float,float)const;void recover();uint8_t rayColor(const RayHit&,float,float,float,float,float,float)const;
};
static_assert(Cavern::WorldBytes==6144,"32x32x12 packed volume budget");
static_assert(Cavern::ImageBytes==19200,"One indexed 160x120 research image");
static_assert(sizeof(Cavern)<=28672,"Bounded 28KiB cavern research arena");
}
