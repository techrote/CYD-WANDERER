#include "aviator.hpp"
#include "fixture.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <limits>
#include <memory>
#include <new>
#include <string>
#include <vector>

using tangents::aviator::Aviator;
using namespace tangents;
static unsigned allocations=0;
void* operator new(std::size_t n) { ++allocations; if(auto p=std::malloc(n)) return p; throw std::bad_alloc(); }
void* operator new[](std::size_t n) { ++allocations; if(auto p=std::malloc(n)) return p; throw std::bad_alloc(); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p,std::size_t) noexcept { std::free(p); }
void operator delete[](void* p,std::size_t) noexcept { std::free(p); }

static uint64_t frameHash(Aviator& game, Quality quality) {
    RenderSettings settings; settings.quality=quality;
    game.prepare(0.5f,settings);
    assert(game.projectionBoundsValid());
    std::array<uint16_t,Width> row{};
    uint64_t hash=1469598103934665603ull;
    for(int y=0;y<Height;++y) {
        game.renderRow(y,0,Width,row.data());
        for(uint16_t p:row) { hash^=p&255; hash*=1099511628211ull; hash^=p>>8;hash*=1099511628211ull; }
    }
    return hash;
}
static void capture(Aviator& game,const std::string& path) {
    game.prepare(1.0f,{});
    assert(game.projectionBoundsValid());
    std::ofstream out(path,std::ios::binary); assert(out.good());
    out<<"P6\n320 240\n255\n";
    std::array<uint16_t,Width> row{};
    for(int y=0;y<Height;++y) {
        game.renderRow(y,0,Width,row.data());
        for(auto p:row) { const char rgb[3]={char(((p>>11)&31)*255/31),char(((p>>5)&63)*255/63),char((p&31)*255/31)}; out.write(rgb,3); }
    }
}
static Input pilot(const Aviator& game) {
    return tangents::aviator::expeditionInput(game);
}

