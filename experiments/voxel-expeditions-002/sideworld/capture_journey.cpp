// Host-only complete ordinary-keyboard journey recorder.
// RGB24 rows stream to stdout; no full image or movie is retained in memory.
// This file is not part of any firmware build.
#include "../common/engine.hpp"
#include "expedition_fixtures.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace {
using namespace tangents;
constexpr unsigned MaxTicks = 15000;
constexpr unsigned MaxFrames = 1 + (MaxTicks + 1) / 2;
constexpr const char* Header = "tick,x,y,held,pressed,player_x,player_y,collected,complete";
struct Row {
    unsigned tick=0,held=0,pressed=0,collected=0,complete=0;
    float x=0,y=0,playerX=0,playerY=0;
};
struct FileCloser {
    void operator()(FILE* file) const noexcept {
        if(file)(void)std::fclose(file);
    }
};
void need(bool value,const char* message) {
    if(!value)throw std::runtime_error(message);
}
void trimLine(char* line) {
    const auto n=std::strlen(line);
    std::size_t end=n;
    while(end&&(line[end-1]=='\n'||line[end-1]=='\r'))line[--end]=0;
}
Row parse(const char* line) {
    Row r;int consumed=0;
    const int fields=std::sscanf(line,"%u,%f,%f,%u,%u,%f,%f,%u,%u%n",
        &r.tick,&r.x,&r.y,&r.held,&r.pressed,&r.playerX,&r.playerY,
        &r.collected,&r.complete,&consumed);
    need(fields==9&&line[consumed]==0,"malformed or extra CSV fields");
    need(std::isfinite(r.x)&&std::isfinite(r.y)&&
         std::isfinite(r.playerX)&&std::isfinite(r.playerY),"non-finite trace value");
    need((r.x==-1||r.x==0||r.x==1)&&(r.y==-1||r.y==0||r.y==1),
         "journey trace must contain ordinary binary direction keys");
    need((r.held&~unsigned(Action|Alternate|Brake|Recenter))==0&&
         (r.pressed&~unsigned(Action|Alternate|Recenter))==0,
         "unsupported key flags in trace");
    need(r.complete<=1&&r.collected<=8,"invalid trace progress value");
    return r;
}
void keys(Engine& engine,const Row& r) {
    engine.key(Key::Left,r.x<-.5f);engine.key(Key::Right,r.x>.5f);
    engine.key(Key::Up,r.y>.5f);engine.key(Key::Down,r.y<-.5f);
    engine.key(Key::Action,((r.held|r.pressed)&Action)!=0);
    engine.key(Key::Alternate,((r.held|r.pressed)&Alternate)!=0);
    engine.key(Key::Brake,(r.held&Brake)!=0);
    engine.key(Key::Recenter,((r.held|r.pressed)&Recenter)!=0);
    engine.key(Key::Faster,false);engine.key(Key::Slower,false);
}
struct Stream {
    unsigned frames=0,lastTick=0;
    uint64_t bytes=0;
    std::array<uint16_t,Width> pixels{};
    std::array<unsigned char,Width*3> rgb{};
    void frame(Engine& engine) {
        need(frames<MaxFrames,"bounded journey frame capacity exceeded");
        need(engine.beginFrame(1.0f),"frame ownership refused");
        for(int y=0;y<Height;++y) {
            engine.renderRow(y,0,Width,pixels.data());
            for(int x=0;x<Width;++x) {
                const uint16_t p=pixels[unsigned(x)];
                rgb[unsigned(x)*3]=static_cast<unsigned char>(((p>>11)&31)*255/31);
                rgb[unsigned(x)*3+1]=static_cast<unsigned char>(((p>>5)&63)*255/63);
                rgb[unsigned(x)*3+2]=static_cast<unsigned char>((p&31)*255/31);
            }
            need(std::fwrite(rgb.data(),1,rgb.size(),stdout)==rgb.size(),"RGB24 pipe write failed");
            bytes+=rgb.size();
        }
        engine.endFrame();++frames;lastTick=engine.status().ticks;
    }
};
} // namespace

