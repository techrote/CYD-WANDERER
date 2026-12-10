#include "aviator.hpp"
#include "fixture.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>

using namespace tangents;
using tangents::aviator::Aviator;

int main(int argc,char** argv) {
    if(argc!=3) {std::fprintf(stderr,"usage: record-aviator OUTPUT_DIRECTORY SCENE\n");return 2;}
    const unsigned scene=unsigned(std::strtoul(argv[2],nullptr,10));
    if(scene>=Aviator::SceneCount) return 2;
    const std::string output=argv[1];
    auto game=std::make_unique<Aviator>();
    game->reset(scene,tangents::aviator::FixtureSeed);
    unsigned frame=0,tick=0,finished=0;
    std::array<uint16_t,Width> row{};
    std::array<unsigned char,Width*3> rgbRow{};
    const bool stream=output=="-";
    for(;tick<15000;++tick) {
        if(game->status().complete) {
            game->cancelInput();
            if(++finished>120) break;
            game->tick({});
        } else game->tick(tangents::aviator::expeditionInput(*game));
        if(tick%6) continue; // Ten recorded frames per simulated second.
        game->prepare(1.0f,{});
        char suffix[64];std::snprintf(suffix,sizeof(suffix),"/frame-%04u.ppm",frame++);
        FILE* out=stream?stdout:std::fopen((output+suffix).c_str(),"wb");assert(out);
        std::fputs("P6\n320 240\n255\n",out);
        for(int y=0;y<Height;++y) {
            game->renderRow(y,0,Width,row.data());
            for(unsigned x=0;x<Width;++x) {
                const uint16_t p=row[x];
                rgbRow[x*3]=uint8_t((p>>11)*255/31);
                rgbRow[x*3+1]=uint8_t(((p>>5)&63)*255/63);
                rgbRow[x*3+2]=uint8_t((p&31)*255/31);
            }
            assert(std::fwrite(rgbRow.data(),1,rgbRow.size(),out)==rgbRow.size());
        }
        if(!stream) assert(std::fclose(out)==0);
    }
    assert(game->status().complete);
    std::fprintf(stream?stderr:stdout,"{\"scene\":%u,\"seed\":%u,\"name\":\"%s\",\"frames\":%u,\"ticks\":%u,\"simulated_recording_fps\":10,\"simulation_hz\":60,\"frame_source\":\"Aviator::renderRow\",\"quality\":\"Balanced\",\"physical_timing\":false,\"complete\":true}\n",scene,tangents::aviator::FixtureSeed,Aviator::sceneName(scene),frame,tick);
}
