#pragma once
#include "isometric.hpp"
#include <cmath>
namespace tangents::isometric::fixture {
struct Waypoint { float x,z; bool survey; };
// Ordinary input route: two western causeways and explicit terrace ramps.
inline constexpr Waypoint Route[] = {
  {6.5f,8.5f,true}, {14.5f,8.5f,false}, {17.5f,8.5f,true},
  {17.5f,21.5f,false}, {20.5f,21.5f,false}, {26.5f,21.5f,true},
  {17.5f,21.5f,false}, {17.5f,25.5f,false}, {10.5f,25.5f,false},
  {7.5f,25.5f,true}, {7.5f,20.5f,false}, {7.5f,12.5f,false},
  {7.5f,8.5f,false}, {5.5f,8.5f,false}, {5.5f,5.5f,true}
};
inline constexpr unsigned RouteCount=sizeof(Route)/sizeof(Route[0]);
// Derives only screen-relative controls from public telemetry. Caller owns
// tick/render scheduling, trace recording and timeout checking.
inline Input steer(const Status& state,const Waypoint& waypoint) {
  Input input;
  const float dx=waypoint.x-state.x,dz=waypoint.z-state.z;
  const float distance=std::sqrt(dx*dx+dz*dz);
  if(distance<0.12f) {input.held=Brake;return input;}
  const float magnitude=distance<0.8f?distance/0.8f:1.0f;
  input.x=(dx-dz)/distance*0.7071067811865475f*magnitude;
  input.y=-(dx+dz)/distance*0.7071067811865475f*magnitude;
  return input;
}
inline bool arrived(const Status& state,const Waypoint& waypoint) {
  const float dx=waypoint.x-state.x,dz=waypoint.z-state.z;
  return dx*dx+dz*dz<0.15f*0.15f&&state.speed<0.12f;
}
} // namespace tangents::isometric::fixture

