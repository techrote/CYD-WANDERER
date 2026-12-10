#pragma once
#include "../common/contracts.hpp"
#include <array>
#include <cmath>
namespace tangents::sideworld::frontier_fixtures {
constexpr uint32_t Seed=0x12345678u;
enum class Kind{Walk,Climb,Jump,Action};
struct Step{Kind kind;float target;int direction=1;};
// This route card emits ordinary controls from public status, never writes pose,
// occupancy, objectives or saves. Its secondary route uses the lower return.
struct Pilot {
 std::array<Step,30> route{};unsigned count=0,current=0,local=0,settle=0;bool entered=false;
 void reset(bool lowerReturn=false){*this={};auto add=[&](Kind k,float x=0,int d=1){route[count++]={k,x,d};};
  add(Kind::Walk,89.5f);add(Kind::Climb);add(Kind::Walk,136.5f);add(Kind::Action);
  add(Kind::Walk,275);add(Kind::Walk,331.5f);add(Kind::Climb);add(Kind::Walk,378.5f);add(Kind::Jump);
  add(Kind::Walk,390.5f);add(Kind::Walk,454.5f);add(Kind::Action);add(Kind::Walk,476.5f);
  add(Kind::Walk,383.5f);add(Kind::Climb,0,-1);
  if(lowerReturn){add(Kind::Walk,315);add(Kind::Walk,89.5f);add(Kind::Climb);}
  else {add(Kind::Walk,335.5f);add(Kind::Jump,0,-1);add(Kind::Walk,220.5f);add(Kind::Jump,0,-1);}
  add(Kind::Walk,136.5f);add(Kind::Action);add(Kind::Walk,8);
 }
 Input next(const Status& s){Input in;if(current>=count||s.complete)return in;const auto step=route[current];
  const auto advance=[&](){++current;local=settle=0;entered=false;};
  if(step.kind==Kind::Action){in.pressed=Action;advance();return in;}
  if(step.kind==Kind::Jump){in.x=float(step.direction);if(local++==0)in.pressed=Action;if(local>=101)advance();return in;}
  if(step.kind==Kind::Climb){in.x=float(step.direction);if(!entered){in.pressed=Action;entered=true;}
   if(s.y<=43&&++settle>=20)advance();
   return in;}
  if(settle){if(++settle>=13)advance();return in;}
  const float delta=step.target-s.x;if(std::abs(delta)<=.35f){settle=1;return in;}
  in.x=delta>0?1:-1;return in;
 }
};
}
