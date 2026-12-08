#include "aviator.hpp"
#include "fixture.hpp"
#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <memory>
#include <string>
#include <vector>
#include <algorithm>

using namespace tangents;
using tangents::aviator::Aviator;

static void save(Aviator& game,const std::string& name) {
    std::ofstream out(name,std::ios::binary);assert(out.good());
    out<<"P6\n320 240\n255\n";
    std::array<uint16_t,Width> row{};
    for(int y=0;y<Height;++y) {
        game.renderRow(y,0,Width,row.data());
        for(uint16_t p:row) {
            const char rgb[3]={char((p>>11)*255/31),char(((p>>5)&63)*255/63),char((p&31)*255/31)};
            out.write(rgb,3);
        }
    }
}

// Independent collision witness enumerates every terrain cell overlapped by the
// published craft footprint, not the implementation's nine sampled points.
static void witnessClearance(const Aviator& game) {
    const auto s=game.status();
    constexpr double radius=1.0/3.0;
    const int x0=int(std::floor(s.x-radius)),x1=int(std::floor(s.x+radius));
    const int z0=int(std::floor(s.z-radius)),z1=int(std::floor(s.z+radius));
    int highest=0;
    for(int z=z0;z<=z1;++z) for(int x=x0;x<=x1;++x)
        highest=std::max(highest,game.terrainHeight(x,z));
    assert(s.y+0.0001>=highest+3);
    assert(s.x>=4&&s.x<=123&&s.z>=4&&s.z<=123);
}

// An independent pinhole point projection and explicit sampled terrain line of
// sight. This checks visible ring points against actual output colors; it does
// not read the renderer's projection cache or raster image directly.
struct Point { double x,y,z; };
static bool lineClear(const Aviator& game,const Status& s,Point p,double margin) {
    const double dx=p.x-s.x,dy=p.y-s.y,dz=p.z-s.z;
    const int steps=std::max(1,int(std::ceil(std::sqrt(dx*dx+dz*dz)*32)));
    for(int i=1;i<steps;++i) {
        const double t=double(i)/steps;
        const double y=s.y+dy*t;
        if(y<=game.terrainHeight(int(std::floor(s.x+dx*t)),int(std::floor(s.z+dz*t)))+margin) return false;
    }
    return true;
}
static bool project(const Status& s,Point p,int& x,int& y) {
    const double sn=std::sin(s.heading),cs=std::cos(s.heading);
    const double dx=p.x-s.x,dz=p.z-s.z,up=p.y-s.y;
    const double lateral=dx*cs-dz*sn,depth=dx*sn+dz*cs;
    const double cp=std::cos(s.pitch),sp=std::sin(s.pitch);
    const double viewDepth=depth*cp+up*sp;
    if(viewDepth<2||depth>94) return false;
    x=int(std::lround(160+176*lateral/viewDepth));
    y=int(std::lround(114-176*(up*cp-depth*sp)/viewDepth));
    return x>=5&&x<315&&y>=35&&y<210;
}

