#pragma once
#include "aviator.hpp"
#include <cmath>

// Evaluator-only ordinary-input pilot. The game never calls this. It reads the
// same public telemetry shown by the evaluator and sends normal user controls;
// it cannot alter pose, geometry, objective flags, collision or camera authority.
namespace tangents { namespace aviator {
constexpr uint32_t FixtureSeed = 0x12345678u;
inline Input originalExpeditionInput(const Aviator& game) {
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

// New-sector pilot uses read-only public navigation cues and regular thrust,
// yaw, throttle, cruise and action inputs. This file is evaluator-only; none of
// these functions participate in the game or firmware simulation authority.
inline Input sectorInput(const Aviator& game, bool keyboard=false) {
    constexpr float Pi=3.14159265358979323846f;
    const auto state=game.status();const auto goal=game.guidance();
    if(state.complete) return {};
    const float dx=goal.x-state.x,dz=goal.z-state.z;
    const float distance=std::sqrt(dx*dx+dz*dz);
    float heading=std::atan2(dx,dz);
    float altitude=goal.altitude;
    bool cruise=true;
    const bool landing=goal.kind==Aviator::Challenge::Landing;
    const bool inspect=goal.kind==Aviator::Challenge::Viewpoint;
    const float stopDistance=state.speed*state.speed/24.0f;
    if(inspect&&(distance<3.2f+stopDistance||(!game.cruiseEnabled()&&distance<4.5f))) {
        cruise=false;
        if(distance<4.5f) heading=goal.heading;
    }
    if(landing) {
        if(distance<1.3f+stopDistance||(!game.cruiseEnabled()&&distance<2.8f)) cruise=false;
        altitude=goal.altitude+8;
        if(distance<2.8f&&state.speed<0.6f) altitude=goal.altitude;
    }
    if(goal.kind==Aviator::Challenge::Contour) {
        // The active low trace uses clearance. Approaches to its entry can
        // cross higher terrain and must first gain legitimate altitude.
        altitude=state.y-state.clearance+8.0f;
    }
    if((goal.kind!=Aviator::Challenge::Contour||goal.entry)&&(!landing||distance>3)) {
        // Conservative lookahead based on the same public terrain field, not
        // invisible scripted heights or position repair.
        for(int i=0;i<=6;++i) {
            const float wx=state.x+std::sin(heading)*float(i),wz=state.z+std::cos(heading)*float(i);
            const float safe=float(game.terrainHeight(int(std::floor(wx)),int(std::floor(wz))))+6.f;
            altitude=std::max(altitude,safe);
            if(i<4&&safe>state.y+2.f)cruise=false;
        }
    }
    float turn=heading-state.heading;
    while(turn>Pi) turn-=2*Pi;
    while(turn<-Pi) turn+=2*Pi;
    if(std::fabs(turn)>.9f||(!game.cruiseEnabled()&&std::fabs(turn)>.65f)) cruise=false;
    Input input;
    if(keyboard) {
        const float omega=game.yawSpeed();
        const float predicted=turn-omega*std::fabs(omega)/13.1f;
        input.x=predicted>0.012f?1.f:predicted<-.012f?-1.f:0.f;
        const float vertical=game.verticalSpeed();
        const float futureAltitude=state.y+vertical*std::fabs(vertical)/40.f;
        const float error=altitude-futureAltitude;
        input.y=error>.025f?1.f:error<-.025f?-1.f:0.f;
    } else {
        input.x=clamp(turn*2.2f,-1.f,1.f);
        input.y=clamp((altitude-state.y)*.6f-game.verticalSpeed()*.10f,-1.f,1.f);
    }
    if(game.cruiseEnabled()!=cruise) input.pressed|=Action;
    if(!cruise) input.held|=Brake;
    if(landing&&goal.ready) input.pressed|=Alternate;
    return input;
}

inline Input expeditionInput(const Aviator& game) {
    return game.status().scene<Aviator::OriginalSceneCount?originalExpeditionInput(game):sectorInput(game);
}
inline Input keyboardExpeditionInput(const Aviator& game) {
    if(game.status().scene>=Aviator::OriginalSceneCount) return sectorInput(game,true);
    const auto analog=originalExpeditionInput(game);
    Input in=analog;
    const auto t=game.status().ticks;
    in.x=float((t*73u)%256u<unsigned(std::fabs(analog.x)*256.f))*(analog.x<0?-1.f:1.f);
    in.y=float((t*109u)%256u<unsigned(std::fabs(analog.y)*256.f))*(analog.y<0?-1.f:1.f);
    in.throttle=analog.throttle<0&&t%10==0?-1.f:0.f;
    return in;
}
// A real keyboard edge needs a release tick before the same button can be
// pressed again. The witness records this bounded adapter's delivered input,
// including those releases, rather than silently injecting duplicate edges.
struct KeyboardPilot {
    uint32_t priorPressed=0;
    Input next(const Aviator& game) {
        Input result=keyboardExpeditionInput(game);
        result.pressed&=~priorPressed;
        priorPressed=result.pressed;
        return result;
    }
};
}} // namespace tangents::aviator
