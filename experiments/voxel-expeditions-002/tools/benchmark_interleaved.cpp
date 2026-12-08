// Host-only matched comparison. Full RGB565 capture arrays never enter firmware.
#include "../common/engine.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <new>
#include <stdexcept>
#include <string>
#include <vector>

using namespace tangents;
namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;
using Frame = std::array<uint16_t, Width * Height>;
constexpr uint32_t Seed = 0x12345678u;
constexpr unsigned Warmup = 8, Samples = 120, Frames = Warmup + Samples;
constexpr float Alpha = .5f;

double us(Clock::time_point a, Clock::time_point b) {
    return std::chrono::duration<double, std::micro>(b - a).count();
}
Clock::time_point stamp() {
    std::atomic_signal_fence(std::memory_order_seq_cst);
    const auto result = Clock::now();
    std::atomic_signal_fence(std::memory_order_seq_cst);
    return result;
}
void require(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}
double percentile(std::vector<double> values, double fraction) {
    require(!values.empty(), "Empty timing distribution");
    std::sort(values.begin(), values.end());
    const size_t rank = size_t(std::ceil(fraction * double(values.size())));
    return values[std::min(values.size() - 1, rank ? rank - 1 : 0)];
}
void distribution(std::ostream& out, const std::vector<double>& values, const char* unit = "us") {
    double sum = 0; for (double value : values) sum += value;
    out << "{\"n\":" << values.size() << ",\"unit\":" << std::quoted(unit)
        << ",\"min\":" << *std::min_element(values.begin(), values.end())
        << ",\"mean\":" << sum / values.size()
        << ",\"p50\":" << percentile(values, .5)
        << ",\"p95\":" << percentile(values, .95)
        << ",\"p99\":" << percentile(values, .99)
        << ",\"max\":" << *std::max_element(values.begin(), values.end()) << '}';
}
uint32_t hashFrame(const Frame& pixels) {
    uint32_t hash = 2166136261u;
    for (uint16_t pixel : pixels) {
        hash = (hash ^ uint8_t(pixel)) * 16777619u;
        hash = (hash ^ uint8_t(pixel >> 8)) * 16777619u;
    }
    return hash;
}
bool sameStatus(const Status& a, const Status& b) {
    return a.ticks == b.ticks && a.seed == b.seed && a.collected == b.collected &&
        a.total == b.total && a.collisions == b.collisions && a.scene == b.scene &&
        a.complete == b.complete && a.grounded == b.grounded && a.x == b.x &&
        a.y == b.y && a.z == b.z && a.heading == b.heading && a.pitch == b.pitch &&
        a.speed == b.speed && a.clearance == b.clearance;
}
bool sameWork(const WorkCounters& a, const WorkCounters& b) {
    return a.terrainSamples == b.terrainSamples && a.spans == b.spans &&
        a.pixels == b.pixels && a.faces == b.faces;
}
Input inputFor(unsigned mode, unsigned frame) {
    // Preserves the original native lab's ordinary input pattern. The longer
    // run extends it; quality never changes simulation inputs.
    Input input;
    if (frame > 16) { input.x = .22f; if (mode == 0) input.y = .1f; }
    return input;
}
struct Sample {
    unsigned mode = 0, scene = 0, frame = 0, order = 0, quality = 0;
    Input input{}; uint32_t ticks = 0, hash = 0, fastDifference = 0;
    double prepare = 0, rows = 0, tick1 = 0, tick2 = 0;
    WorkCounters work{};
};
struct ResetSample { unsigned mode, scene, iteration, order, quality; double duration; };
struct QualityResult {
    std::vector<double> reset, tick, prepare, rows, total;
    std::array<std::vector<double>, 4> work;
    std::array<unsigned, 3> orderCounts{};
    uint32_t lastHash = 0;
};
struct CaseResult {
    unsigned mode = 0, scene = 0;
    size_t arenaBytes = 0;
    std::string name;
    std::array<QualityResult, 3> qualities;
    std::vector<double> referenceOverBalanced, balancedOverFast;
    unsigned parityFrames = 0, fastChangedFrames = 0, fastMaxPixels = 0;
    uint64_t fastChangedPixels = 0;
    Status finalStatus{};
};

