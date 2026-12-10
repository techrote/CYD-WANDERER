#include "control_fixture.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <memory>
#include <string>
using namespace tangents;
using aviator::Aviator;
static Input discoveryKeys(const Aviator& game,const Aviator::Gate& target) {
    constexpr float Pi=3.14159265358979323846f;
    const auto state=game.status();
    const float dx=target.x-state.x,dz=target.z-state.z;
    const float distance=std::sqrt(dx*dx+dz*dz),heading=std::atan2(dx,dz);
    float turn=heading-state.heading;
    while(turn>Pi)turn-=2*Pi;
    while(turn<-Pi)turn+=2*Pi;
    int highest=0;
    const int lookahead=std::min(9,std::max(0,int(distance)));
    for(int i=0;i<=lookahead;++i) {
        const float x=state.x+std::sin(heading)*i,z=state.z+std::cos(heading)*i;
        for(int oz=-1;oz<=1;++oz)for(int ox=-1;ox<=1;++ox)
            highest=std::max(highest,game.terrainHeight(int(std::floor(x+ox/3.f)),int(std::floor(z+oz/3.f))));
    }
    float altitude=std::max(float(target.altitude),float(highest+9));
    bool cruise=std::fabs(turn)<.7f&&state.y>=highest+6;
    if(distance<3.f+state.speed*state.speed/24.f||(!game.cruiseEnabled()&&distance<4.8f))cruise=false;
    if(distance<5.5f)altitude=float(target.altitude);
    const float omega=game.yawSpeed(),predicted=turn-omega*std::fabs(omega)/13.1f;
    const float vertical=game.verticalSpeed(),error=altitude-state.y-vertical*std::fabs(vertical)/40.f;
    Input input;
    input.x=predicted>.012f?1.f:predicted<-.012f?-1.f:0.f;
    input.y=error>.025f?1.f:error<-.025f?-1.f:0.f;
    if(game.cruiseEnabled()!=cruise)input.pressed=Action;
    if(!cruise)input.held=Brake;
    return input;
}
int main(int argc,char**argv) {
    const std::string directory=argc>1?argv[1]:"";
    auto game=std::make_unique<Aviator>();auto engine=std::make_unique<Engine>();
    unsigned checks=0;
    std::printf("{\"scope\":\"ordinary Engine.key campaign followed by physical optional survey spires\",\"routes\":[\n");
    for(unsigned scene=3;scene<Aviator::SceneCount;++scene) {
        assert(engine->select(Mode::Aviator,uint8_t(scene),aviator::FixtureSeed));
        for(unsigned key=0;key<unsigned(Key::Count);++key)engine->key(Key(key),false);
        game->reset(uint8_t(scene),aviator::FixtureSeed);
        aviator::KeyboardPilot primary;
        unsigned primaryTicks=0;
        for(;primaryTicks<12000&&!game->status().complete;++primaryTicks){
            const auto input=primary.next(*game);
            aviator::deliverKeys(*engine,input);engine->advance(16667);game->tick(input);
            assert(aviator::sameFlight(engine->status(),game->status())&&game->invariant());++checks;
        }
        assert(game->status().complete&&game->landed());
        aviator::deliverKeys(*engine,{});
        std::ofstream trace;
        if(!directory.empty()){
            trace.open(directory+"/sector-"+std::to_string(scene)+"-optional-keys.csv");assert(trace.good());
            trace<<"tick,beacon,x,y,throttle,held,pressed\n";
        }
        uint32_t prior=0;unsigned extraTicks=0;
        for(unsigned beacon=0;beacon<Aviator::DiscoveryCount;++beacon) {
            const auto target=game->discovery(beacon);
            const int center=game->terrainHeight(target.x,target.z);
            const int side=game->terrainHeight(target.x+1,target.z);
            assert(center==side+6&&game->terrainMaterial(target.x,target.z)==4);++checks;
            unsigned tick=0;
            for(;tick<15000&&!(game->optionalDiscoveries()&(1u<<beacon));++tick){
                auto input=discoveryKeys(*game,target);
                input.pressed&=~prior;prior=input.pressed;
                if(trace.is_open())trace<<game->status().ticks<<','<<beacon<<','<<input.x<<','<<input.y<<','<<input.throttle<<','<<input.held<<','<<input.pressed<<'\n';
                aviator::deliverKeys(*engine,input);engine->advance(16667);game->tick(input);
                assert(aviator::sameFlight(engine->status(),game->status())&&game->invariant());++checks;++extraTicks;
            }
            if(!(game->optionalDiscoveries()&(1u<<beacon))){
                const auto status=game->status();
                std::fprintf(stderr,"discovery failed scene=%u beacon=%u at %.3f,%.3f,%.3f target=%d,%d,%d heading=%.3f\n",scene,beacon,status.x,status.y,status.z,target.x,target.altitude,target.z,status.heading);
                return 2;
            }
        }
        assert(game->optionalDiscoveries()==3&&game->status().complete);++checks;
        std::printf("{\"scene\":%u,\"primary_ticks\":%u,\"optional_ticks\":%u,\"discovery_mask\":%u,\"contacts\":%u,\"controller\":\"Engine.key\",\"trace\":\"sector-%u-optional-keys.csv\"}%s\n",scene,primaryTicks,extraTicks,game->optionalDiscoveries(),game->status().collisions,scene,scene+1==Aviator::SceneCount?"":",");
    }
    std::printf("],\"assertions\":%u,\"physical_timing\":false,\"result\":\"PASS\"}\n",checks);
}
