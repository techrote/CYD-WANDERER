#pragma once
#include "candidate/common/contracts.hpp"
#include <array>
#include <cmath>
namespace tangents::cavern::fixtures {
enum class Kind{Walk,Action,Ladder};struct Step{Kind kind;float x=0,z=0;};
struct Pilot {
 std::array<Step,48> route{};unsigned count=0,current=0,settle=0,local=0;bool entered=false;
 void reset(bool explore=true,bool lowerFirst=false,bool crownReturn=false){*this={};const auto walk=[&](float x,float z){route[count++]={Kind::Walk,x,z};};const auto act=[&](){route[count++]={Kind::Action};};const auto ladder=[&](){route[count++]={Kind::Ladder};};
  if(lowerFirst){walk(8.5f,6.5f);walk(17.5f,6.5f);walk(21.5f,8.5f);walk(21.5f,11.2f);act();walk(23,13.5f);walk(25.5f,13.5f);walk(25.5f,11.5f);ladder();walk(26.2f,9.5f);walk(26.2f,8.5f);act();}
  else {walk(8.5f,5.5f);walk(8.5f,7.5f);ladder();walk(11.5f,8.5f);walk(22.5f,8.5f);walk(26.2f,8.5f);act();}
  walk(25.5f,9.5f);walk(25.5f,11.5f);ladder();walk(25.5f,13.5f);walk(21.5f,13.7f);act();
  walk(25.5f,13.7f);walk(26.5f,13.7f);walk(26.5f,21.5f);walk(27.5f,24.2f);act();
  if(crownReturn){
   walk(25.5f,23.5f);ladder();walk(25.5f,25.5f);walk(22.5f,25.5f);
   walk(20.5f,25.5f);walk(16.5f,25.5f);walk(11.5f,25.5f);walk(11.5f,20.5f);
   walk(10.5f,20.5f);walk(10.5f,14.5f);walk(10.5f,10.5f);walk(8.5f,9.5f);
   walk(8.5f,7.5f);ladder();walk(8.5f,5.5f);walk(4.5f,4.5f);act();return;
  }
  if(explore){walk(25.5f,23.5f);ladder();walk(25.5f,25.5f);walk(22.5f,25.5f);walk(25.5f,25.5f);walk(25.5f,23.5f);ladder();walk(25.5f,25.5f);}
  else walk(26.5f,25.5f);
  walk(21.5f,25.5f);walk(4.5f,25.5f);walk(4.5f,14.5f);walk(4.5f,4.5f);act();
 }
 Input next(const Status& s,bool climbing){Input in;if(current>=count||s.complete)return in;
  const auto advance=[&](){++current;settle=local=0;entered=false;};const auto step=route[current];
  if(step.kind==Kind::Action){in.pressed=Action;advance();return in;}
  if(step.kind==Kind::Ladder){if(!entered){in.pressed=Action;entered=true;}else if(!climbing&&++local>=8)advance();return in;}
  if(settle){if(++settle>=20)advance();return in;}
  const float dx=step.x-s.x,dz=step.z-s.z,d=std::sqrt(dx*dx+dz*dz);
  if(d<.22f){settle=1;return in;}
  float angle=std::atan2(dx,dz)-s.heading;while(angle>3.14159265f)angle-=6.2831853f;while(angle< -3.14159265f)angle+=6.2831853f;
  in.x=angle>.02f?1:angle<-.02f?-1:0;in.y=std::abs(angle)<.13f?1:0;return in;
 }
};
}