int main(int argc,char** argv) {
    try {
        need(argc==4,"usage: capture_journey SCENE KEYS_CSV RESULT_JSON > RGB24_PIPE");
        char* end=nullptr;const long scene=std::strtol(argv[1],&end,10);
        need(end&&*end==0&&(scene==3||scene==7),"only complete Glass Strata and final Vault journeys are admitted");
#ifdef _WIN32
        need(_setmode(_fileno(stdout),_O_BINARY)!=-1,"cannot select binary stdout");
#endif
        std::unique_ptr<FILE,FileCloser> input(std::fopen(argv[2],"rb"));
        need(bool(input),"cannot open qualified key trace");
        char line[512];
        need(std::fgets(line,sizeof(line),input.get())!=nullptr,"empty key trace");
        trimLine(line);need(std::strcmp(line,Header)==0,"unexpected qualified key-trace header");

        Engine engine;
        need(engine.select(Mode::Sideworld,uint8_t(scene),sideworld::expedition_fixtures::Seed),
             "ordinary scenario selection failed");
        engine.quality(Quality::Balanced);engine.calm(false);engine.guidance(true);
        Stream stream;
        stream.frame(engine); // Actual initial state, with integrated shared HUD.
        unsigned ticks=0;bool complete=false;double maxXError=0,maxYError=0;
        while(std::fgets(line,sizeof(line),input.get())) {
            need(ticks<MaxTicks,"bounded journey tick capacity exceeded");
            need(!complete,"qualified trace continues after its first completion");
            need(std::strchr(line,'\n')||std::feof(input.get()),"oversized CSV line");
            trimLine(line);const Row row=parse(line);
            need(row.tick==ticks,"trace ticks must start at zero and be contiguous");
            keys(engine,row);
            // 16667,16667,16666 microseconds give exactly three 60 Hz updates.
            // advance() consumes the actual InputRouter; step(Input) is not used.
            engine.advance(ticks%3==2?16666u:16667u);++ticks;
            const Status status=engine.status();
            need(status.ticks==ticks&&engine.metrics().ticks==ticks,
                 "one CSV row did not yield exactly one authoritative tick");
            const double dx=std::abs(double(status.x)-double(row.playerX));
            const double dy=std::abs(double(status.y)-double(row.playerY));
            maxXError=std::max(maxXError,dx);maxYError=std::max(maxYError,dy);
            need(dx<=1e-5&&dy<=1e-5,"Engine position diverged from qualified trace");
            need(status.collected==row.collected&&status.complete==(row.complete!=0),
                 "Engine objective state diverged from qualified trace");
            complete=status.complete;
            if(ticks%2==0)stream.frame(engine);
        }
        need(!std::ferror(input.get()),"key-trace read failed");
        input.reset();
        const Status final=engine.status();
        need(ticks>0&&complete&&final.complete&&final.collected==final.total,
             "whole qualified trace did not finish all objectives");
        if(stream.lastTick!=ticks)stream.frame(engine); // Always record completion.
        need(stream.frames==1+(ticks+1)/2&&stream.lastTick==ticks,
             "initial/every-second/final frame coverage differs");
        need(engine.metrics().droppedTicks==0&&engine.metrics().rejectedMutations==0,
             "timing or frame ownership rejected ordinary input");
        need(stream.bytes==uint64_t(stream.frames)*Width*Height*3,
             "RGB24 stream length differs from full native frames");
        need(std::fflush(stdout)==0,"RGB24 pipe flush failed");

        std::ofstream result(argv[3],std::ios::binary);
        need(bool(result),"cannot create recorder result");
        result<<std::setprecision(12)
          <<"{\n\"schema\":1,\"kind\":\"complete-stage-keyboard-journey\","
          <<"\"scene\":"<<scene<<",\"seed\":"<<sideworld::expedition_fixtures::Seed
          <<",\"controller\":\"Engine.key -> shared InputRouter -> Sideworld.tick\","
          <<"\"quality\":\"Balanced\",\"calm\":false,\"guidance\":true,"
          <<"\"simulation_hz\":60,\"capture_hz\":30,\"step_stride\":2,"
          <<"\"max_simulation_ticks\":"<<MaxTicks<<",\"max_recorded_frames\":"<<MaxFrames
          <<",\"simulation_ticks\":"<<ticks<<",\"trace_rows\":"<<ticks
          <<",\"trace_first_tick\":0,\"trace_last_tick\":"<<ticks-1
          <<",\"recorded_frames\":"<<stream.frames<<",\"initial_frame_tick\":0,"
          <<"\"last_frame_tick\":"<<stream.lastTick
          <<",\"initial_included\":true,\"completion_included\":true,"
          <<"\"stream_bytes\":"<<stream.bytes
          <<",\"simulation_duration_seconds\":"<<double(ticks)/60.0
          <<",\"nominal_recording_duration_seconds\":"<<double(stream.frames)/30.0
          <<",\"max_abs_x_error\":"<<maxXError<<",\"max_abs_y_error\":"<<maxYError
          <<",\"mode_bytes\":"<<engine.arenaBytes()
          <<",\"final\":{\"ticks\":"<<final.ticks<<",\"x\":"<<final.x
          <<",\"y\":"<<final.y<<",\"z\":"<<final.z
          <<",\"collected\":"<<final.collected<<",\"total\":"<<final.total
          <<",\"complete\":true},\"dropped_ticks\":0,\"rejected_mutations\":0,"
          <<"\"physical_timing\":\"NOT RUN\"}\n";
        result.close();need(bool(result),"recorder result write failed");
        std::cerr<<"COMPLETE_JOURNEY scene="<<scene<<" ticks="<<ticks
                 <<" frames="<<stream.frames<<" complete=1\n";
        return 0;
    } catch(const std::exception& error) {
        std::cerr<<"COMPLETE_JOURNEY_FAILED: "<<error.what()<<'\n';
        return 2;
    }
}
