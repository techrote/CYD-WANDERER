#include "control_fixture.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <memory>
#include <string>
using namespace tangents;
using aviator::Aviator;
int main(int argc,char**argv) {
    const std::string directory=argc>1?argv[1]:"";
    auto engine=std::make_unique<Engine>();auto cue=std::make_unique<Aviator>();
    unsigned checks=0;
    std::printf("{\"scope\":\"actual Engine.pointer; one contact; ordinary cruise/land taps and steering/descent drags\",\"courses\":[\n");
    for(unsigned scene=Aviator::OriginalSceneCount;scene<Aviator::SceneCount;++scene) {
        assert(engine->select(Mode::Aviator,uint8_t(scene),aviator::FixtureSeed));
        for(unsigned key=0;key<unsigned(Key::Count);++key)engine->key(Key(key),false);
        engine->pointer(false,160,100,true);
        cue->reset(uint8_t(scene),aviator::FixtureSeed);
        aviator::PointerPilot pilot;
        std::ofstream trace;
        if(!directory.empty()){
            trace.open(directory+"/sector-"+std::to_string(scene)+"-pointer.csv");
            assert(trace.good());trace<<"tick,order,down,x,y,advance_us\n";
        }
        unsigned tick=0,cruiseTaps=0,landTaps=0;
        for(;tick<18000&&!engine->status().complete;++tick) {
            const auto delivered=pilot.step(*engine,*cue,trace.is_open()?&trace:nullptr);
            cruiseTaps+=unsigned((delivered.pressed&Action)!=0);
            landTaps+=unsigned((delivered.pressed&Alternate)!=0);
            if(!aviator::sameFlight(engine->status(),cue->status())){
                const auto a=engine->status(),b=cue->status();
                std::fprintf(stderr,"touch mismatch scene=%u tick=%u Engine=(%.6f %.6f %.6f p%u) cue=(%.6f %.6f %.6f p%u)\n",scene,tick,a.x,a.y,a.z,a.collected,b.x,b.y,b.z,b.collected);
                return 2;
            }
            assert(cue->invariant());++checks;
            if(tick%1200==0){
                const auto a=engine->status();
                std::fprintf(stderr,"touch progress scene=%u tick=%u phase=%u pose=%.2f,%.2f,%.2f contacts=%u\n",scene,tick,cue->missionStage(),a.x,a.y,a.z,a.collisions);
            }
        }
        pilot.finish(*engine,cue->status().ticks,trace.is_open()?&trace:nullptr);
        const auto final=engine->status();
        if(!final.complete||!cue->landed()){
            std::fprintf(stderr,"touch route did not finish scene=%u tick=%u phase=%u pose=%.2f,%.2f,%.2f heading=%.4f\n",scene,tick,cue->missionStage(),final.x,final.y,final.z,final.heading);
            return 3;
        }
        assert(final.speed==0&&final.clearance<=3.25f);++checks;
        std::printf("{\"scene\":%u,\"ticks\":%u,\"complete\":true,\"landed\":true,\"cruise_taps\":%u,\"landing_taps\":%u,\"contacts\":%u,\"x\":%.6f,\"y\":%.6f,\"z\":%.6f,\"state_hash\":\"%016llx\",\"trace\":\"sector-%u-pointer.csv\"}%s\n",scene,tick,cruiseTaps,landTaps,final.collisions,double(final.x),double(final.y),double(final.z),(unsigned long long)cue->stateHash(),scene,scene+1==Aviator::SceneCount?"":",");
    }
    std::printf("],\"assertions\":%u,\"physical_touch\":false,\"physical_timing\":false,\"result\":\"PASS\"}\n",checks);
}
