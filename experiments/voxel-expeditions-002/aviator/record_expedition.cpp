#include "control_fixture.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <string>
using namespace tangents;
using aviator::Aviator;
using Frame = std::array<uint16_t,Width*Height>;

static uint64_t emitFrame(Engine& engine,FILE* output,Frame* previous=nullptr,unsigned* changed=nullptr) {
    assert(engine.beginFrame(1.f));
    std::array<uint16_t,Width> row{};
    std::array<unsigned char,Width*3> rgb{};
    uint64_t hash=1469598103934665603ull;
    unsigned changedPixels=0;
    if(std::fprintf(output,"P6\n320 240\n255\n")<0)std::abort();
    for(int y=0;y<Height;++y) {
        engine.renderRow(y,0,Width,row.data());
        for(unsigned x=0;x<Width;++x) {
            const auto p=row[x];
            if(previous){auto& old=(*previous)[unsigned(y)*Width+x];changedPixels+=old!=p;old=p;}
            hash^=p;hash*=1099511628211ull;
            rgb[x*3]=uint8_t((p>>11)*255/31);
            rgb[x*3+1]=uint8_t(((p>>5)&63)*255/63);
            rgb[x*3+2]=uint8_t((p&31)*255/31);
        }
        if(std::fwrite(rgb.data(),1,rgb.size(),output)!=rgb.size())std::abort();
    }
    engine.endFrame();if(changed)*changed=changedPixels;return hash;
}
static void still(Engine& engine,const std::string& directory,unsigned scene,const std::string& label) {
    if(directory.empty())return;
    const auto path=directory+"/aviator-"+std::to_string(scene)+"-"+label+".ppm";
    FILE* file=std::fopen(path.c_str(),"wb");assert(file);
    emitFrame(engine,file);assert(std::fclose(file)==0);
}
int main(int argc,char**argv) {
    if(argc<3||argc>5) {
        std::fprintf(stderr,"usage: record-expedition SCENE keys|pointer|slow|pitch|idle [STILLS_DIRECTORY] [TRACE_CSV]\n");
        return 2;
    }
    const unsigned scene=unsigned(std::strtoul(argv[1],nullptr,10));
    const std::string mode=argv[2],directory=argc>3?argv[3]:"";
    if(scene>=Aviator::SceneCount||
       (mode!="keys"&&mode!="pointer"&&mode!="slow"&&mode!="pitch"&&mode!="idle"))return 2;
    const bool journey=mode=="keys"||mode=="pointer";
    if(mode=="pointer"&&scene<Aviator::OriginalSceneCount)return 2;
    auto engine=std::make_unique<Engine>();auto cue=std::make_unique<Aviator>();
    assert(engine->select(Mode::Aviator,uint8_t(scene),aviator::FixtureSeed));
    cue->reset(uint8_t(scene),aviator::FixtureSeed);
    for(unsigned key=0;key<unsigned(Key::Count);++key)engine->key(Key(key),false);
    engine->pointer(false,160,100,true);
    aviator::KeyboardPilot keys;aviator::PointerPilot pointer;
    std::ofstream trace,poses;
    std::string posePath;
    if(argc>4) {
        trace.open(argv[4]);assert(trace.good());
        trace<<(mode=="pointer"?"tick,order,down,x,y,advance_us\n":"tick,x,y,throttle,held,pressed\n");
        posePath=std::string(argv[4])+".frames.csv";
        poses.open(posePath);assert(poses.good());poses.precision(10);
        poses<<"frame,tick,x,altitude,z,heading_radians,pitch_radians,speed,clearance,vertical_speed,yaw_speed,stage,frame_hash,changed_pixels,heading_delta_radians,horizontal_displacement,unchanged_frame_run\n";
    }
    still(*engine,directory,scene,mode+"-opening");
    if(!journey) {
        // Stop using the ordinary cruise button, then retain the actual world
        // position. Neither pause cancellation nor a state setter stages poses.
        Input stop;stop.pressed=Action;
        aviator::deliverKeys(*engine,stop);engine->advance(16667);cue->tick(stop);
        aviator::deliverKeys(*engine,{});
        engine->pointer(true,160,100,true);
    }
    const unsigned recordingStartTick=engine->status().ticks;
    unsigned frames=0,tick=0,finished=0,stage=cue->missionStage();
    unsigned firstFrameTick=0,lastFrameTick=0;
    uint64_t sequenceHash=1469598103934665603ull,firstHash=0;
    unsigned changedFrames=0,changedSincePrevious=0,unchangedRun=0,maximumUnchangedRun=0,zeroYawSteps=0;
    uint64_t totalChangedPixels=0;
    float minimumYawStep=1000,maximumYawStep=0;
    auto priorFrame=std::make_unique<Frame>();
    Status priorState{};
    const unsigned limit=journey?18000u:mode=="pitch"?600u:720u;
    const unsigned stride=journey?2u:1u; // Actual 30 fps journeys, full 60 Hz calm-motion probes.
    for(;tick<limit;++tick) {
        Input delivered;
        if(journey&&engine->status().complete) {
            if(finished>=120)break; // The two-second hold contains exactly 120 simulated ticks.
            if(mode=="pointer")pointer.finish(*engine,cue->status().ticks);
            aviator::deliverKeys(*engine,{});
            engine->advance(16667);cue->tick({});
            ++finished;
        } else if(mode=="keys") {
            delivered=keys.next(*cue);
            aviator::deliverKeys(*engine,delivered);engine->advance(16667);cue->tick(delivered);
        } else if(mode=="pointer") {
            delivered=pointer.step(*engine,*cue,trace.is_open()?&trace:nullptr);
        } else {
            int x=160,y=100;
            if(mode=="slow") {x=161;delivered.x=1.f/64;}
            if(mode=="pitch") {
                delivered.y=tick<240?1.f:tick<480?-1.f:0.f;
                y=100-int(delivered.y*56);
            }
            engine->pointer(true,x,y,true);
            engine->advance(16667);cue->tick(delivered);
        }
        if(!aviator::sameFlight(engine->status(),cue->status())){
            std::fprintf(stderr,"recording controller mismatch scene=%u mode=%s tick=%u\n",scene,mode.c_str(),tick);return 3;
        }
        assert(cue->invariant());
        if(trace.is_open()&&mode!="pointer")
            trace<<tick<<','<<delivered.x<<','<<delivered.y<<','<<delivered.throttle<<','<<delivered.held<<','<<delivered.pressed<<'\n';
        if(cue->missionStage()!=stage){
            stage=cue->missionStage();
            still(*engine,directory,scene,mode+"-stage-"+std::to_string(stage));
        }
        if(tick&&tick%720==0)still(*engine,directory,scene,mode+"-tick-"+std::to_string(tick));
        if(mode=="pitch"&&(tick==120||tick==360||tick==599))
            still(*engine,directory,scene,"pitch-"+std::to_string(tick));
        if(tick%stride==0){
            unsigned changedPixels=0;
            const uint64_t hash=emitFrame(*engine,stdout,priorFrame.get(),&changedPixels);
            const auto state=engine->status();float yawStep=0,displacement=0;
            if(frames==0)firstFrameTick=state.ticks;
            lastFrameTick=state.ticks;
            if(frames==0){firstHash=hash;changedPixels=0;}
            else {
                if(hash!=firstHash)++changedFrames;
                if(changedPixels){++changedSincePrevious;unchangedRun=0;}else ++unchangedRun;
                maximumUnchangedRun=std::max(maximumUnchangedRun,unchangedRun);
                totalChangedPixels+=changedPixels;
                yawStep=state.heading-priorState.heading;
                constexpr float Pi=3.14159265358979323846f;
                while(yawStep>Pi)yawStep-=2*Pi;
                while(yawStep<-Pi)yawStep+=2*Pi;
                const float dx=state.x-priorState.x,dz=state.z-priorState.z;
                displacement=std::sqrt(dx*dx+dz*dz);
                minimumYawStep=std::min(minimumYawStep,std::fabs(yawStep));
                maximumYawStep=std::max(maximumYawStep,std::fabs(yawStep));
                zeroYawSteps+=yawStep==0;
            }
            if(poses.is_open())poses<<frames<<','<<state.ticks<<','<<state.x<<','<<state.y<<','<<state.z<<','<<state.heading<<','<<state.pitch<<','<<state.speed<<','<<state.clearance<<','<<cue->verticalSpeed()<<','<<cue->yawSpeed()<<','<<cue->missionStage()<<','<<hash<<','<<changedPixels<<','<<yawStep<<','<<displacement<<','<<unchangedRun<<'\n';
            priorState=state;
            sequenceHash^=hash;sequenceHash*=1099511628211ull;++frames;
        }
    }
    if(journey&&!engine->status().complete){
        std::fprintf(stderr,"recording route incomplete scene=%u mode=%s ticks=%u\n",scene,mode.c_str(),tick);return 4;
    }
    still(*engine,directory,scene,mode+"-final");
    if(std::fflush(stdout)!=0)return 5;
    const auto state=engine->status();
    assert(state.ticks-recordingStartTick==tick);
    assert(frames&&firstFrameTick==recordingStartTick+1&&lastFrameTick<=state.ticks);
    assert(state.ticks-lastFrameTick<stride);
    if(mode=="slow"&&scene>=Aviator::OriginalSceneCount)assert(frames>1&&zeroYawSteps==0);
    if(poses.is_open()){poses.flush();assert(poses.good());}
    if(trace.is_open()){trace.flush();assert(trace.good());}
    std::fprintf(stderr,"{\"scene\":%u,\"seed\":%u,\"mode\":\"%s\",\"frames\":%u,\"ticks\":%u,\"simulation_start_tick\":%u,\"simulation_end_tick\":%u,\"first_frame_tick\":%u,\"last_frame_tick\":%u,\"finish_hold_ticks\":%u,\"simulation_hz\":60,\"recording_fps\":%u,\"source\":\"Engine.renderRow RGB565 via ordinary controller events\",\"sequence_hash\":\"%016llx\",\"changed_frames_vs_first\":%u,\"changed_frames_vs_previous\":%u,\"maximum_unchanged_frame_run\":%u,\"changed_pixel_sum\":%llu,\"zero_yaw_steps\":%u,\"minimum_abs_yaw_step_radians\":%.10f,\"maximum_abs_yaw_step_radians\":%.10f,\"frame_trace_written\":%s,\"host_previous_frame_bytes\":%zu,\"complete\":%s,\"collisions\":%u,\"physical_timing\":false}\n",scene,aviator::FixtureSeed,mode.c_str(),frames,tick,recordingStartTick,state.ticks,firstFrameTick,lastFrameTick,finished,60/stride,(unsigned long long)sequenceHash,changedFrames,changedSincePrevious,maximumUnchangedRun,(unsigned long long)totalChangedPixels,zeroYawSteps,frames>1?minimumYawStep:0,maximumYawStep,poses.is_open()?"true":"false",sizeof(Frame),state.complete?"true":"false",state.collisions);
}
