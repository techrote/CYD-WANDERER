// Native independent witnesses for the real C++ core. No graphics mock-up.
#include "sideworld.hpp"
#include "fixtures.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <new>
#include <string>
#include <sstream>
#include <thread>

static std::atomic<uint64_t> allocations{0};
void* operator new(std::size_t bytes) { allocations.fetch_add(1); if (void* p = std::malloc(bytes)) return p; throw std::bad_alloc(); }
void* operator new[](std::size_t bytes) { return ::operator new(bytes); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }

using namespace tangents;
using namespace tangents::sideworld;
namespace {
unsigned checks = 0;
void require(bool condition, const char* description) {
    ++checks;
    if (!condition) { std::cerr << "FAIL: " << description << '\n'; std::exit(1); }
}
uint64_t frameHash(Sideworld& game, Quality quality = Quality::Balanced, bool calm = true, float alpha = 1) {
    game.prepare(alpha, {quality, calm, true});
    uint64_t hash = 1469598103934665603ull; uint16_t row[Width];
    for (int y = 0; y < Height; ++y) {
        game.renderRow(y, 0, Width, row);
        for (uint16_t value : row) { hash ^= value; hash *= 1099511628211ull; }
    }
    return hash;
}
void capture(Sideworld& game, const std::filesystem::path& path, bool calm = true) {
    game.prepare(1, {Quality::Balanced, calm, true});
    std::ofstream file(path, std::ios::binary); file << "P6\n320 240\n255\n";
    uint16_t row[Width];
    for (int y = 0; y < Height; ++y) {
        game.renderRow(y, 0, Width, row);
        for (uint16_t p : row) {
            const char rgb[] = {char(((p >> 11) & 31) * 255 / 31), char(((p >> 5) & 63) * 255 / 63), char((p & 31) * 255 / 31)};
            file.write(rgb, 3);
        }
    }
}
void geometryWitnesses(const std::filesystem::path& output) {
    World world; world.clear();
    require(World::StorageBytes == 24576 && sizeof(World) == 24580, "successor arena is exactly 24576 bytes plus four bounded dimension bytes");
    require(world.width() == 192 && world.height() == 64, "legacy active dimensions preserved");
    const uint32_t clearHash = world.hash();
    for (int x : {-100, -1, WorldWidth, WorldWidth + 100}) { world.set(x, 3, 15); require(world.material(x, 3) == 0, "negative/outside material lookup is empty"); }
    require(world.hash() == clearHash, "outside writes do not touch occupancy");
    require(overlapsSolid(world, 1.0e30f, 10.0f), "overflow-scale x rejected before integer conversion");
    require(!overlapsSolid(world, 5.0f, 1.0e30f), "below-world air query avoids overflowing index");
    world.set(4, 7, 9); world.set(5, 7, 3);
    require(world.material(4, 7) == 9 && world.material(5, 7) == 3, "both packed nibbles independent");
    world.set(4, 7, 0); require(world.material(5, 7) == 3, "clearing one nibble preserves neighbour");
    world.generate(0, 0x12345678u);
    require(world.material(75, 29) != 0 && world.material(75, 35) == 0 && world.material(75, 49) != 0,
            "mineral underpass has roof, real void, and lower ground");
    require(world.surface(75) == 29, "collapsed heightfield loses mineral underpass topology");
    world.generate(1, 0x12345678u);
    require(world.material(25, 10) != 0 && world.material(25, 30) == 0 && world.material(25, 52) != 0,
            "cavern negative space represented in occupancy");
    require(world.material(60, 40) == 0 && world.material(60, 48) != 0, "deep vaulted chamber has real negative space and occupied floor");
    for (uint8_t scene = 0; scene < 3; ++scene) for (uint32_t seed : {0u, 1u, 0xffffffffu, 0x12345678u}) {
        World first, second; first.generate(scene, seed); second.generate(scene, seed);
        require(first.hash() == second.hash(), "world regeneration deterministic");
        require(first.material(-1, -1) == 0 && first.solid(-1, 1), "world boundary is explicit");
    }
    std::ofstream comparison(output / "representation-comparison.json");
    comparison << "{\"dense_material_bytes\":6144,\"height_only_bytes\":192,\"height_plus_top_material_bytes\":384,\"scenes\":[";
    for (uint8_t scene = 0; scene < 3; ++scene) {
        world.generate(scene, 0x12345678u);
        std::array<uint8_t, WorldWidth> heightOnly{};
        for (int x = 0; x < WorldWidth; ++x) heightOnly[x] = uint8_t(world.surface(x));
        unsigned falseSolid = 0;
        std::ofstream occupancy(output / ("world-" + std::to_string(scene) + ".pgm"), std::ios::binary);
        occupancy << "P5\n192 64\n255\n";
        for (int y = 0; y < WorldHeight; ++y) for (int x = 0; x < WorldWidth; ++x) {
            const uint8_t material = world.material(x, y);
            falseSolid += y >= heightOnly[x] && !material;
            const char pixel = char(material * 16); occupancy.write(&pixel, 1);
        }
        require(falseSolid > 0, "height-only conversion provably destroys intended negative space");
        comparison << (scene ? "," : "") << "{\"scene\":" << int(scene) << ",\"void_cells_filled_by_heightfield\":" << falseSolid << ",\"world_hash\":" << world.hash() << '}';
    }
    comparison << "]}\n";
}
void physicsWitnesses() {
    World world; world.clear(); world.rectangle(0, 40, WorldWidth, 64, 1);
    Body body; body.x = 5; body.y = 40; body.grounded = true;
    for (int i = 0; i < 120; ++i) {
        physicsTick(world, body, {});
        require(std::abs(body.y - 40.0f) < 0.001f && body.grounded, "stationary grounded contact exact");
        require(!overlapsSolid(world, body.x, body.y), "ground contact does not penetrate");
    }
    Input jump; jump.pressed = Action;
    MotionResult motion = physicsTick(world, body, jump);
    require(motion.jumped && body.vy < 0 && !body.grounded, "ordinary Action launches jump");
    float top = body.y;
    for (int i = 0; i < 120; ++i) { physicsTick(world, body, {}); top = std::min(top, body.y); }
    require(top < 36.5f && top > 35.9f && body.grounded, "jump apex and landing physically bounded");
    world.rectangle(12, 30, 13, 40, 2); body.x = 10; body.y = 40; body.vx = 0; body.vy = 0;
    Input right; right.x = 1;
    bool hit = false;
    for (int i = 0; i < 120; ++i) { hit |= physicsTick(world, body, right).wall; require(!overlapsSolid(world, body.x, body.y), "wall sweep never penetrates"); }
    require(hit && body.x <= 12.0f - BodyHalfWidth + 0.002f, "wall blocks sustained input");
    world.clear(); world.rectangle(0, 40, WorldWidth, 64, 1); world.rectangle(0, 35, 30, 36, 2);
    body = {}; body.x = 5; body.y = 40; body.grounded = true;
    hit = false; physicsTick(world, body, jump);
    for (int i = 0; i < 80; ++i) { hit |= physicsTick(world, body, {}).ceiling; require(!overlapsSolid(world, body.x, body.y), "ceiling collision respects occupied roof"); }
    require(hit && body.grounded, "ceiling interrupts jump then lands");
    world.clear(); world.rectangle(0, 40, 10, 64, 1); world.rectangle(10, 39, WorldWidth, 64, 1);
    body = {}; body.x = 8; body.y = 40; body.grounded = true;
    for (int i = 0; i < 60; ++i) physicsTick(world, body, right);
    require(body.x > 13 && std::abs(body.y - 39) < .001f, "single-cell step is forgiving and collision based");
    world.rectangle(12, 37, 15, 39, 1); body = {}; body.x = 10; body.y = 39; body.grounded = true;
    for (int i = 0; i < 60; ++i) physicsTick(world, body, right);
    require(body.x < 12, "two-cell obstacle cannot be climbed without a jump");
    body = {}; body.x = 1; body.y = 39; body.vx = -8; body.grounded = false;
    Input left; left.x = -1;
    for (int i = 0; i < 240; ++i) physicsTick(world, body, left);
    require(body.x >= BodyHalfWidth, "left world bound holds under long input");
    Input invalid; invalid.x = std::numeric_limits<float>::quiet_NaN();
    physicsTick(world, body, invalid); require(std::isfinite(body.x) && std::isfinite(body.vx), "non-finite input cancelled");
    world.clear(); world.rectangle(0, 40, 10, 64, 1);
    body = {}; body.x = 9; body.y = 40; body.grounded = true;
    for (int i = 0; i < 90 && body.grounded; ++i) physicsTick(world, body, right);
    for (int i = 0; i < 3; ++i) physicsTick(world, body, right);
    require(physicsTick(world, body, jump).jumped, "coyote jump permits a late single-contact press");
    world.clear(); world.rectangle(0, 40, WorldWidth, 64, 1);
    body = {}; body.x = 5; body.y = 39.6f; body.vy = 6;
    physicsTick(world, body, jump); bool buffered = false;
    for (int i = 0; i < 12; ++i) buffered |= physicsTick(world, body, {}).jumped;
    require(buffered, "a buffered press just before landing triggers the next jump");
}
void rowWitnesses() {
    Sideworld game;
    for (uint8_t scene = 0; scene < 3; ++scene) {
        game.reset(scene, 0x12345678u);
        uint16_t row[Width], divided[Width];
        game.prepare(1, {Quality::Balanced, false, true});
        for (int y = 0; y < Height; ++y) {
            game.renderRow(y, 0, Width, row);
            for (int x = 0; x < Width;) { const int n = std::min(Width - x, 1 + (x * 17 + y * 13) % 53); game.renderRow(y, x, n, divided + x); x += n; }
            require(std::memcmp(row, divided, sizeof(row)) == 0, "full/partial span parity");
        }
        std::array<uint16_t, Width + 2> guarded; guarded.fill(0xa55a);
        game.renderRow(33, 0, Width, guarded.data() + 1);
        require(guarded.front() == 0xa55a && guarded.back() == 0xa55a, "valid row guards intact");
        guarded.fill(0xa55a);
        game.renderRow(-1, 0, Width, guarded.data()); game.renderRow(240, 0, Width, guarded.data());
        game.renderRow(0, -1, 10, guarded.data()); game.renderRow(0, 319, 2, guarded.data());
        game.renderRow(0, 0, 321, guarded.data()); game.renderRow(0, 0, -1, guarded.data());
        game.renderRow(0, std::numeric_limits<int>::max(), std::numeric_limits<int>::max(), guarded.data());
        require(std::all_of(guarded.begin(), guarded.end(), [](uint16_t v) { return v == 0xa55a; }), "invalid rows leave output unchanged");
        const uint64_t balanced = frameHash(game), reference = frameHash(game, Quality::Reference);
        require(balanced == reference, "reference/balanced exact rendering parity");
        const uint64_t opening = frameHash(game);
        for (int i = 0; i < 240; ++i) game.tick({});
        require(frameHash(game) == opening, "stationary view does not flicker");
    }
}
void cancellationAndParallelWitnesses() {
    Sideworld game; game.reset(0, 77);
    Input input; input.x = 1;
    for (int i = 0; i < 20; ++i) game.tick(input);
    input.pressed = Action; game.tick(input);
    for (int i = 0; i < 3; ++i) { input.pressed = 0; game.tick(input); }
    input.pressed = Action; game.tick(input);
    require(game.body().jumpBuffer > 0, "airborne jump buffer exists before cancellation");
    const float vertical = game.body().vy; const uint32_t ticks = game.status().ticks;
    game.cancelInput();
    require(game.body().jumpBuffer == 0 && game.body().vx == 0, "pause cancels buffered jump and horizontal drive");
    require(game.body().vy == vertical && game.status().ticks == ticks, "pause preserves physical vertical state without advancing time");
    game.prepare(1, {});
    std::array<uint16_t, Width * Height> reference{}, parallel{};
    for (int y = 0; y < Height; ++y) game.renderRow(y, 0, Width, reference.data() + y * Width);
    const WorkCounters before = game.counters();
    std::array<std::thread, 4> workers;
    for (int worker = 0; worker < 4; ++worker) workers[worker] = std::thread([&game, &parallel, worker]() {
        for (int y = worker; y < Height; y += 4) game.renderRow(y, 0, Width, parallel.data() + y * Width);
    });
    for (auto& worker : workers) worker.join();
    require(reference == parallel, "joined parallel rows equal sequential reference");
    const WorkCounters after = game.counters();
    require(std::memcmp(&before, &after, sizeof(before)) == 0, "row workers do not mutate prepared counters");
    game.reset(0, 77); input = {}; input.x = 1;
    for (int i = 0; i < 1500 && game.recoveries() == 0; ++i) game.tick(input);
    require(game.recoveries() == 1 && game.status().collected == 2 && game.body().x > 80 && game.body().x < 84,
            "falling returns to the last restored relay without losing discoveries");
    require(!game.status().complete, "recovery does not satisfy the completion condition");
}
struct RunResult { unsigned ticks = 0, jumps = 0, recoveries = 0; uint32_t state = 0; uint64_t pixels = 0; float highest = 0, lowest = 0; };
RunResult play(uint8_t scene, const std::filesystem::path& output, bool record) {
    Sideworld game; game.reset(scene, 0x12345678u);
    const float jumps[3][5] = {{94.8f, 1000, 1000, 1000, 1000}, {73.8f, 1000, 1000, 1000, 1000}, {55.4f, 69.8f, 122.5f, 136.8f, 1000}};
    unsigned nextJump = 0, snapshot = 0, movieFrame = 0;
    float highest = game.body().y, lowest = game.body().y;
    const float snapshots[] = {5, 36, 80, 97.5f, 123, 156, 182};
    std::ofstream trace;
    if (record) { trace.open(output / ("scene-" + std::to_string(scene) + "-input.csv")); trace << "tick,x,y,held,pressed,player_x,player_y,relays,grounded\n"; }
    for (unsigned tick = 0; tick < 4000 && !game.status().complete; ++tick) {
        Input input; input.x = 1;
        if (nextJump < 5 && game.body().grounded && game.body().x >= jumps[scene][nextJump]) { input.pressed = input.held = Action; ++nextJump; }
        game.tick(input);
        if (game.body().grounded) { highest = std::min(highest, game.body().y); lowest = std::max(lowest, game.body().y); }
        require(!overlapsSolid(game.world(), game.body().x, game.body().y), "ordinary route respects world occupancy");
        if (record) {
            const Status status = game.status();
            trace << tick << ",1,0," << input.held << ',' << input.pressed << ',' << std::setprecision(9) << status.x << ',' << status.y << ',' << status.collected << ',' << status.grounded << '\n';
            if (snapshot < 7 && game.body().x >= snapshots[snapshot]) {
                const uint32_t state = game.stateHash();
                require(frameHash(game, Quality::Reference) == frameHash(game, Quality::Balanced), "moving/jumping reference and span renderer match");
                require(game.stateHash() == state, "rendering does not change game authority");
                capture(game, output / ("scene-" + std::to_string(scene) + "-" + std::to_string(snapshot) + ".ppm")); ++snapshot;
            }
            const float start = scene == 0 ? 90.0f : scene == 1 ? 70.0f : 51.0f;
            const float finish = scene == 0 ? 106.0f : scene == 1 ? 85.0f : 82.0f;
            if (game.body().x >= start && game.body().x <= finish && tick % 5 == 0) {
                std::ostringstream name; name << "motion-" << int(scene) << '-' << std::setw(3) << std::setfill('0') << movieFrame++ << ".ppm";
                capture(game, output / name.str());
            }
            if (scene == 1 && tick % 10 == 0) {
                std::ostringstream name; name << "descent-ascent-" << std::setw(4) << std::setfill('0') << tick << ".ppm";
                capture(game, output / name.str());
            }
        }
    }
    const Status status = game.status();
    if (!status.complete) std::cerr << "Incomplete scene " << int(scene) << " at x=" << status.x << " y=" << status.y << " relays=" << status.collected << " recoveries=" << game.recoveries() << '\n';
    require(status.complete && status.collected == 3, "full challenge completed using ordinary input only");
    require(game.recoveries() == 0, "witness route needs no debug teleport or recovery");
    require(lowest - highest >= (scene == 0 ? 7.9f : scene == 1 ? 17.9f : 14.9f), "grounded route contains meaningful vertical traversal");
    return {status.ticks, nextJump, game.recoveries(), game.stateHash(), frameHash(game), highest, lowest};
}
void lifetimeWitnesses() {
    Sideworld a, b; a.reset(0, 77); b.reset(0, 77);
    const uint64_t before = allocations.load();
    for (int tick = 0; tick < 36000; ++tick) {
        Input input; input.x = float((tick / 311) % 3 - 1);
        if (tick % 83 == 0) input.pressed |= Action;
        if (tick % 4001 == 0) input.pressed |= Alternate;
        a.tick(input); b.tick(input);
        if (tick % 7 == 0) a.prepare(.5f, {});
        if (tick % 11 == 0) b.prepare(.25f, {});
        if (tick % 2000 == 0) { a.reset(uint8_t(tick / 2000 % 3), uint32_t(tick)); b.reset(uint8_t(tick / 2000 % 3), uint32_t(tick)); }
        require(a.stateHash() == b.stateHash(), "simulation independent of render cadence");
        require(!overlapsSolid(a.world(), a.body().x, a.body().y), "long traversal remains outside solids");
    }
    uint16_t row[Width];
    for (int i = 0; i < 100; ++i) { a.prepare(.7f, {}); for (int y = 0; y < Height; ++y) a.renderRow(y, 0, Width, row); }
    require(allocations.load() == before, "no allocation in reset tick prepare or row");
}
void lockedGateWitness(const std::filesystem::path& output) {
    Sideworld game; game.reset(0, 0x12345678u);
    require(game.world().material(179, 42) == 8, "exit gate begins as solid occupied geometry");
    bool gapJump = false, bypassJump = false;
    for (int tick = 0; tick < 1800; ++tick) {
        Input input; input.x = 1;
        if (!gapJump && game.body().grounded && game.body().x >= 94.8f) { input.pressed = Action; gapJump = true; }
        if (!bypassJump && game.body().grounded && game.body().x >= 150.0f) { input.pressed = Action; bypassJump = true; }
        game.tick(input);
    }
    if (game.status().collected != 2) std::cerr << "Gate witness collected=" << game.status().collected << " x=" << game.body().x << '\n';
    require(game.status().collected == 2 && !game.status().complete, "jumping over a relay leaves it unrestored");
    require(game.body().x < 179 && game.body().x > 178, "unrestored relay leaves a physically blocking gate");
    capture(game, output / "locked-gate.ppm");
    for (int tick = 0; tick < 600 && game.status().collected < 3; ++tick) { Input input; input.x = -1; game.tick(input); }
    require(game.status().collected == 3 && game.world().material(179, 42) == 0, "ordinary return restores missing relay and removes gate occupancy");
    for (int tick = 0; tick < 600 && !game.status().complete; ++tick) { Input input; input.x = 1; game.tick(input); }
    require(game.status().complete && game.recoveries() == 0, "backtracking and gate reopening completes without recovery or teleport");
}
void serviceTunnelWitness(const std::filesystem::path& output) {
    Sideworld game; game.reset(2, 0x12345678u);
    unsigned jump = 0; bool underground = false, captured = false;
    const float jumpAt[] = {55.4f, 122.5f, 136.8f}; // Deliberately omit the gantry jump.
    std::ofstream trace(output / "foundry-service-tunnel-input.csv");
    trace << "tick,x,y,held,pressed,player_x,player_y,relays,grounded\n";
    for (int tick = 0; tick < 2400 && !game.status().complete; ++tick) {
        Input input; input.x = 1;
        if (jump < 3 && game.body().grounded && game.body().x >= jumpAt[jump]) { input.pressed = input.held = Action; ++jump; }
        game.tick(input);
        const Status status = game.status();
        trace << tick << ",1,0," << input.held << ',' << input.pressed << ',' << std::setprecision(9) << status.x << ',' << status.y << ',' << status.collected << ',' << status.grounded << '\n';
        if (game.body().grounded && game.body().y >= 55.9f) underground = true;
        if (!captured && underground && game.body().x > 82) { capture(game, output / "foundry-service-tunnel.ppm"); captured = true; }
        require(!overlapsSolid(game.world(), game.body().x, game.body().y), "service tunnel route respects real roof and ramp geometry");
    }
    if (!game.status().complete) std::cerr << "Tunnel incomplete x=" << game.body().x << " y=" << game.body().y << " relays=" << game.status().collected << '\n';
    require(underground && game.status().complete && game.recoveries() == 0,
            "missing gantry jump enters traversable lower route and completes through ordinary controls");
}
void fixedFixtureWitness() {
    for (const auto& route : fixtures::Routes) {
        Sideworld game; game.reset(route.scene, fixtures::Seed);
        for (uint32_t tick = 0; tick < route.ticks; ++tick) game.tick(fixtures::inputAt(route, tick));
        require(game.status().complete && game.status().collected == 3 && game.recoveries() == 0,
                "published fixed-tick fixture completes through the ordinary input contract");
        if (route.expectedStateHash) require(game.stateHash() == route.expectedStateHash, "published fixture expected authoritative state hash matches");
    }
}
void benchmarks(const std::filesystem::path& output) {
    std::ofstream csv(output / "benchmark.csv");
    csv << "scene,quality,scope,samples,p50_us,p95_us,p99_us,max_us,world_bytes,mode_bytes,terrain_query_budget,pixels\n";
    uint16_t row[Width];
    for (uint8_t scene = 0; scene < 3; ++scene) for (int quality = 0; quality < 3; ++quality) {
        Sideworld game; game.reset(scene, 0x12345678u);
        Input input; input.x = 1;
        for (int i = 0; i < 390; ++i) game.tick(input);
        std::array<double, 121> times{};
        for (unsigned sample = 0; sample < times.size(); ++sample) {
            const auto begin = std::chrono::steady_clock::now();
            game.prepare(.5f, {Quality(quality), true, true});
            for (int y = 0; y < Height; ++y) game.renderRow(y, 0, Width, row);
            times[sample] = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - begin).count();
        }
        std::sort(times.begin(), times.end()); const WorkCounters work = game.counters();
        csv << int(scene) << ',' << quality << ",prepare-plus-raster-no-display," << times.size() << ',' << times[60] << ',' << times[114] << ',' << times[119] << ',' << times.back() << ',' << World::StorageBytes << ',' << sizeof(Sideworld) << ',' << work.terrainSamples << ',' << work.pixels << '\n';
    }
}
void slowMotionWitness(const std::filesystem::path& output) {
    Sideworld game; game.reset(0, 0x12345678u);
    Input input; input.x = 1;
    for (int i = 0; i < 1200 && game.body().x < 49; ++i) game.tick(input);
    require(game.body().x >= 49, "slow-camera fixture reaches the plateau through ordinary input");
    for (int i = 0; i < 120; ++i) game.tick({});
    input.x = .06f;
    std::ofstream csv(output / "slow-camera.csv");
    csv << "tick,player_x,camera_x,interpolated_x,delta_camera\n";
    unsigned frame = 0; float previous = game.view().x;
    for (int i = 0; i < 300; ++i) {
        game.prepare(1, {Quality::Balanced, false, true}); previous = game.view().x;
        game.tick(input); game.prepare(1, {Quality::Balanced, false, true});
        const float current = game.view().x;
        game.prepare(.5f, {Quality::Balanced, false, true}); const float halfway = game.view().x;
        require(halfway >= std::min(previous, current) - .0001f && halfway <= std::max(previous, current) + .0001f,
                "slow camera presentation interpolates between adjacent authority ticks");
        require(std::abs(current - previous) < .08f, "slow movement never jumps a pixel-sized world cell");
        csv << i << ',' << std::setprecision(9) << game.body().x << ',' << current << ',' << halfway << ',' << current - previous << '\n';
        if (i % 5 == 0) {
            std::ostringstream name; name << "slow-" << std::setw(3) << std::setfill('0') << frame++ << ".ppm";
            capture(game, output / name.str(), false);
        }
    }
}
}
int main(int argc, char** argv) {
    const std::filesystem::path output = argc > 1 ? argv[1] : "/tmp/sideworld-evidence";
    std::filesystem::create_directories(output);
    geometryWitnesses(output); physicsWitnesses(); rowWitnesses(); cancellationAndParallelWitnesses(); lifetimeWitnesses();
    std::ofstream result(output / "qualification.json");
    result << "{\n  \"world_bytes\": " << sizeof(World) << ",\n  \"mode_bytes\": " << sizeof(Sideworld) << ",\n  \"source\": \"real shared sideworld.cpp\",\n  \"playthroughs\": [\n";
    for (uint8_t scene = 0; scene < 3; ++scene) {
        const RunResult first = play(scene, output, true), second = play(scene, output, false);
        require(first.state == second.state && first.pixels == second.pixels, "full-route replay deterministic");
        result << "    {\"scene\": " << int(scene) << ", \"ticks\": " << first.ticks << ", \"jumps\": " << first.jumps << ", \"recoveries\": " << first.recoveries << ", \"highest_ground_y\": " << first.highest << ", \"lowest_ground_y\": " << first.lowest << ", \"vertical_range_cells\": " << first.lowest - first.highest << ", \"state_hash\": " << first.state << ", \"frame_hash\": \"" << std::hex << first.pixels << std::dec << "\"}" << (scene < 2 ? "," : "") << '\n';
    }
    lockedGateWitness(output); serviceTunnelWitness(output); fixedFixtureWitness(); slowMotionWitness(output); benchmarks(output);
    result << "  ],\n  \"checks\": " << checks << ",\n  \"status\": \"PASS\",\n  \"physical_acceptance\": \"NOT RUN\"\n}\n";
    std::cout << "PASS " << checks << " checks; Sideworld " << sizeof(Sideworld) << " bytes; actual ordinary-input completions for all 3 scenes. Evidence: " << output << '\n';
}