int main(int argc,char**argv) {
    const std::string output=argc>1?argv[1]:".";
    auto game=std::make_unique<Aviator>();
    unsigned collisionChecks=0,visibleChecks=0,visibleMisses=0,frames=0;
    unsigned occlusionChecks=0,occlusionLeaks=0;
    uint64_t frameHash=1469598103934665603ull;
    std::printf("{\n  \"scope\": \"ordinary-input courses, independent collision and camera witnesses\",\n  \"courses\": [\n");
    for(unsigned scene=0;scene<3;++scene) {
        game->reset(scene,tangents::aviator::FixtureSeed);
        std::ofstream trace(output+"/aviator-"+std::to_string(scene)+"-input.csv");
        trace<<"tick,x_q256,y_q256,throttle_q256,held,pressed\n";
        unsigned tick=0,captured=0;
        for(;tick<15000&&!game->status().complete;++tick) {
            Input in=tangents::aviator::expeditionInput(*game);
            const int x=int(in.x*256),y=int(in.y*256),throttle=int(in.throttle*256);
            in.x=float(x)/256;in.y=float(y)/256;in.throttle=float(throttle)/256;
            trace<<tick<<','<<x<<','<<y<<','<<throttle<<','<<in.held<<','<<in.pressed<<'\n';
            game->tick(in);witnessClearance(*game);++collisionChecks;
            if(tick%30!=0) continue;
            ++frames;game->prepare(1,{});
            assert(game->projectionBoundsValid());
            std::array<uint16_t,Width*Height> pixels{}; // Host witness only.
            for(int row=0;row<Height;++row) {
                game->renderRow(row,0,Width,pixels.data()+row*Width);
                for(int x=0;x<Width;++x) {frameHash^=pixels[row*Width+x];frameHash*=1099511628211ull;}
            }
            if(captured<36) {
                char name[64];std::snprintf(name,sizeof(name),"/aviator-%u-%03u.ppm",scene,captured++);
                save(*game,output+name);
            }
            const auto s=game->status();
            const auto goal=game->gate(game->nextGate());
            const double sn=std::sin(s.heading),cs=std::cos(s.heading);
            for(int angle=0;angle<12;++angle) {
                const double a=angle*6.283185307179586/12;
                const double lateral=goal.radius*std::cos(a),height=goal.radius*std::sin(a);
                Point p{goal.x+cs*lateral,goal.altitude+height,goal.z-sn*lateral};
                int px=0,py=0;
                if(!project(s,p,px,py)||!lineClear(*game,s,p,2.0)) continue;
                ++visibleChecks;
                bool found=false;
                for(int dy=-4;dy<=4;++dy) for(int dx=-4;dx<=4;++dx)
                    if(pixels[(py+dy)*Width+px+dx]==rgb565(120,242,216)) found=true;
                if(!found) {
                    ++visibleMisses;
                    std::fprintf(stderr,"ring miss scene=%u tick=%u gate=%u angle=%d pixel=%d,%d pose=%.3f,%.3f,%.3f heading=%.4f pitch=%.4f\n",scene,tick,game->nextGate(),angle,px,py,s.x,s.y,s.z,s.heading,s.pitch);
                }
            }
            const double gateDepth=(goal.x-s.x)*sn+(goal.z-s.z)*cs;
            const double cp=std::cos(s.pitch),sp=std::sin(s.pitch);
            for(int py=35;py<210;py+=3) for(int px=5;px<315;px+=3) {
                if(pixels[py*Width+px]!=rgb565(120,242,216)) continue;
                const double right=double(px-160)/176,up=double(114-py)/176;
                const double worldForward=cp-up*sp;
                if(worldForward<=0||gateDepth<=0) continue;
                const double scale=gateDepth/worldForward;
                const double lateral=right*scale,height=(sp+up*cp)*scale;
                const Point point{s.x+sn*gateDepth+cs*lateral,s.y+height,s.z+cs*gateDepth-sn*lateral};
                ++occlusionChecks;
                if(!lineClear(*game,s,point,-1.5)) {
                    ++occlusionLeaks;
                    std::fprintf(stderr,"terrain leak scene=%u tick=%u gate=%u pixel=%d,%d\n",scene,tick,game->nextGate(),px,py);
                }
            }
        }
        assert(game->status().complete);
        std::printf("    {\"scene\": %u, \"ticks\": %u, \"collisions\": %u, \"trace\": \"aviator-%u-input.csv\"}%s\n",scene,tick,game->status().collisions,scene,scene==2?"":",");
    }
    // Preserve quantified render witness misses, do not turn a tolerance into a
    // universal geometry claim. Independent collision assertions remain strict.
    std::printf("  ],\n  \"collision_assertions\": %u,\n  \"actual_frames\": %u,\n  \"visible_ring_points\": %u,\n  \"visible_ring_misses_with_4px_tolerance\": %u,\n  \"terrain_occlusion_checks\": %u,\n  \"terrain_occlusion_leaks_with_1_5_unit_margin\": %u,\n  \"frame_sequence_hash\": \"%016llx\"\n}\n",collisionChecks,frames,visibleChecks,visibleMisses,occlusionChecks,occlusionLeaks,(unsigned long long)frameHash);
    return visibleMisses||occlusionLeaks?2:0;
}
