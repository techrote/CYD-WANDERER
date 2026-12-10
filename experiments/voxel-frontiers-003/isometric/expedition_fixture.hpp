#pragma once
#include "fixture.hpp"
namespace tangents::isometric::fixture {
inline constexpr Waypoint DeltaRoute[]={
  {6.5f,6.5f,false},{6.5f,12.5f,true},{6.5f,6.5f,false},
  {17.5f,6.5f,true},{17.5f,10.5f,false},{27.5f,10.5f,false},{27.5f,11.5f,true},
  {27.5f,26.5f,true},{27.5f,10.5f,false},{16.5f,10.5f,false},{16.5f,26.5f,true},
  {16.5f,24.5f,false},{6.5f,24.5f,false},{6.5f,25.5f,false},{4.5f,25.5f,true},
  {6.5f,25.5f,false},{6.5f,6.5f,false},{5.5f,5.5f,true}
};
inline constexpr Waypoint CrownRoute[]={
  {5.5f,25.5f,false},{6.5f,25.5f,true},{5.5f,22.5f,false},{8.5f,22.5f,false},
  {21.5f,22.5f,false},{21.5f,21.5f,true},{16.5f,22.5f,false},{16.5f,19.5f,false},
  {12.5f,19.5f,false},{12.5f,12.5f,true},{19.5f,12.5f,false},{19.5f,15.5f,false},
  {15.5f,15.5f,true},{19.5f,15.5f,false},{19.5f,19.5f,false},{16.5f,19.5f,false},
  {16.5f,22.5f,false},{8.5f,22.5f,false},{8.5f,8.5f,true},{8.5f,22.5f,false},
  {5.5f,22.5f,false},{5.5f,5.5f,false},{26.5f,5.5f,true},{5.5f,5.5f,true}
};
inline constexpr Waypoint FoundryRoute[]={
  {7.5f,5.5f,false},{7.5f,10.5f,true},{7.5f,7.5f,false},{25.5f,7.5f,true},
  {24.5f,7.5f,false},{24.5f,24.5f,false},{25.5f,24.5f,true},
  {24.5f,24.5f,false},{19.5f,24.5f,false},{19.5f,21.5f,false},{21.5f,21.5f,true},
  {19.5f,21.5f,false},{19.5f,24.5f,false},{7.5f,24.5f,false},{7.5f,25.5f,true},
  {7.5f,20.5f,false},{5.5f,20.5f,true},{7.5f,20.5f,false},{7.5f,7.5f,false},
  {7.5f,5.5f,false},{5.5f,5.5f,true}
};
struct RouteView {const Waypoint* points;unsigned count;};
inline RouteView route(unsigned scene) {
  switch(scene) {
    case 1:return {DeltaRoute,unsigned(sizeof(DeltaRoute)/sizeof(DeltaRoute[0]))};
    case 2:return {CrownRoute,unsigned(sizeof(CrownRoute)/sizeof(CrownRoute[0]))};
    case 3:return {FoundryRoute,unsigned(sizeof(FoundryRoute)/sizeof(FoundryRoute[0]))};
    default:return {Route,RouteCount};
  }
}
} // namespace tangents::isometric::fixture
