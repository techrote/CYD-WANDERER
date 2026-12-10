#include "aviator.hpp"
#include "fixture.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <memory>
#include <string>
#include <vector>
using namespace tangents;
using aviator::Aviator;
using Clock=std::chrono::steady_clock;
// A deliberately bounded alternative to the indexed source image. It is only
// a research witness. Production does not allocate this second arena.
struct CompactColumns {
    static constexpr unsigned Capacity=64, RawColumns=32;
    struct Run{uint8_t end=0,color=0;};
    std::array<std::array<Run,Capacity>,Width> runs{};
    std::array<std::array<uint8_t,Height>,RawColumns> raw{};
    std::array<uint8_t,Width> count{},rawIndex{};
    unsigned overflow=0,refused=0,maxRuns=0,totalRuns=0;
    void encode(const Aviator& game){
        overflow=refused=maxRuns=totalRuns=0;
        for(int x=0;x<Width;++x) {
            unsigned n=0;uint8_t color=game.sourceIndex(x,0);
            for(int y=1;y<=Height;++y) {
                const uint8_t next=y<Height?game.sourceIndex(x,y):0;
                if(y==Height||next!=color) {
                    if(n<Capacity)runs[x][n]={uint8_t(y-1),color};
                    ++n;color=next;
                }
            }
            maxRuns=std::max(maxRuns,n);totalRuns+=n;
            count[x]=uint8_t(std::min(n,Capacity));rawIndex[x]=255;
            if(n>Capacity){
                ++overflow;
                if(overflow<=RawColumns){rawIndex[x]=uint8_t(overflow-1);for(int y=0;y<Height;++y)raw[overflow-1][y]=game.sourceIndex(x,y);}
                else {++refused;count[x]=0;}
            }
        }
    }
    bool sample(int x,int y,uint8_t& color)const{
        if(rawIndex[x]!=255){color=raw[rawIndex[x]][y];return true;}
        if(!count[x])return false;
        unsigned begin=0,end=count[x]-1;
        while(begin<end){const unsigned mid=(begin+end)/2;if(y>runs[x][mid].end)begin=mid+1;else end=mid;}
        color=runs[x][begin].color;return true;
    }
};
static double ms(Clock::time_point begin){return std::chrono::duration<double,std::milli>(Clock::now()-begin).count();}
static double quantile(std::vector<double> a,double p){std::sort(a.begin(),a.end());return a[std::min(a.size()-1,size_t(p*a.size()))];}
int main(int argc,char**argv){
    const std::string path=argc>1?argv[1]:"storage-samples.csv";
    std::ofstream csv(path);assert(csv.good());
    csv<<"scene,tick,total_runs,max_column_runs,raw_columns,refused_columns,encode_ms,source_read_ms,compact_read_ms,source_hash,compact_hash\n";
    auto game=std::make_unique<Aviator>();auto columns=std::make_unique<CompactColumns>();
    unsigned totalRefusals=0,frames=0,accepted=0,maxRuns=0,maxRaw=0;uint64_t verified=0;
    std::vector<double> enc,src,cmp;
    for(unsigned scene=0;scene<Aviator::SceneCount;++scene){
        game->reset(uint8_t(scene),aviator::FixtureSeed);
        for(unsigned tick=0;tick<3600;++tick){
            game->tick(aviator::expeditionInput(*game));
            if(tick%60)continue;
            game->prepare(float((tick/60)%5)/4,{});
            auto start=Clock::now();columns->encode(*game);const double encode=ms(start);
            uint64_t sourceHash=1469598103934665603ull,compactHash=sourceHash;
            double sourceTime=0,compactTime=0;
            for(unsigned k=0;k<2;++k){
                const bool compact=((tick/60+k)&1)!=0;start=Clock::now();
                uint64_t hash=1469598103934665603ull;
                for(int y=0;y<Height;++y)for(int x=0;x<Width;++x){
                    uint8_t color=0;bool valid=true;
                    if(compact)valid=columns->sample(x,y,color);else color=game->sourceIndex(x,y);
                    if(valid){hash^=color;hash*=1099511628211ull;}
                }
                const double elapsed=ms(start);
                if(compact){compactTime=elapsed;compactHash=hash;}else{sourceTime=elapsed;sourceHash=hash;}
            }
            if(!columns->refused){assert(sourceHash==compactHash);++accepted;verified+=Width*Height;}
            totalRefusals+=columns->refused;maxRuns=std::max(maxRuns,columns->maxRuns);maxRaw=std::max(maxRaw,columns->overflow);++frames;
            enc.push_back(encode);src.push_back(sourceTime);cmp.push_back(compactTime);
            csv<<scene<<','<<tick<<','<<columns->totalRuns<<','<<columns->maxRuns<<','<<columns->overflow<<','<<columns->refused<<','<<encode<<','<<sourceTime<<','<<compactTime<<','<<sourceHash<<','<<compactHash<<'\n';
        }
    }
    std::printf("{\"prototype\":\"64-run columns and 32 raw-column slots\",\"scope\":\"actual indexed source image; bounded host storage experiment only\",\"indexed_bytes\":%d,\"candidate_storage_bytes\":%zu,\"observed_peak_witness_bytes\":%zu,\"frames\":%u,\"capacity_accepted_frames\":%u,\"refused_column_total\":%u,\"max_runs_per_column\":%u,\"max_raw_columns\":%u,\"exactly_verified_source_pixels\":%llu,\"encode_ms_p50\":%.6f,\"encode_ms_p95\":%.6f,\"indexed_read_ms_p50\":%.6f,\"compact_read_ms_p50\":%.6f,\"production_selection\":\"NO-GO: capacity cannot prove arbitrary view safety; random row decode adds CPU and requires fallback ownership change\",\"physical_timing\":false}\n",Aviator::IndexedBytes,sizeof(CompactColumns),sizeof(Aviator)+sizeof(CompactColumns),frames,accepted,totalRefusals,maxRuns,maxRaw,(unsigned long long)verified,quantile(enc,.5),quantile(enc,.95),quantile(src,.5),quantile(cmp,.5));
}
