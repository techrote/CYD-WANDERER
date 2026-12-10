#include "control_fixture.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>
using namespace tangents;
using aviator::Aviator;
static void step(Engine& engine,Aviator& game,const Input& input) {
    // Exactly three frames per 50,000 microseconds. Constant 16,667 would
    // eventually produce a second simulation step after 50,000 calls.
    const uint32_t elapsed=game.status().ticks%3==2?16666:16667;
    aviator::deliverKeys(engine,input);engine.advance(elapsed);game.tick(input);
    if(!aviator::sameFlight(engine.status(),game.status())){
        std::fprintf(stderr,"prolonged route controller mismatch at tick %u\n",game.status().ticks);
        std::abort();
    }
    assert(game.invariant());
}
int main() {
    auto game=std::make_unique<Aviator>();auto engine=std::make_unique<Engine>();
    game->reset(3,aviator::FixtureSeed);
    assert(engine->select(Mode::Aviator,3,aviator::FixtureSeed));
    aviator::KeyboardPilot entry;
    unsigned arrival=0;
    for(;arrival<3000&&!game->contourArmed();++arrival)step(*engine,*game,entry.next(*game));
    assert(game->contourArmed()&&game->missionStage()==0);
    Input stop;stop.held=Brake;stop.throttle=-1;
    if(game->cruiseEnabled())stop.pressed=Action;
    step(*engine,*game,stop);stop.pressed=0;
    for(unsigned tick=0;tick<180;++tick)step(*engine,*game,stop);
    assert(!game->cruiseEnabled()&&game->selectedSpeed()==1.f&&game->contourArmed());
    const auto origin=game->status();
    Input spin;spin.x=1;spin.pressed=Action;step(*engine,*game,spin);spin.pressed=0;
    const uint32_t limit=uint32_t(game->gate(0).lengthQ8)*256;
    float maximumExcursion=0;
    unsigned checks=0;
    for(unsigned tick=0;tick<70000;++tick) {
        step(*engine,*game,spin);
        assert(game->contourArmed()&&game->missionStage()==0&&game->status().collected==0);
        assert(game->contourDistanceQ16()<=limit);++checks;
        const auto state=game->status();
        const float dx=state.x-origin.x,dz=state.z-origin.z;
        maximumExcursion=std::max(maximumExcursion,std::sqrt(dx*dx+dz*dz));
        if(tick%20000==0)
            std::fprintf(stderr,"prolonged contour tick=%u distance_q16=%u cap=%u hold=%u excursion=%.3f\n",tick,game->contourDistanceQ16(),limit,game->missionHoldTicks(),maximumExcursion);
    }
    assert(game->contourDistanceQ16()==limit&&game->missionHoldTicks()==65535);
    assert(maximumExcursion>.5f&&maximumExcursion<5.f);
    assert(game->status().collisions==0);
    // Having spent time circling is insufficient for completion. The ordinary
    // pilot must still travel down the actual segment and finish the route.
    aviator::KeyboardPilot finish;
    unsigned remaining=0;
    for(;remaining<40000&&!game->status().complete;++remaining)step(*engine,*game,finish.next(*game));
    if(!game->status().complete){
        const auto state=game->status();
        std::fprintf(stderr,"prolonged contour recovery incomplete stage=%u pose=%.3f %.3f %.3f\n",game->missionStage(),state.x,state.y,state.z);
        return 2;
    }
    assert(game->landed());
    std::printf("{\"scope\":\"ordinary Engine.key entry, hover throttle reduction, 70000 ticks of real one-cell/s circling, then full campaign completion\",\"arrival_ticks\":%u,\"circling_ticks\":70000,\"assertions\":%u,\"distance_cap_q16\":%u,\"hold_timer_saturated_at\":65535,\"maximum_excursion\":%.6f,\"remaining_campaign_ticks\":%u,\"complete\":true,\"landed\":true,\"contacts\":%u,\"physical_timing\":false,\"result\":\"PASS\"}\n",arrival,checks,limit,maximumExcursion,remaining,game->status().collisions);
}
