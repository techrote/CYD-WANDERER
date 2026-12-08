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
using Frame=std::array<uint16_t,Width*Height>;
static double micros(Clock::time_point start){return std::chrono::duration<double,std::micro>(Clock::now()-start).count();}
static uint64_t hash(const Frame& pixels){uint64_t h=1469598103934665603ull;for(auto p:pixels){h^=p;h*=1099511628211ull;}return h;}
static double percentile(std::vector<double> values,double p){std::sort(values.begin(),values.end());return values[std::min(values.size()-1,size_t(p*values.size()))];}
int main(int argc,char**argv) {
    const std::string path=argc>1?argv[1]:"flight-phase-samples.csv";
    std::ofstream csv(path);assert(csv.good());
    csv<<"scene,frame,order,quality,prepare_us,rows_us,total_us,samples,spans,pixels,frame_hash,complete,stage,altitude,clearance\n";
    std::array<std::unique_ptr<Aviator>,3> games;
    for(auto& game:games)game=std::make_unique<Aviator>();
    auto frames=std::make_unique<std::array<Frame,3>>();
    unsigned matched=0,fastChanged=0,records=0;
    std::printf("{\"scope\":\"same scene seed input and output size; rotating quality order; phase timers exclude ticks hashing I/O and LCD\",\"warmup_frames\":8,\"retained_frames_per_scene\":144,\"ticks_per_frame\":26,\"interpolation\":0.5,\"scenes\":[\n");
    for(unsigned scene=0;scene<Aviator::SceneCount;++scene) {
        for(auto& game:games)game->reset(uint8_t(scene),aviator::FixtureSeed);
        std::vector<double> prepare[3],rows[3],total[3];
        unsigned orders[3][3]{};
        for(unsigned frame=0;frame<152;++frame) {
            for(unsigned tick=0;tick<26;++tick) {
                const Input input=aviator::expeditionInput(*games[0]);
                for(auto& game:games)game->tick(input);
            }
            const auto state=games[0]->stateHash();
            assert(state==games[1]->stateHash()&&state==games[2]->stateHash());
            double prep[3]{},rowTime[3]{};
            for(unsigned order=0;order<3;++order) {
                const unsigned q=(frame+order)%3;
                RenderSettings settings;settings.quality=Quality(q);
                auto start=Clock::now();games[q]->prepare(.5f,settings);prep[q]=micros(start);
                start=Clock::now();
                for(int y=0;y<Height;++y)games[q]->renderRow(y,0,Width,(*frames)[q].data()+y*Width);
                rowTime[q]=micros(start);
                assert(games[q]->projectionBoundsValid()&&games[q]->stateHash()==state);
                if(frame>=8) {
                    ++orders[q][order];
                    prepare[q].push_back(prep[q]);rows[q].push_back(rowTime[q]);total[q].push_back(prep[q]+rowTime[q]);
                    const auto work=games[q]->counters();const auto status=games[q]->status();
                    csv<<scene<<','<<frame-8<<','<<order<<','<<q<<','<<prep[q]<<','<<rowTime[q]<<','<<prep[q]+rowTime[q]<<','<<work.terrainSamples<<','<<work.spans<<','<<work.pixels<<','<<hash((*frames)[q])<<','<<unsigned(status.complete)<<','<<games[q]->missionStage()<<','<<status.y<<','<<status.clearance<<'\n';
                    ++records;
                }
            }
            assert((*frames)[0]==(*frames)[1]);++matched;
            if((*frames)[0]!=(*frames)[2])++fastChanged;
        }
        std::printf("%s{\"scene\":%u,\"name\":\"%s\",\"qualities\":[",scene?",\n":"",scene,Aviator::sceneName(uint8_t(scene)));
        for(unsigned q=0;q<3;++q) {
            for(unsigned order=0;order<3;++order)assert(orders[q][order]==48);
            std::printf("%s{\"quality\":%u,\"prepare_us_p50\":%.4f,\"prepare_us_p95\":%.4f,\"prepare_us_p99\":%.4f,\"rows_us_p50\":%.4f,\"rows_us_p95\":%.4f,\"rows_us_p99\":%.4f,\"total_us_p50\":%.4f,\"total_us_p95\":%.4f,\"total_us_p99\":%.4f,\"order_counts\":[48,48,48]}",q?",":"",q,percentile(prepare[q],.5),percentile(prepare[q],.95),percentile(prepare[q],.99),percentile(rows[q],.5),percentile(rows[q],.95),percentile(rows[q],.99),percentile(total[q],.5),percentile(total[q],.95),percentile(total[q],.99));
        }
        std::printf("]}");
    }
    std::printf("\n],\"raw_records\":%u,\"reference_balanced_exact_frames\":%u,\"fast_changed_frames_including_warmup\":%u,\"mode_bytes\":%zu,\"production_extra_benchmark_storage\":0,\"host_capture_bytes\":%zu,\"physical_timing\":false}\n",records,matched,fastChanged,sizeof(Aviator),sizeof(*frames));
}
