#pragma once
#include "cavern.hpp"
#include <cmath>
#include <cstdint>
namespace tangents::cavern {
struct AtlasTierLease {
 using Raster=Cavern::Raster;
 static constexpr uint32_t TurnHoldMs=85, NativeSettleMs=200;
 bool motionSeen=false, turnSeen=false, needBridge=false, active=false;
 uint32_t motionMs=0, turnMs=0;
 constexpr Raster select(uint32_t now,bool turn,bool moving,bool touchLease=false){
  active=turn||moving;
  if(turn){turnMs=now;turnSeen=true;}
  if(active){motionMs=now;motionSeen=true;needBridge=true;}
  if(turnSeen&&uint32_t(now-turnMs)<TurnHoldMs)return Raster::AtlasFixedThird;
  turnSeen=false;
  if(needBridge||touchLease||(motionSeen&&uint32_t(now-motionMs)<NativeSettleMs))return Raster::AtlasFixedHalf;
  motionSeen=false;
  return Raster::PortraitNative;
 }
 constexpr bool completed(Raster r){
  if(!active&&r==Raster::AtlasFixedHalf)needBridge=false;
  return !needBridge;
 }
};
struct AtlasMotion {
 Cavern::Pose recent{};
 bool seen=false;
 AtlasTierLease lease;
 Cavern::Raster detect(Cavern::Pose p,bool yawInput,bool climbing,uint32_t now,bool touchLease=false){
  const bool turn=yawInput||(seen&&(std::fabs(p.heading-recent.heading)>1e-5f||std::fabs(p.pitch-recent.pitch)>1e-5f));
  const bool moving=climbing||std::fabs(p.speed)>1e-5f||(seen&&
    (std::fabs(p.x-recent.x)+std::fabs(p.z-recent.z)+std::fabs(p.feet-recent.feet)>1e-5f));
  recent=p;seen=true;
  return lease.select(now,turn,moving,touchLease);
 }
};
constexpr bool atlasLeaseRegression(){
 using R=Cavern::Raster;
 AtlasTierLease a,b,late;
 return a.select(5,false,false)==R::PortraitNative&&
  a.select(6,false,true)==R::AtlasFixedHalf&&
  a.select(7,true,true)==R::AtlasFixedThird&&
  a.select(91,false,false)==R::AtlasFixedThird&&
  a.select(92,false,false)==R::AtlasFixedHalf&&a.completed(R::AtlasFixedHalf)&&
  a.select(206,false,false)==R::AtlasFixedHalf&&
  a.select(207,false,false)==R::PortraitNative&&
  a.select(208,false,false,true)==R::AtlasFixedHalf&&
  a.select(209,true,false,true)==R::AtlasFixedThird&&
  b.select(0xfffffff0u,true,false)==R::AtlasFixedThird&&
  b.select(68u,false,false)==R::AtlasFixedThird&&
  b.select(69u,false,false)==R::AtlasFixedHalf&&b.completed(R::AtlasFixedHalf)&&
  b.select(184u,false,false)==R::PortraitNative&&
  late.select(1,true,true)==R::AtlasFixedThird&&
  late.select(800,false,false)==R::AtlasFixedHalf&&
  late.select(900,false,false)==R::AtlasFixedHalf&&late.completed(R::AtlasFixedHalf)&&
  late.select(901,false,false)==R::PortraitNative;
}
static_assert(atlasLeaseRegression(),"Atlas settle thresholds, priorities and wraparound");
}