int main(int argc, char** argv) try {
    const fs::path output = argc > 1 ? argv[1] : "build/benchmarks-interleaved/run";
    fs::create_directories(output);
    std::vector<double> constructorTimes, clockTimes;
    constructorTimes.reserve(Samples); clockTimes.reserve(Samples);
    // Engine's public constructor always constructs its default Aviator scene.
    // Placement storage excludes allocator latency. Scene reset is separate.
    alignas(Engine) std::array<unsigned char, sizeof(Engine)> objectStorage{};
    volatile uint32_t constructionWitness = 0;
    for (unsigned iteration = 0; iteration < Frames; ++iteration) {
        const auto clockA = stamp(), clockB = stamp();
        const auto start = stamp();
        Engine* probe = new(objectStorage.data()) Engine;
        const auto end = stamp();
        constructionWitness ^= probe->status().seed;
        probe->~Engine();
        if (iteration >= Warmup) { constructorTimes.push_back(us(start, end)); clockTimes.push_back(us(clockA, clockB)); }
    }
    (void)constructionWitness;
    std::vector<CaseResult> cases;
    std::vector<Sample> raw;
    std::vector<ResetSample> resets;
    cases.reserve(20); raw.reserve(20 * Frames * 3); resets.reserve(20 * Frames * 3);
    for (unsigned mode = 0; mode < 3; ++mode) {
        const unsigned sceneCount = Engine::sceneCountFor(Mode(mode));
        for (unsigned scene = 0; scene < sceneCount; ++scene) {
            CaseResult result; result.mode = mode; result.scene = scene;
            std::array<std::unique_ptr<Engine>, 3> engines;
            auto images = std::make_unique<std::array<Frame, 3>>();
            for (unsigned quality = 0; quality < 3; ++quality) {
                engines[quality] = std::make_unique<Engine>();
                auto& engine = *engines[quality];
                require(engine.select(Mode(mode), uint8_t(scene), Seed), "Scene selection failed");
                require(engine.sceneCount() == sceneCount, "Scene count changed; update benchmark fixture");
                engine.quality(Quality(quality)); engine.calm(true); engine.guidance(true);
                auto& q = result.qualities[quality];
                q.reset.reserve(Samples); q.tick.reserve(Samples * 2);
                q.prepare.reserve(Samples); q.rows.reserve(Samples); q.total.reserve(Samples);
                for (auto& counter : q.work) counter.reserve(Samples);
            }
            result.name = engines[0]->sceneName(uint8_t(scene));
            result.arenaBytes = engines[0]->arenaBytes();
            for (unsigned iteration = 0; iteration < Frames; ++iteration) {
                for (unsigned order = 0; order < 3; ++order) {
                    const unsigned quality = (iteration + mode + scene + order) % 3;
                    const auto start = stamp();
                    const bool reset = engines[quality]->select(Mode(mode), uint8_t(scene), Seed);
                    const auto end = stamp();
                    require(reset, "Scene reset failed");
                    const double elapsed = us(start, end);
                    resets.push_back({mode, scene, iteration, order, quality, elapsed});
                    if (iteration >= Warmup) result.qualities[quality].reset.push_back(elapsed);
                }
            }
            for (unsigned frame = 0; frame < Frames; ++frame) {
                std::array<Sample, 3> samples;
                const Input input = inputFor(mode, frame);
                for (unsigned order = 0; order < 3; ++order) {
                    const unsigned quality = (frame + mode + scene + order) % 3;
                    auto& engine = *engines[quality]; auto& sample = samples[quality];
                    sample.mode = mode; sample.scene = scene; sample.frame = frame;
                    sample.order = order; sample.quality = quality; sample.input = input;
                    const auto tickA = stamp(); engine.step(input); const auto tickB = stamp();
                    engine.step(input); const auto tickC = stamp();
                    sample.tick1 = us(tickA, tickB); sample.tick2 = us(tickB, tickC);
                    const auto prepareA = stamp(); const bool begun = engine.beginFrame(Alpha); const auto prepareB = stamp();
                    require(begun, "Frame preparation rejected");
                    const auto rowsA = stamp();
                    for (int y = 0; y < Height; ++y) engine.renderRow(y, 0, Width, (*images)[quality].data() + y * Width);
                    const auto rowsB = stamp();
                    engine.endFrame();
                    sample.prepare = us(prepareA, prepareB); sample.rows = us(rowsA, rowsB);
                }
                // Hashes, comparisons, work/status reads and vector writes are
                // outside both renderer timing regions for every variant.
                const std::string identity = "mode=" + std::to_string(mode) + " scene=" + std::to_string(scene) + " frame=" + std::to_string(frame);
                const auto mismatch = std::mismatch((*images)[0].begin(), (*images)[0].end(), (*images)[1].begin());
                require(mismatch.first == (*images)[0].end(), "Reference/Balanced pixel mismatch: " + identity + " pixel=" + std::to_string(mismatch.first - (*images)[0].begin()));
                const Status referenceStatus = engines[0]->status();
                require(sameStatus(referenceStatus, engines[1]->status()) && sameStatus(referenceStatus, engines[2]->status()), "Quality changed simulation authority: " + identity);
                ++result.parityFrames;
                unsigned changed = 0;
                for (size_t pixel = 0; pixel < (*images)[1].size(); ++pixel) changed += (*images)[1][pixel] != (*images)[2][pixel];
                if (mode == 2) {
                    require(changed == 0, "Isometric Fast alias pixel mismatch: " + identity);
                    require(sameWork(engines[1]->counters(), engines[2]->counters()), "Isometric Fast alias work mismatch: " + identity);
                }
                if (frame >= Warmup) {
                    result.fastChangedFrames += changed != 0;
                    result.fastChangedPixels += changed;
                    result.fastMaxPixels = std::max(result.fastMaxPixels, changed);
                }
                for (unsigned quality = 0; quality < 3; ++quality) {
                    auto& sample = samples[quality]; auto& q = result.qualities[quality];
                    sample.hash = hashFrame((*images)[quality]); sample.ticks = engines[quality]->status().ticks;
                    sample.work = engines[quality]->counters(); sample.fastDifference = changed;
                    raw.push_back(sample); q.lastHash = sample.hash;
                    if (frame >= Warmup) {
                        q.tick.push_back(sample.tick1); q.tick.push_back(sample.tick2);
                        q.prepare.push_back(sample.prepare); q.rows.push_back(sample.rows); q.total.push_back(sample.prepare + sample.rows);
                        const uint32_t counters[] = {sample.work.terrainSamples, sample.work.spans, sample.work.pixels, sample.work.faces};
                        for (unsigned k = 0; k < 4; ++k) q.work[k].push_back(counters[k]);
                        ++q.orderCounts[sample.order];
                    }
                }
                if (frame >= Warmup) {
                    result.referenceOverBalanced.push_back((samples[0].prepare + samples[0].rows) / (samples[1].prepare + samples[1].rows));
                    result.balancedOverFast.push_back((samples[1].prepare + samples[1].rows) / (samples[2].prepare + samples[2].rows));
                }
            }
            for (auto& engine : engines) require(engine->metrics().rejectedMutations == 0, "Rejected authority mutation in benchmark");
            if (mode != 2) require(result.fastChangedFrames > 0, "Expected explicit Fast tradeoff absent from all retained frames");
            result.finalStatus = engines[0]->status();
            std::cout << "qualified mode=" << mode << " scene=" << scene << " exact_frames=" << result.parityFrames << " Fast_changed_frames=" << result.fastChangedFrames << '\n';
            cases.push_back(std::move(result));
        }
    }
    std::ofstream csv(output / "frame-samples.csv"); csv << std::setprecision(10);
    csv << "mode,scene,seed,frame,warmup,order,quality,ticks,alpha,input_x,input_y,input_throttle,held,pressed,tick1_us,tick2_us,prepare_us,rows_us,compute_total_us,terrain_samples,spans,pixels,faces,rgb565_fnv32,fast_vs_balanced_changed_pixels\n";
    for (const auto& s : raw) csv << s.mode << ',' << s.scene << ',' << Seed << ',' << s.frame << ',' << (s.frame < Warmup) << ',' << s.order << ',' << s.quality << ',' << s.ticks << ',' << Alpha << ',' << s.input.x << ',' << s.input.y << ',' << s.input.throttle << ',' << s.input.held << ',' << s.input.pressed << ',' << s.tick1 << ',' << s.tick2 << ',' << s.prepare << ',' << s.rows << ',' << s.prepare + s.rows << ',' << s.work.terrainSamples << ',' << s.work.spans << ',' << s.work.pixels << ',' << s.work.faces << ',' << s.hash << ',' << s.fastDifference << '\n';
    std::ofstream resetCsv(output / "reset-samples.csv"); resetCsv << std::setprecision(10);
    resetCsv << "mode,scene,seed,iteration,warmup,order,quality,reset_us\n";
    for (const auto& s : resets) resetCsv << s.mode << ',' << s.scene << ',' << Seed << ',' << s.iteration << ',' << (s.iteration < Warmup) << ',' << s.order << ',' << s.quality << ',' << s.duration << '\n';
    std::ofstream report(output / "benchmark.json"); report << std::setprecision(10);
    report << "{\"result\":\"PASS\",\"scope\":\"Host sequential C++ compute; no LCD, DMA, scheduler cadence or board FPS claim\",\"samples_per_quality_scene\":120,\"warmup_frames\":8,\"ticks_per_frame\":2,\"alpha\":0.5,\"seed\":" << Seed
        << ",\"order\":\"(frame+mode+scene+order)%3; every quality occupies every timed position exactly 40 times\",\"percentile\":\"nearest rank\",\"prepare_scope\":\"Engine beginFrame including mode prepare and shared HUD formatting\",\"rows_scope\":\"240 real Engine renderRow calls, including shared overlay, excluding hash/parity/endFrame\",\"compute_total_scope\":\"prepare+rows; excludes tick, hash, parity, transfer and pacing\",\"parallel_workers\":false,\"engine_bytes\":" << sizeof(Engine)
        << ",\"construction_scope\":\"Placement Engine constructor initializes default Aviator; no allocator latency; not per-scene reset\",\"construction_default_engine\":";
    distribution(report, constructorTimes); report << ",\"clock_pair_overhead\":"; distribution(report, clockTimes);
    report << ",\"cases\":[\n";
    bool firstCase = true;
    for (const auto& c : cases) {
        if (!firstCase) report << ",\n";
        firstCase = false;
        report << "{\"mode\":" << c.mode << ",\"scene\":" << c.scene << ",\"name\":" << std::quoted(c.name) << ",\"arena_bytes\":" << c.arenaBytes << ",\"exact_reference_balanced_frames\":" << c.parityFrames
            << ",\"final_ticks\":" << c.finalStatus.ticks << ",\"final_collisions\":" << c.finalStatus.collisions << ",\"fast_alias\":" << (c.mode == 2 ? "true" : "false")
            << ",\"fast_semantics\":" << std::quoted(c.mode == 0 ? "Double depth steps; same raster and far limit; explicit geometry sampling reduction" : c.mode == 1 ? "Same occupancy and collision; omits front-face micro-detail shading" : "Exact alias of Balanced geometry, cache, imagery and work")
            << ",\"fast_changed_retained_frames\":" << c.fastChangedFrames << ",\"fast_changed_pixels_sum\":" << c.fastChangedPixels << ",\"fast_changed_pixels_max\":" << c.fastMaxPixels << ",\"paired_reference_over_balanced_compute\":";
        distribution(report, c.referenceOverBalanced, "ratio"); report << ",\"paired_balanced_over_fast_compute\":"; distribution(report, c.balancedOverFast, "ratio");
        report << ",\"qualities\":[";
        for (unsigned quality = 0; quality < 3; ++quality) {
            if (quality) report << ',';
            const auto& q = c.qualities[quality];
            report << "{\"quality\":" << quality << ",\"order_counts\":[" << q.orderCounts[0] << ',' << q.orderCounts[1] << ',' << q.orderCounts[2] << "],\"reset\":"; distribution(report, q.reset);
            report << ",\"tick\":"; distribution(report, q.tick); report << ",\"prepare\":"; distribution(report, q.prepare);
            report << ",\"rows\":"; distribution(report, q.rows); report << ",\"compute_total\":"; distribution(report, q.total);
            const char* names[] = {"terrain_samples", "spans", "pixels", "faces"};
            report << ",\"mode_reported_work\":{";
            for (unsigned k = 0; k < 4; ++k) { if (k) report << ','; report << std::quoted(names[k]) << ':'; distribution(report, q.work[k], "count"); }
            report << "},\"last_rgb565_fnv32\":" << q.lastHash << '}';
        }
        report << "]}";
    }
    report << "\n]}\n";
    require(bool(report) && bool(csv) && bool(resetCsv), "Failed to write benchmark outputs");
    std::cout << "PASS: 896 Reference/Balanced full-frame comparisons; 128 Isometric Fast alias comparisons.\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << "INTERLEAVED BENCHMARK FAILED: " << error.what() << '\n'; return 1;
}
