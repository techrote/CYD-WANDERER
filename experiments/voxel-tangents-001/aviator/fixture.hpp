#pragma once
#include "aviator.hpp"
#include <cmath>

// Evaluator-only ordinary-input pilot. The game never calls this. It reads the
// same public telemetry shown by the evaluator and sends normal user controls;
// it cannot alter pose, geometry, objective flags, collision or camera authority.
namespace tangents { namespace aviator {
constexpr uint32_t FixtureSeed = 0x12345678u;
inline Input expeditionInput(const Aviator& game) {
    constexpr float Pi=3.14159265358979323846f;
    const auto state=game.status();
    const auto goal=game.gate(game.nextGate());
    float turn=std::atan2(goal.x-state.x,goal.z-state.z)-state.heading;
    while(turn>Pi) turn-=2*Pi;
    while(turn<-Pi) turn+=2*Pi;
    Input input;
    input.x=clamp(turn*2.2f,-1.0f,1.0f);
    input.y=clamp((goal.altitude-state.y)*0.35f,-1.0f,1.0f);
    if(!game.cruiseEnabled()) input.pressed|=Action;
    input.throttle=state.speed>5.5f?-0.1f:0;
    return input;
}
}} // namespace tangents::aviator
