#pragma once
#include "cave.hpp"
#include "../../common/input.hpp"
#include <cmath>
namespace tangents::volumetric::fixture {
struct Waypoint{float x,z;bool inspect;};
// Stop beyond each solid beacon's radius-expanded corner before turning away.
// These ordinary control waypoints do not alter geometry or the collision model.
inline constexpr Waypoint Route[]={
 {8.5f,3.5f,false},{10.5f,3.5f,false},{14.5f,3.5f,false},{14.5f,5.5f,true},
 {14.5f,6.75f,false},{15.5f,7.5f,false},{15.5f,13.5f,false},{11.5f,13.5f,false},{11.5f,15.5f,true},
 {11.5f,14.5f,false},{8.5f,14.5f,false},{5.5f,14.5f,false},{2.5f,14.5f,false},{2.5f,8.5f,false},
 {3.5f,5.5f,false},{3.5f,3.5f,true}
};
inline constexpr unsigned RouteCount=sizeof(Route)/sizeof(Route[0]);
inline float wrap(float a){constexpr float pi=3.14159265358979323846f;while(a>pi)a-=2*pi;while(a<-pi)a+=2*pi;return a;}
inline bool arrived(const Status& state,const Waypoint& point){
 const float dx=point.x-state.x,dz=point.z-state.z;
 return dx*dx+dz*dz<.2f*.2f&&std::abs(state.speed)<.01f;
}
inline Input steer(const Status& state,const Waypoint& point){
 Input input;const float dx=point.x-state.x,dz=point.z-state.z,d=std::sqrt(dx*dx+dz*dz);
 const float error=wrap(std::atan2(dx,dz)-state.heading);
 input.x=error>.025f?1.f:(error<-.025f?-1.f:0.f);
 const float stop=.15f+state.speed*state.speed/12.f;
 if(std::abs(error)<.08f&&d>stop)input.y=1;
 else input.held=Brake;
 return input;
}
inline Input routed(InputRouter& router,const Input& desired){
 router.key(Key::Left,desired.x<0);router.key(Key::Right,desired.x>0);
 router.key(Key::Up,desired.y>0);router.key(Key::Down,desired.y<0);
 router.key(Key::Action,(desired.pressed&Action)!=0);
 router.key(Key::Alternate,(desired.pressed&Alternate)!=0);
 router.key(Key::Brake,(desired.held&Brake)!=0);
 router.key(Key::Faster,desired.throttle>0);router.key(Key::Slower,desired.throttle<0);
 return router.consume();
}
}
