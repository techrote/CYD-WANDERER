#pragma once
#include "../common/contracts.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace tangents::sideworld {
constexpr int WorldWidth = 192;
constexpr int WorldHeight = 64;
constexpr int MaxWorldWidth = 512;
constexpr int MaxWorldHeight = 96;
constexpr int CellPixels = 8;
constexpr uint8_t LadderMaterial = 9;
constexpr uint8_t ShallowWaterMaterial = 10;
constexpr bool solidMaterial(uint8_t material) { return material != 0 && material != LadderMaterial && material != ShallowWaterMaterial; }
constexpr float BodyHalfWidth = 0.55f;
constexpr float BodyHeight = 1.80f;

// Actual material occupancy. Ladder (9) and shallow water (10) are explicitly passable; 1..8 and 11..15 are solid.
// No hidden heightfield or sprite collision is used by the game.
class World {
public:
    static constexpr std::size_t StorageBytes = MaxWorldWidth * MaxWorldHeight / 2;
    static constexpr std::size_t LegacyStorageBytes = WorldWidth * WorldHeight / 2;
    bool configure(int width, int height);
    int width() const { return width_; }
    int height() const { return height_; }
    bool climbable(int x, int y) const { return material(x, y) == LadderMaterial; }
    bool damp(int x, int y) const { return material(x, y) == ShallowWaterMaterial; }
    void clear();
    void generate(uint8_t scene, uint32_t seed);
    void setExitGate(uint8_t scene, bool closed);
    uint8_t material(int x, int y) const;
    bool solid(int x, int y) const;
    void set(int x, int y, uint8_t material);
    void rectangle(int x0, int y0, int x1, int y1, uint8_t material);
    int surface(int x) const;
    uint32_t hash() const;
private:
    std::array<uint8_t, StorageBytes> cells_{};
    uint16_t width_ = WorldWidth, height_ = WorldHeight;
};

struct Body {
    float x = 5.0f, y = 48.0f, vx = 0, vy = 0;
    bool grounded = false;
    uint8_t coyote = 0, jumpBuffer = 0;
    bool climbing = false;
    int8_t climbDirection = 1;
    uint8_t climbCooldown = 0;
    int16_t ladderLeft = 0, ladderRight = 0, ladderTop = 0, ladderBottom = 0;
};
struct MotionResult {
    bool wall = false, ceiling = false, landed = false, jumped = false, invalid = false;
    uint8_t substeps = 0;
};
// Exposed pure geometry/physics witnesses can use independent fixture worlds.
bool overlapsSolid(const World&, float x, float feetY);
MotionResult physicsTick(const World&, Body&, const Input&);

struct Relay { float x = 0, y = 0; };
struct Mechanism {
    float x = 0, y = 0;
    int16_t gateX = 0, gateY = 0, gateWidth = 0, gateHeight = 0;
};
struct ExpeditionLayout {
    const char* title;
    const char* brief;
    uint16_t width;
    float spawnX, spawnY, exitX, exitY;
    uint8_t relayCount, mechanismCount, archiveCount;
    std::array<Relay, 4> relays;
    std::array<Mechanism, 2> mechanisms;
    std::array<Relay, 4> archives;
};
const ExpeditionLayout& expeditionLayout(uint8_t scene);
struct View {
    float x = 0, y = 0, playerX = 0, playerY = 0;
};

class Sideworld {
public:
    static constexpr uint8_t SceneCount = 9;
    static const char* sceneName(uint8_t scene);
    void reset(uint8_t scene, uint32_t seed);
    void tick(const Input& input);
    void cancelInput();
    void prepare(float alpha, const RenderSettings& settings);
    void renderRow(int y, int x, int count, uint16_t* out) const;
    Status status() const;
    WorkCounters counters() const { return counters_; }
    const World& world() const { return world_; }
    const Body& body() const { return body_; }
    const View& view() const { return view_; }
    const std::array<Relay, 4>& relays() const { return relays_; }
    uint8_t relayMask() const { return relayMask_; }
    uint8_t relayCount() const { return relayCount_; }
    uint8_t switchMask() const { return switchMask_; }
    uint8_t discoveryMask() const { return discoveryMask_; }
    uint8_t discoveries() const;
    bool exportFrontier(uint8_t* out, size_t size) const;
    bool importFrontier(const uint8_t* data, size_t size);
    static bool validFrontier(const uint8_t* data, size_t size);
    bool climbing() const { return body_.climbing; }
    bool wading() const { return world_.damp(int(body_.x), int(body_.y - 0.5f)); }
    float checkpointX() const { return checkpointX_; }
    float checkpointY() const { return checkpointY_; }
    uint16_t recoveries() const { return recoveries_; }
    uint32_t stateHash() const;
    static constexpr std::size_t WorldBytes = World::StorageBytes;
private:
    void recover();
    uint16_t backgroundPixel(int x, int y) const;
    uint16_t geometryPixel(int x, int y, uint16_t background) const;
    uint16_t expeditionGeometry(int x, int y, uint16_t background) const;
    uint16_t sampleGeometry(int px, int py, uint16_t background) const;
    uint32_t coverageSample(int px, int py) const;
    void updateExpedition(const Input&);
    void updateFrontier(const Input&);
    void setFrontierCheckpoint(uint8_t id);
    bool setCheckpoint(float x, float feetY);
    void updateExitGate();
    uint16_t overlayPixel(int x, int y, uint16_t underlying) const;
    uint16_t frontColor(int wx, int wy, int localX, int localY, uint8_t material) const;
    void configurePalette();
    World world_{};
    Body body_{}, previous_{};
    std::array<Relay, 4> relays_{};
    float checkpointX_ = 5, checkpointY_ = 48;
    float cameraX_ = 0, cameraY_ = 33, previousCameraX_ = 0, previousCameraY_ = 33;
    View view_{};
    RenderSettings settings_{};
    std::array<uint16_t, 16> palette_{};
    std::array<uint16_t, 16> lightPalette_{}, shadePalette_{};
    std::array<int16_t, Width> farLine_{}, nearLine_{}; // Sixteenth-pixel edges.
    std::array<uint16_t, Height> skyRows_{};
    std::array<int16_t, Height> overlayLeft_{}, overlayRight_{};
    uint16_t skyTop_ = 0, skyBottom_ = 0, farColor_ = 0, nearColor_ = 0;
    uint16_t relayColor_ = 0, trimColor_ = 0;
    int32_t cameraPixelXQ8_ = 0, cameraPixelYQ8_ = 0;
    uint32_t ticks_ = 0, seed_ = 0;
    uint16_t collisions_ = 0, recoveries_ = 0;
    uint8_t scene_ = 0, relayMask_ = 0, relayCount_ = 3;
    uint8_t switchMask_ = 0, discoveryMask_ = 0;
    uint16_t mechanismCue_ = 0;
    uint8_t frontierCheckpoint_ = 0;
    float exitX_ = 184, exitY_ = 44;
    bool complete_ = false;
    WorkCounters counters_{}; // Prepared full-frame budgets; row rendering is read-only.
};
}
