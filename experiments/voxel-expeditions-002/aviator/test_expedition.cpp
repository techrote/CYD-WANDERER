#include "aviator.hpp"
#include "fixture.hpp"
#include "../common/engine.hpp"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <limits>
#include <memory>
#include <string>

using namespace tangents;
using aviator::Aviator;
static unsigned checks=0;
#define CHECK(c) do { if(!(c)){std::fprintf(stderr,"check failed %s:%d: %s\n",__FILE__,__LINE__,#c);std::abort();}++checks; } while(false)
static void clearKeys(Engine& engine) {
    for(unsigned key=0;key<unsigned(Key::Count);++key) engine.key(Key(key),false);
}
static void setKeys(Engine& e,const Input& i) {
    e.key(Key::Left,i.x<0);e.key(Key::Right,i.x>0);
    e.key(Key::Up,i.y>0);e.key(Key::Down,i.y<0);
    e.key(Key::Faster,i.throttle>0);e.key(Key::Slower,i.throttle<0);
    e.key(Key::Action,(i.pressed&Action)!=0);e.key(Key::Alternate,(i.pressed&Alternate)!=0);
    e.key(Key::Brake,(i.held&Brake)!=0);
}
static void clearanceWitness(const Aviator& game) {
    const auto s=game.status();int ground=0;
    for(int z=int(std::floor(s.z-1./3));z<=int(std::floor(s.z+1./3));++z)
        for(int x=int(std::floor(s.x-1./3));x<=int(std::floor(s.x+1./3));++x)
            ground=std::max(ground,game.terrainHeight(x,z));
    CHECK(s.y+.0001f>=ground+3);CHECK(game.invariant());
}
static uint64_t hashFrame(Aviator& game,Quality quality) {
    RenderSettings settings;settings.quality=quality;game.prepare(.375f,settings);
    std::array<uint16_t,Width> row{};uint64_t hash=1469598103934665603ull;
    for(int y=0;y<Height;++y){game.renderRow(y,0,Width,row.data());for(auto p:row){hash^=p;hash*=1099511628211ull;}}
    return hash;
}
int main(int argc,char**argv) {
    const std::string output=argc>1?argv[1]:"";
    auto game=std::make_unique<Aviator>();auto engine=std::make_unique<Engine>();
    std::printf("{\n  \"scope\": \"actual Engine.key and InputRouter at fixed 60 Hz; read-only cue pilot\",\n  \"courses\": [\n");
    for(unsigned scene=3;scene<Aviator::SceneCount;++scene) {
        game->reset(uint8_t(scene),aviator::FixtureSeed);
        CHECK(engine->select(Mode::Aviator,uint8_t(scene),aviator::FixtureSeed));clearKeys(*engine);
        std::ofstream trace;
        if(!output.empty()) {trace.open(output+"/sector-"+std::to_string(scene)+"-keys.csv");CHECK(trace.good());trace<<"tick,x,y,throttle,held,pressed\n";}
        aviator::KeyboardPilot keyPilot;
        unsigned phases=0,previousStage=0,contourTicks=0,viewTicks=0,landingTicks=0;
        unsigned tick=0;
        for(;tick<12000&&!game->status().complete;++tick) {
            Input i=keyPilot.next(*game);
            if(trace.is_open())trace<<tick<<','<<i.x<<','<<i.y<<','<<i.throttle<<','<<i.held<<','<<i.pressed<<'\n';
            CHECK(i.x==-1||i.x==0||i.x==1);CHECK(i.y==-1||i.y==0||i.y==1);
            setKeys(*engine,i);engine->advance(16667);game->tick(i);
            const auto a=game->status(),b=engine->status();
            if(!(a.x==b.x&&a.y==b.y&&a.z==b.z&&a.heading==b.heading&&a.complete==b.complete&&a.collected==b.collected))
                std::fprintf(stderr,"diverge scene %u tick %u input %f,%f held%u pressed%u: core %.5f %.5f %.5f h%.5f progress%u; engine %.5f %.5f %.5f h%.5f progress%u ticks%u/%u\n",scene,tick,i.x,i.y,i.held,i.pressed,a.x,a.y,a.z,a.heading,a.collected,b.x,b.y,b.z,b.heading,b.collected,a.ticks,b.ticks);
            CHECK(a.x==b.x&&a.y==b.y&&a.z==b.z&&a.heading==b.heading&&a.complete==b.complete&&a.collected==b.collected);
            clearanceWitness(*game);
            if(game->nextGate()!=previousStage){++phases;previousStage=game->nextGate();}
            const auto guide=game->guidance();
            if(guide.kind==Aviator::Challenge::Contour&&game->contourArmed())++contourTicks;
            if(guide.kind==Aviator::Challenge::Viewpoint&&guide.holdTicks)++viewTicks;
            if(guide.kind==Aviator::Challenge::Landing&&guide.holdTicks)++landingTicks;
            if(tick%151==0) {
                const auto state=game->stateHash();
                CHECK(hashFrame(*game,Quality::Reference)==hashFrame(*game,Quality::Balanced));
                CHECK(game->stateHash()==state&&game->projectionBoundsValid());
            }
        }
        CHECK(game->status().complete&&engine->status().complete);CHECK(game->landed());
        CHECK(phases==4&&contourTicks>=240&&viewTicks>=80&&landingTicks>=40);
        CHECK(game->status().collisions==0);
        const auto land=game->status();CHECK(land.clearance<=3.25&&land.speed==0);
        // Genuine landing is not a fly-through: high transit/early action did
        // not mark completion, and the final altitude is the map surface + 3.
        CHECK(std::fabs(land.y-game->terrainHeight(int(land.x),int(land.z))-3)<.26f);
        Input up;up.y=1;game->tick(up);CHECK(!game->landed());
        for(int t=0;t<60;++t)game->tick(up);
        CHECK(game->status().y>land.y+5);
        std::printf("    {\"scene\":%u,\"ticks\":%u,\"contour_ticks\":%u,\"viewpoint_ticks\":%u,\"stable_landing_ticks\":%u,\"contacts\":0,\"controller\":\"Engine.key\",\"trace\":\"sector-%u-keys.csv\"}%s\n",scene,tick,contourTicks,viewTicks,landingTicks,scene,scene+1==Aviator::SceneCount?"":",");
    }
    // Early LAND/action at departure cannot award an objective or move position.
    game->reset(3,aviator::FixtureSeed);game->cancelInput();const auto start=game->status();
    Input land;land.pressed=Alternate;game->tick(land);
    CHECK(game->status().collected==0&&!game->landed());CHECK(game->status().x==start.x&&game->status().z==start.z);
    // Very low yaw crosses the old integer dead-band, smoothly and without roll.
    Input slow;slow.x=1.f/256;
    const auto heading=game->status().heading;
    for(int t=0;t<300;++t)game->tick(slow);
    CHECK(game->status().heading!=heading&&game->invariant());
    // Wrong terrain coordinates are conservative and seed reset deterministic.
    CHECK(game->terrainHeight(std::numeric_limits<int>::min(),0)==96);
    const auto first=game->worldHash();game->reset(3,aviator::FixtureSeed);CHECK(game->worldHash()==first);
    // A contour cannot be bypassed by climbing through its horizontal corridor.
    Input high;high.y=1;for(int t=0;t<400;++t)game->tick(high);
    CHECK(game->status().collected==0&&!game->contourArmed());
    std::printf("  ],\n  \"assertions\":%u,\n  \"mode_bytes\":%zu,\n  \"world_bytes\":%d,\n  \"indexed_bytes\":%d,\n  \"physical_timing\":false,\n  \"result\":\"PASS\"\n}\n",checks,sizeof(Aviator),Aviator::WorldBytes,Aviator::IndexedBytes);
}
