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
using namespace tangents;
using aviator::Aviator;
using Clock=std::chrono::steady_clock;
struct RayResult { double minimumGap=1000,firstDepth=96; unsigned samples=0; bool hit=false; };
static RayResult directRay(const Aviator& game,const Status& state,int x,int y) {
    // Independent pinhole camera rotation. This is a heightfield ray marcher,
    // not general volumetric geometry; it reads only public terrain authority.
    const double right=double(x-160)/176,up=double(114-y)/176;
    const double sn=std::sin(state.heading),cs=std::cos(state.heading);
    const double cp=std::cos(state.pitch),sp=std::sin(state.pitch);
    const double forward=cp-up*sp;
    assert(forward>0);
    const double vx=sn+cs*right/forward,vz=cs-sn*right/forward;
    const double vy=(sp+up*cp)/forward;
    RayResult result;
    for(double depth=.25;depth<=96;) {
        const double wx=state.x+vx*depth,wz=state.z+vz*depth;
        const int ix=int(std::floor(wx)),iz=int(std::floor(wz));
        if(ix<0||iz<0||ix>=Aviator::MapSide||iz>=Aviator::MapSide)break;
        const double gap=state.y+vy*depth-game.terrainHeight(ix,iz);
        result.minimumGap=std::min(result.minimumGap,gap);++result.samples;
        if(gap<=0&&!result.hit){result.hit=true;result.firstDepth=depth;}
        // Once the ray enters a conservatively eroded column, every tested
        // classification margin has a hit; no further traversal is required.
        if(gap<=-1.5)break;
        depth+=depth<8?.25:depth<48?.5:1.;
    }
    return result;
}
static bool terrainIndex(uint8_t code){return code>0&&code<193;}
static bool unambiguous(const Aviator& game,int x,int y,bool terrain) {
    if(x<2||x>=Width-2||y<2||y>=Height-2)return false;
    for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx){
        const auto code=game.outputIndex(x+dx,y+dy);
        if(code>=225||terrainIndex(code)!=terrain)return false;
    }
    return true;
}
static double ms(Clock::time_point start){return std::chrono::duration<double,std::milli>(Clock::now()-start).count();}
static void rgb(uint16_t pixel,unsigned char* out){
    out[0]=uint8_t((pixel>>11)*255/31);out[1]=uint8_t(((pixel>>5)&63)*255/63);out[2]=uint8_t((pixel&31)*255/31);
}
int main(int argc,char**argv) {
    const std::string output=argc>1?argv[1]:"";
    auto game=std::make_unique<Aviator>();
    std::ofstream csv;
    if(!output.empty()){
        csv.open(output+"/camera-comparison.csv");assert(csv.good());
        csv<<"scene,pose,pitch_deg,altitude,reference_ms,direct_ray_ms,reference_samples,direct_samples,stable_test_pixels,reference_terrain_without_ray_hit,reference_sky_with_eroded_ray_hit,reference_hash\n";
    }
    unsigned poses=0;uint64_t totalSamples=0,tested=0,falseTerrain=0,falseSky=0;
    std::printf("{\"scope\":\"ordinary hover/climb/descent poses; independent dense pinhole rays against actual heightfield; classification margin 1.5 units and 2px silhouette exclusion\",\"poses\":[\n");
    for(unsigned scene:{0u,3u,4u,5u,6u,7u}) {
        game->reset(uint8_t(scene),aviator::FixtureSeed);
        Input stop;stop.pressed=Action;game->tick(stop);for(int t=0;t<60;++t)game->tick({});
        for(unsigned pose=0;pose<4;++pose) {
            if(pose){Input input;input.y=pose==1?1.f:pose==2?-1.f:0.f;for(int t=0;t<90;++t)game->tick(input);}
            assert(game->invariant());
            RenderSettings settings;settings.quality=Quality::Reference;
            auto start=Clock::now();game->prepare(1,settings);
            std::array<uint16_t,Width> row{};
            uint64_t referenceHash=1469598103934665603ull;
            for(int y=0;y<Height;++y){game->renderRow(y,0,Width,row.data());for(auto p:row){referenceHash^=p;referenceHash*=1099511628211ull;}}
            const double referenceMs=ms(start);
            assert(game->projectionBoundsValid());
            const auto state=game->status();
            FILE* original=nullptr;FILE* alternative=nullptr;
            if(!output.empty()) {
                const auto stem=output+"/camera-"+std::to_string(scene)+"-"+std::to_string(pose);
                original=std::fopen((stem+"-production.ppm").c_str(),"wb");
                alternative=std::fopen((stem+"-direct-mask.ppm").c_str(),"wb");
                assert(original&&alternative);
                std::fputs("P6\n320 240\n255\n",original);std::fputs("P6\n320 240\n255\n",alternative);
            }
            uint64_t samples=0,count=0,terrainMismatch=0,skyMismatch=0;
            double directMs=0;
            for(int y=0;y<Height;++y) {
                std::array<unsigned char,Width*3> actual{},mask{};
                game->renderRow(y,0,Width,row.data());
                for(int x=0;x<Width;++x) {
                    start=Clock::now();const auto ray=directRay(*game,state,x,y);directMs+=ms(start);
                    samples+=ray.samples;
                    const auto index=game->outputIndex(x,y);
                    const bool terrain=terrainIndex(index);
                    const bool stable=index<225&&unambiguous(*game,x,y,terrain);
                    if(stable){
                        ++count;
                        if(terrain&&ray.minimumGap>1.5)++terrainMismatch;
                        if(!terrain&&ray.minimumGap<=-1.5)++skyMismatch;
                    }
                    rgb(row[x],actual.data()+x*3);
                    const unsigned char shade=ray.hit?uint8_t(225-std::min(180,int(ray.firstDepth*1.8))):12;
                    mask[x*3]=shade;mask[x*3+1]=shade;mask[x*3+2]=shade;
                    if(stable&&((terrain&&ray.minimumGap>1.5)||(!terrain&&ray.minimumGap<=-1.5))){
                        mask[x*3]=255;mask[x*3+1]=70;mask[x*3+2]=45;
                    }
                }
                if(original){assert(std::fwrite(actual.data(),1,actual.size(),original)==actual.size());assert(std::fwrite(mask.data(),1,mask.size(),alternative)==mask.size());}
            }
            if(original){assert(std::fclose(original)==0);assert(std::fclose(alternative)==0);}
            if(csv.is_open())csv<<scene<<','<<pose<<','<<state.pitch*57.295779513<<','<<state.y<<','<<referenceMs<<','<<directMs<<','<<game->counters().terrainSamples<<','<<samples<<','<<count<<','<<terrainMismatch<<','<<skyMismatch<<','<<referenceHash<<'\n';
            std::printf("%s{\"scene\":%u,\"pose\":%u,\"pitch_degrees\":%.5f,\"altitude\":%.5f,\"reference_prepare_rows_hash_ms\":%.6f,\"direct_ray_kernel_with_clock_ms\":%.6f,\"reference_samples\":%u,\"direct_samples\":%llu,\"stable_pixels\":%llu,\"terrain_without_ray_hit\":%llu,\"sky_with_eroded_ray_hit\":%llu,\"reference_hash\":\"%016llx\"}",poses?",\n":"",scene,pose,state.pitch*57.295779513,state.y,referenceMs,directMs,game->counters().terrainSamples,(unsigned long long)samples,(unsigned long long)count,(unsigned long long)terrainMismatch,(unsigned long long)skyMismatch,(unsigned long long)referenceHash);
            ++poses;totalSamples+=samples;tested+=count;falseTerrain+=terrainMismatch;falseSky+=skyMismatch;
        }
    }
    std::printf("\n],\"pose_count\":%u,\"stable_pixel_comparisons\":%llu,\"dense_ray_samples\":%llu,\"terrain_disagreements\":%llu,\"sky_disagreements\":%llu,\"selection\":\"retain bounded inverse-pitch projection; direct-ray alternative has a distinct denser sampling workload and requires separate target feasibility\",\"comparison_is_not_like_for_like_speedup\":true,\"host_row_buffers_bytes\":%zu,\"host_mode_plus_explicit_rows_bytes\":%zu,\"production_image_removed\":false,\"physical_timing\":false}\n",poses,(unsigned long long)tested,(unsigned long long)totalSamples,(unsigned long long)falseTerrain,(unsigned long long)falseSky,sizeof(std::array<uint16_t,Width>)+2*sizeof(std::array<unsigned char,Width*3>),sizeof(Aviator)+sizeof(std::array<uint16_t,Width>)+2*sizeof(std::array<unsigned char,Width*3>));
}
