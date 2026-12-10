#include "aviator.hpp"
#include "fixture.hpp"
#include "../vendor/visions/include/visions/compute.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

using namespace tangents;
using tangents::aviator::Aviator;
using Clock=std::chrono::steady_clock;

// One persistent second worker, matching the intended ESP32 work-sharing
// lifetime. A job cannot escape forRows. It never allocates per dispatch.
class JoinedColumns final:public visions::ComputeExecutor {
    std::mutex mutex_;
    std::condition_variable ready_,joined_;
    Function function_=nullptr;
    void* context_=nullptr;
    unsigned begin_=0,end_=0;
    bool pending_=false,finished_=true,stop_=false;
    std::thread worker_;
public:
    unsigned calls=0;
    std::atomic<bool> working{false};
    JoinedColumns():worker_([this]{
        for(;;) {
            std::unique_lock<std::mutex> lock(mutex_);
            ready_.wait(lock,[this]{return pending_||stop_;});
            if(stop_) return;
            const auto fn=function_;auto* ctx=context_;
            const unsigned begin=begin_,end=end_;
            pending_=false;working=true;lock.unlock();
            fn(ctx,begin,end);
            lock.lock();working=false;finished_=true;joined_.notify_one();
        }
    }){}
    ~JoinedColumns() override {
        {std::lock_guard<std::mutex> lock(mutex_);stop_=true;ready_.notify_one();}
        worker_.join();
    }
    void forRows(unsigned rows,Function fn,void* ctx) override {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            assert(finished_&&!pending_&&!working);
            function_=fn;context_=ctx;begin_=rows/2;end_=rows;
            finished_=false;pending_=true;ready_.notify_one();
        }
        fn(ctx,0,rows/2);
        std::unique_lock<std::mutex> lock(mutex_);
        joined_.wait(lock,[this]{return finished_;});
        function_=nullptr;context_=nullptr;++calls;
        assert(!working);
    }
};

static uint64_t hashRows(const Aviator& game) {
    uint64_t hash=1469598103934665603ull;
    std::array<uint16_t,Width> row{};
    for(int y=0;y<Height;++y) {
        game.renderRow(y,0,Width,row.data());
        for(auto pixel:row) {hash^=pixel;hash*=1099511628211ull;}
    }
    return hash;
}
static double elapsed(Clock::time_point begin) {
    return std::chrono::duration<double,std::milli>(Clock::now()-begin).count();
}
static double percentile(std::vector<double>& samples,double fraction) {
    std::sort(samples.begin(),samples.end());
    return samples[std::min(samples.size()-1,size_t(fraction*samples.size()))];
}

int main() {
    auto game=std::make_unique<Aviator>();
    JoinedColumns executor;
    unsigned checks=0;
    std::printf("{\n  \"object_bytes\": %zu,\n  \"worker\": \"one persistent native std::thread, synchronous join\",\n  \"scope\": \"projection preparation only; rows measured separately; no LCD\",\n  \"fixtures\": [\n",sizeof(Aviator));
    unsigned fixture=0;
    for(unsigned scene=0;scene<Aviator::SceneCount;++scene) for(unsigned checkpoint: {240u,720u}) {
        game->reset(scene,tangents::aviator::FixtureSeed);
        for(unsigned tick=0;tick<checkpoint;++tick) game->tick(tangents::aviator::expeditionInput(*game));
        const uint64_t state=game->stateHash();
        for(unsigned quality=0;quality<3;++quality) {
            RenderSettings settings;settings.quality=Quality(quality);
            game->prepare(0.375f,settings);
            const auto expected=hashRows(*game);
            const auto work=game->counters();
            game->prepareParallel(0.375f,settings,&executor);
            assert(game->projectionBoundsValid());++checks;
            assert(hashRows(*game)==expected);++checks;
            assert(game->stateHash()==state&&!executor.working);++checks;
            assert(game->counters().terrainSamples==work.terrainSamples&&game->counters().spans==work.spans&&game->counters().pixels==work.pixels);++checks;
            std::vector<double> sequential,parallel,rowTimes;
            sequential.reserve(90);parallel.reserve(90);rowTimes.reserve(90);
            for(unsigned repeat=0;repeat<90;++repeat) {
                // Alternate order to avoid gifting one mode all warm-cache runs.
                for(unsigned k=0;k<2;++k) {
                    const bool useParallel=((repeat+k)&1)!=0;
                    const auto begin=Clock::now();
                    game->prepareParallel(0.375f,settings,useParallel?&executor:nullptr);
                    const double time=elapsed(begin);
                    (useParallel?parallel:sequential).push_back(time);
                }
                const auto begin=Clock::now();
                assert(hashRows(*game)==expected);++checks;
                rowTimes.push_back(elapsed(begin));
            }
            std::printf("    {\"scene\": %u, \"tick\": %u, \"quality\": %u, \"state_hash\": \"%016llx\", \"frame_hash\": \"%016llx\", \"samples\": %u, \"sequential_ms\": {\"p50\": %.5f, \"p95\": %.5f, \"p99\": %.5f}, \"joined_ms\": {\"p50\": %.5f, \"p95\": %.5f, \"p99\": %.5f}, \"rows_and_hash_ms_p50\": %.5f}%s\n",
                scene,checkpoint,quality,(unsigned long long)state,(unsigned long long)expected,work.terrainSamples,
                percentile(sequential,.50),percentile(sequential,.95),percentile(sequential,.99),
                percentile(parallel,.50),percentile(parallel,.95),percentile(parallel,.99),percentile(rowTimes,.5),++fixture==Aviator::SceneCount*2*3?"":",");
        }
        // The join has completed before scene storage is regenerated.
        assert(!executor.working);game->reset((scene+1)%Aviator::SceneCount,91);++checks;
    }
    for(unsigned i=0;i<90;++i) {
        game->reset(i%Aviator::SceneCount,i+1);game->prepareParallel(float(i%3)/2,{},&executor);
        assert(!executor.working&&game->invariant());++checks;
        game->cancelInput();
    }
    std::printf("  ],\n  \"assertions\": %u,\n  \"joined_jobs\": %u,\n  \"pixel_counter_state_parity\": true,\n  \"result\": \"PASS\"\n}\n",checks,executor.calls);
}