int main(int argc,char** argv) {
    const std::string output=argc>1?argv[1]:"";
    auto game=std::make_unique<Aviator>();
    auto replay=std::make_unique<Aviator>();
    unsigned checks=0;
    uint64_t worlds[Aviator::SceneCount]={},frames[Aviator::SceneCount]={};
    std::printf("{\n  \"object_bytes\": %zu,\n  \"world_bytes\": %d,\n  \"indexed_bytes\": %d,\n",sizeof(Aviator),Aviator::WorldBytes,Aviator::IndexedBytes);
    std::printf("  \"courses\": [\n");
    for(unsigned scene=0;scene<Aviator::SceneCount;++scene) {
        game->reset(uint8_t(scene),0x12345678);
        replay->reset(uint8_t(scene),0x12345678);
        worlds[scene]=game->worldHash();
        assert(game->invariant());++checks;
        assert(game->stateHash()==replay->stateHash());++checks;
        assert(game->terrainHeight(-1,0)==96&&game->terrainHeight(128,0)==96&&game->terrainHeight(0,-1)==96);++checks;
        if(!output.empty()) capture(*game,output+"/aviator-"+std::to_string(scene)+"-opening.ppm");
        const uint64_t before=game->stateHash();
        frames[scene]=frameHash(*game,Quality::Reference);
        assert(frames[scene]==frameHash(*game,Quality::Balanced));++checks;
        assert(before==game->stateHash());++checks;

        std::array<uint16_t,Width+2> full{},split{};
        for(int y=0;y<Height;++y) {
            full.fill(0x6a59);split.fill(0x6a59);
            game->renderRow(y,0,Width,full.data()+1);
            for(int x=0;x<Width;) { const int n=std::min(Width-x,1+(x*17+y)%47);game->renderRow(y,x,n,split.data()+1+x);x+=n; }
            assert(full==split&&full.front()==0x6a59&&full.back()==0x6a59);++checks;
        }
        full.fill(0xabcd);
        game->renderRow(-1,0,Width,full.data()+1);game->renderRow(0,-1,Width,full.data()+1);
        game->renderRow(0,0,Width+1,full.data()+1);game->renderRow(Height,0,Width,full.data()+1);
        game->renderRow(0,Width,1,full.data()+1);game->renderRow(0,0,0,full.data()+1);
        for(auto p:full) { assert(p==0xabcd); }
        ++checks;

        // Complete courses must use ordinary tick input: no teleport, geometry
        // edits, completion-flag writes or alternate simulation path.
        unsigned completionTick=0;
        for(unsigned tick=0;tick<15000;++tick) {
            const Input input=pilot(*game);
            game->tick(input);replay->tick(input);
            assert(game->invariant());++checks;
            if(tick%61==0) { assert(game->stateHash()==replay->stateHash());++checks; }
            if(!output.empty()&&(tick==240||tick==600||tick==1000)) capture(*game,output+"/aviator-"+std::to_string(scene)+"-tick"+std::to_string(tick)+".ppm");
            if(game->status().complete) {completionTick=tick+1;break;}
        }
        if(!completionTick) {
            const auto s=game->status();
            std::fprintf(stderr,"course %u failed: %.2f,%.2f alt %.2f gate %u collisions %u\n",scene,s.x,s.z,s.y,game->nextGate(),s.collisions);
        }
        assert(completionTick);++checks;
        assert(game->stateHash()==replay->stateHash());++checks;
        if(!output.empty()) capture(*game,output+"/aviator-"+std::to_string(scene)+"-complete.ppm");

        const auto allocated=allocations;
        for(unsigned i=0;i<300;++i) { game->tick({});game->prepare(float(i%7)/6,{});game->renderRow(i%Height,0,Width,full.data()+1); }
        assert(allocations==allocated);++checks;

        std::vector<double> durations;
        durations.reserve(90);
        game->reset(uint8_t(scene),0x12345678);
        for(unsigned i=0;i<90;++i) {
            game->tick(pilot(*game));
            const auto begin=std::chrono::steady_clock::now();
            game->prepare(0.5f,{});
            for(int y=0;y<Height;++y) game->renderRow(y,0,Width,full.data()+1);
            const auto end=std::chrono::steady_clock::now();
            durations.push_back(std::chrono::duration<double,std::milli>(end-begin).count());
        }
        std::sort(durations.begin(),durations.end());
        std::printf("    {\"scene\": %u, \"name\": \"%s\", \"completion_ticks\": %u, \"world_hash\": \"%016llx\", \"opening_frame_hash\": \"%016llx\", \"host_prepare_and_rows_ms_p50\": %.4f, \"p95\": %.4f, \"p99\": %.4f, \"last_terrain_samples\": %u}%s\n",
            scene,Aviator::sceneName(uint8_t(scene)),completionTick,(unsigned long long)worlds[scene],(unsigned long long)frames[scene],durations[45],durations[85],durations[89],game->counters().terrainSamples,scene+1<Aviator::SceneCount?",":"");
    }
    // Exact source-bound pre-contrast references from qualified run48175865742.
    // Only new Basalt may change; the other seven maps and opening mode frames
    // must remain byte-identical, including all three protected 001 courses.
    constexpr uint64_t retainedWorlds[Aviator::SceneCount]={
        0x10f7b9944239cea5ull,0xffc32fa795af0918ull,0xe24ec3d7134cff37ull,0,
        0x464ae39c2dff6acbull,0x7b84c031a5a56615ull,0x12d4abaee139e9a9ull,0x5fc085236facce03ull};
    constexpr uint64_t retainedFrames[Aviator::SceneCount]={
        0x724001cb72a0283cull,0xc923411457a9598full,0x79448e2e3224b88bull,0,
        0xc8f8f7e6cb2e7aadull,0x9c628709951e10aaull,0x93cba47d0a3fbb05ull,0x77ce7868878b976bull};
    for(unsigned scene=0;scene<Aviator::SceneCount;++scene)if(scene!=3){
        assert(worlds[scene]==retainedWorlds[scene]&&frames[scene]==retainedFrames[scene]);checks+=2;
    }
    // Restore only the former exterior rim in a read-only hash calculation.
    // Exact agreement proves that every interior height/material cell remains
    // the same as8aa1e16; this does not write either map or pose.
    game->reset(3,aviator::FixtureSeed);
    auto exterior=[](int x,int z){return x<3||x>124||z<3||z>124;};
    uint64_t oldRimHash=1469598103934665603ull;
    unsigned rimCells=0;int rimMin=96,rimMax=0;
    for(int z=0;z<128;++z)for(int x=0;x<128;++x){
        const int height=game->terrainHeight(x,z);
        if(exterior(x,z)){
            assert(height>=24&&height<=42&&(height&1)==0);++checks;++rimCells;
            rimMin=std::min(rimMin,height);rimMax=std::max(rimMax,height);
        }
        oldRimHash^=uint8_t(exterior(x,z)?76:height);oldRimHash*=1099511628211ull;
    }
    for(int cell=0;cell<128*128;cell+=2){
        const int x=cell%128,z=cell/128;
        const unsigned a=exterior(x,z)?2:game->terrainMaterial(x,z);
        const unsigned b=exterior(x+1,z)?2:game->terrainMaterial(x+1,z);
        oldRimHash^=uint8_t(a|(b<<4));oldRimHash*=1099511628211ull;
    }
    assert(oldRimHash==0x541d44cc934dfb63ull&&rimCells==1500&&rimMax-rimMin>=12);++checks;
    assert(worlds[0]!=worlds[1]&&worlds[1]!=worlds[2]);++checks;
    assert(frames[0]!=frames[1]&&frames[1]!=frames[2]);++checks;
    for(int depth=128;depth<=96*256;depth+=128) for(int numerator=-4000000;numerator<=4000000;numerator+=7919) {
        assert(Aviator::divideReference(numerator,depth)==Aviator::divideReciprocal(numerator,depth));++checks;
    }
    // Long adversarial movement: descent, world bounds, turning, fast throttle,
    // hover and malformed external float input.
    game->reset(0,1234);
    for(unsigned i=0;i<60000;++i) {
        Input in;in.x=float(int((i/177)%3)-1);in.y=float(int((i/251)%3)-1);in.throttle=1;
        if(i%1101==0) in.pressed=Action;
        if(i%183==0) in.held=Brake;
        if(i%97==0) in.x=std::numeric_limits<float>::quiet_NaN();
        game->tick(in);assert(game->invariant());++checks;
        if(i%113==0) {
            assert(frameHash(*game,Quality::Reference)==frameHash(*game,Quality::Balanced));++checks;
        }
    }
    // Held heading survives release; stopped yaw genuinely changes the view.
    game->reset(0,55);Input turn;turn.x=1;turn.pressed=Action;game->tick(turn);turn.pressed=0;
    for(int i=0;i<30;++i) game->tick(turn);
    for(int i=0;i<20;++i) game->tick({});
    const auto stationary=game->status();
    for(int i=0;i<120;++i) game->tick({});
    assert(stationary.x==game->status().x&&stationary.z==game->status().z&&stationary.heading==game->status().heading);++checks;
    game->reset(1,55);
    Input moving; moving.y=0.3f; moving.x=-0.3f;
    for(int i=0;i<80;++i) game->tick(moving);
    const auto beforeCancel=game->status();
    game->cancelInput();
    assert(game->status().ticks==beforeCancel.ticks);++checks;
    const auto afterCancel=game->status();
    const auto frozenPixels=frameHash(*game,Quality::Balanced);
    for(int i=0;i<180;++i) game->tick({});
    assert(game->status().x==afterCancel.x&&game->status().z==afterCancel.z&&game->status().y==afterCancel.y);
    assert(game->status().heading==afterCancel.heading&&game->status().speed==0&&!game->cruiseEnabled());++checks;
    assert(frameHash(*game,Quality::Balanced)==frozenPixels);++checks;
    // Explicit cliff encounter and ordinary-control recovery: rotate in hover,
    // cruise into a real canyon wall, climb above it, and resume across the top.
    game->reset(0,tangents::aviator::FixtureSeed);game->cancelInput();
    Input right;right.x=1;
    // Turn about 81 degrees, retaining positive forward motion so this fixture
    // reaches a canyon wall instead of the separate southern world boundary.
    for(int i=0;i<65;++i) game->tick(right);
    for(int i=0;i<20;++i) game->tick({});
    Input resume;resume.pressed=Action;game->tick(resume);
    for(int i=0;i<600&&game->status().collisions==0;++i) game->tick({});
    const auto contact=game->status();
    assert(contact.collisions>0&&contact.speed==0&&!game->cruiseEnabled()&&game->invariant());++checks;
    assert(!game->recentContact()&&std::strcmp(contact.objective,"FLY THROUGH THE FIVE SURVEY RINGS")==0);++checks;
    Input climb;climb.y=1;
    for(int i=0;i<360;++i) game->tick(climb);
    game->cancelInput();game->tick(resume);
    for(int i=0;i<210;++i) game->tick({});
    const auto recovered=game->status();
    if(!(recovered.x>contact.x+10&&recovered.collisions==contact.collisions&&game->invariant()))
        std::fprintf(stderr,"recovery fixture contact=(%.3f,%.3f,%.3f), after=(%.3f,%.3f,%.3f), collisions=%u/%u heading=%.4f\n",contact.x,contact.y,contact.z,recovered.x,recovered.y,recovered.z,contact.collisions,recovered.collisions,recovered.heading);
    assert(recovered.x>contact.x+10&&recovered.collisions==contact.collisions&&game->invariant());++checks;
    for(unsigned i=0;i<40;++i) {game->reset(i%3,771);assert(game->invariant());++checks;}
    // New scene-specific dynamics/objectives also receive long hostile input,
    // not only the preserved original corridor. No state setter participates.
    for(unsigned scene=Aviator::OriginalSceneCount;scene<Aviator::SceneCount;++scene) {
        game->reset(uint8_t(scene),0x9e3779b9u*(scene+1));
        const auto allocated=allocations;
        for(unsigned i=0;i<12000;++i) {
            Input input;
            input.x=float(int((i/137+scene)%5)-2)/2;
            input.y=float(int((i/191+scene)%3)-1);
            input.throttle=i%1300<900?1.f:-1.f;
            if(i%733==0)input.pressed|=Action;
            if(i%911==0)input.pressed|=Alternate;
            if(i%419==0)input.pressed|=Recenter;
            if(i%83==0)input.held|=Brake;
            if(i%151==0)input.x=std::numeric_limits<float>::infinity();
            if(i%997==0)input.y=std::numeric_limits<float>::quiet_NaN();
            if(i%619==0)input.throttle=-std::numeric_limits<float>::infinity();
            game->tick(input);assert(game->invariant());++checks;
            if(i%113==0) {
                const auto state=game->stateHash();
                assert(frameHash(*game,Quality::Reference)==frameHash(*game,Quality::Balanced));++checks;
                assert(game->stateHash()==state&&game->projectionBoundsValid());++checks;
            }
        }
        assert(allocations==allocated);++checks;
    }
    // Explicit new-rim boundary approaches through ordinary full-scale control
    // inputs. No position setter or map patch stages the four cardinal cases.
    for(unsigned side=0;side<4;++side) {
        game->reset(3,aviator::FixtureSeed);
        Input hover;hover.pressed=Action;game->tick(hover);
        Input climb;climb.y=1;climb.throttle=1;
        for(unsigned i=0;i<800;++i){game->tick(climb);assert(game->invariant());++checks;}
        for(unsigned i=0;i<60;++i)game->tick({});
        constexpr float Pi=3.14159265358979323846f;
        const float goal=float(side)*Pi/2;
        bool facing=false;
        for(unsigned i=0;i<600;++i){
            float error=goal-game->status().heading;
            while(error>Pi)error-=2*Pi;
            while(error<-Pi)error+=2*Pi;
            const float omega=game->yawSpeed();
            if(std::fabs(error)<.022f&&std::fabs(omega)<.03f){facing=true;break;}
            const float predicted=error-omega*std::fabs(omega)/13.1f;
            Input turn;turn.x=predicted>.012f?1.f:predicted<-.012f?-1.f:0.f;
            game->tick(turn);assert(game->invariant());++checks;
        }
        assert(facing&&game->status().y>111.f&&game->selectedSpeed()==12.f);++checks;
        Input resume;resume.pressed=Action;resume.throttle=1;game->tick(resume);resume.pressed=0;
        for(unsigned i=0;i<1000&&game->status().collisions==0;++i){
            game->tick(resume);assert(game->invariant());++checks;
        }
        const auto boundary=game->status();
        const bool reached=side==0?boundary.z>122.999f:side==1?boundary.x>122.999f:
            side==2?boundary.z<4.001f:boundary.x<4.001f;
        assert(reached&&boundary.collisions>0&&boundary.speed==0&&!game->cruiseEnabled());++checks;
        assert(game->recentContact()&&std::strcmp(boundary.objective,"SECTOR LIMIT: TURN OR SELECT NEXT")==0);++checks;
        for(unsigned i=0;i<89;++i){game->tick({});assert(game->recentContact());++checks;}
        game->tick({});
        assert(!game->recentContact()&&std::strcmp(game->status().objective,"SECTOR LIMIT: TURN OR SELECT NEXT")!=0);++checks;
        for(unsigned i=0;i<1200;++i){
            const auto prior=game->status();
            Input hostile;hostile.y=i<600?-1.f:1.f;hostile.throttle=1;
            if(i%120==0)hostile.pressed=Action;
            game->tick(hostile);
            const auto after=game->status();
            assert(game->invariant()&&std::fabs(after.x-prior.x)<=.201f&&std::fabs(after.z-prior.z)<=.201f);++checks;
            if(i%120==0){assert(frameHash(*game,Quality::Reference)==frameHash(*game,Quality::Balanced));++checks;}
        }
    }
    // A real interior northern-crown contact has a distinct recovery cue.
    // Ordinary hover/turn/cruise/climb inputs produce and recover this encounter.
    game->reset(3,aviator::FixtureSeed);
    Input stopNew;stopNew.pressed=Action;game->tick(stopNew);
    Input turnNew;turnNew.x=1;
    for(unsigned i=0;i<65;++i)game->tick(turnNew);
    for(unsigned i=0;i<20;++i)game->tick({});
    Input goNew;goNew.pressed=Action;game->tick(goNew);
    for(unsigned i=0;i<800&&game->status().collisions==0;++i){game->tick({});assert(game->invariant());++checks;}
    const auto rockContact=game->status();
    assert(rockContact.collisions>0&&rockContact.x>4.f&&rockContact.x<123.f&&rockContact.z>4.f&&rockContact.z<123.f);++checks;
    assert(game->recentContact()&&std::strcmp(rockContact.objective,"TERRAIN CONTACT: HOVER THEN CLIMB")==0);++checks;
    Input rise;rise.y=1;
    for(unsigned i=0;i<360;++i){game->tick(rise);assert(game->invariant());++checks;}
    for(unsigned i=0;i<30;++i)game->tick({});
    assert(!game->recentContact());++checks;
    game->tick(goNew);
    for(unsigned i=0;i<210;++i){game->tick({});assert(game->invariant());++checks;}
    assert(game->status().x>rockContact.x+10&&game->status().collisions==rockContact.collisions);++checks;
    std::printf("  ],\n  \"assertions\": %u,\n  \"steady_core_allocations\": 0,\n  \"reference_balanced_pixel_parity\": true,\n  \"physical_timing\": false,\n  \"result\": \"PASS\"\n}\n",checks);
}
