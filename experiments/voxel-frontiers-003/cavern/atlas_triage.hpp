#pragma once
#include "cavern.hpp"
#include <cmath>
namespace tangents::cavern {
struct AtlasMotion {
 Cavern::Pose recent{};
 bool seen=false;
 Cavern::Raster detect(Cavern::Pose p,bool yawInput,bool climbing){
  const bool turn=yawInput||(seen&&(std::fabs(p.heading-recent.heading)>1e-5f||std::fabs(p.pitch-recent.pitch)>1e-5f));
  const bool moving=climbing||std::fabs(p.speed)>1e-5f||(seen&&
    (std::fabs(p.x-recent.x)+std::fabs(p.z-recent.z)+std::fabs(p.feet-recent.feet)>1e-5f));
  recent=p;seen=true;
  return turn?Cavern::Raster::AtlasFixedThird:moving?Cavern::Raster::AtlasFixedHalf:Cavern::Raster::PortraitNative;
 }
};
}
