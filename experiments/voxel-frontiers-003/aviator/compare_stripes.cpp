#define tangents retained002
#include "retained002-aviator.hpp"
#undef tangents
#include "fixture.hpp"
#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <memory>
#include <string>

using Clock=std::chrono::steady_clock;
using Pixels=std::array<uint16_t,320*240>;
template<class Game> double prepare(Game& game) {
    auto began=Clock::now();game.prepare(.5f,{});
    return std::chrono::duration<double,std::micro>(Clock::now()-began).count();
}
template<class Game> double rows(Game& game,Pixels& out) {
    auto began=Clock::now();
    for(int y=0;y<240;++y)game.renderRow(y,0,320,out.data()+y*320);
    return std::chrono::duration<double,std::micro>(Clock::now()-began).count();
}
uint64_t hash(const Pixels& out){uint64_t h=1469598103934665603ull;for(auto x:out){h^=x;h*=1099511628211ull;}return h;}
int main(int argc,char**argv){
    assert(argc==2);std::ofstream csv(argv[1]);assert(csv.good());
    csv<<"scene,frame,order,implementation,prepare_us,rows_us,total_us,pixel_hash,samples,spans,pixels,travel_cells,camera_changed,complete\n";
    auto old=std::make_unique<retained002::aviator::Aviator>();
    auto now=std::make_unique<tangents::aviator::Aviator>();
    auto oldPixels=std::make_unique<Pixels>(),newPixels=std::make_unique<Pixels>();
    uint64_t frames=0,records=0,travelling=0,stationary=0;
    for(unsigned scene=0;scene<8;++scene){
        old->reset(uint8_t(scene),tangents::aviator::FixtureSeed);now->reset(uint8_t(scene),tangents::aviator::FixtureSeed);
        for(unsigned frame=0;frame<200;++frame){
            const auto previous=now->status();
            for(unsigned step=0;step<24;++step){
                const auto input=tangents::aviator::expeditionInput(*now);
                retained002::Input copied;copied.x=input.x;copied.y=input.y;copied.throttle=input.throttle;
                copied.held=input.held;copied.pressed=input.pressed;
                old->tick(copied);now->tick(input);
            }
            assert(old->stateHash()==now->stateHash());
            const auto state=now->status();
            const double distance=std::sqrt(std::pow(state.x-previous.x,2)+std::pow(state.y-previous.y,2)+std::pow(state.z-previous.z,2));
            const bool camera=distance>0||state.heading!=previous.heading||state.pitch!=previous.pitch;
            for(unsigned order=0;order<4;++order){
                // Reverse ABBA to BAAB on every following matched frame.
                const bool candidate=(order==1||order==2)^(frame%2!=0);
                double p=0,r=0;
                if(candidate){p=prepare(*now);r=rows(*now,*newPixels);assert(now->projectionBoundsValid());}
                else{p=prepare(*old);r=rows(*old,*oldPixels);assert(old->projectionBoundsValid());}
                const auto a=old->counters();const auto b=now->counters();
                if(order==3){assert(*oldPixels==*newPixels);assert(a.terrainSamples==b.terrainSamples&&a.spans==b.spans&&a.pixels==b.pixels);++frames;}
                if(frame>=8){
                    const auto h=hash(candidate?*newPixels:*oldPixels);
                    const auto w=candidate?b.terrainSamples:a.terrainSamples;
                    csv<<scene<<','<<frame-8<<','<<order<<','<<(candidate?"candidate":"retained002")<<','<<p<<','<<r<<','<<p+r<<','<<h<<','<<w<<','<<(candidate?b.spans:a.spans)<<','<<(candidate?b.pixels:a.pixels)<<','<<distance<<','<<camera<<','<<state.complete<<'\n';++records;
                }
            }
            assert(old->stateHash()==now->stateHash());
            if(frame>=8){if(distance>0)++travelling;else ++stationary;}
        }
    }
    std::printf("{\"status\":\"PASS\",\"exact_frames\":%llu,\"timing_records\":%llu,\"travel_frames\":%llu,\"stationary_frames\":%llu,\"retained_mode_bytes\":%zu,\"candidate_mode_bytes\":%zu,\"physical_timing\":false}\n",(unsigned long long)frames,(unsigned long long)records,(unsigned long long)travelling,(unsigned long long)stationary,sizeof(*old),sizeof(*now));
}
