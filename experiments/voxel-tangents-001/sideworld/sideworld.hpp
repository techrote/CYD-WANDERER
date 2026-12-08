#pragma once
#include "../common/contracts.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace tangents::sideworld {
constexpr int WorldWidth = 192;
constexpr int WorldHeight = 64;
constexpr int CellPixels = 8;
constexpr float BodyHalfWidth = 0.55f;
constexpr float BodyHeight = 1.80f;

// Actual material occupancy. Zero is empty; all other materials are solid.
// No hidden heightfield or sprite collision is used by the game.
class World {
public:
    static constexpr std::size_t StorageBytes = WorldWidth * WorldHeight / 2;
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
};

struct Body {
    float x = 5.0f, y = 48.0f, vx = 0, vy = 0;
    bool grounded = false;
    uint8_t coyote = 0, jumpBuffer = 0;
};
struct MotionResult {
    bool wall = false, ceiling = false, landed = false, jumped = false;
    uint8_t substeps = 0;
};
// Exposed pure geometry/physics witnesses can use independent fixture worlds.
bool overlapsSolid(const World&, float x, float feetY);
MotionResult physicsTick(const World&, Body&, const Input&);

struct Relay { float x = 0, y = 0; };
struct View {
    float x = 0, y = 0, playerX = 0, playerY = 0;
};

class Sideworld {
public:
    static constexpr uint8_t SceneCount = 3;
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
    const std::array<Relay, 3>& relays() const { return relays_; }
    uint8_t relayMask() const { return relayMask_; }
    uint16_t recoveries() const { return recoveries_; }
    uint32_t stateHash() const;
    static constexpr std::size_t WorldBytes = World::StorageBytes;
private:
    void recover();
    uint16_t backgroundPixel(int x, int y) const;
    uint16_t geometryPixel(int x, int y, uint16_t background) const;
    uint16_t overlayPixel(int x, int y, uint16_t underlying) const;
    uint16_t frontColor(int wx, int wy, int localX, int localY, uint8_t material) const;
    void configurePalette();
    World world_{};
    Body body_{}, previous_{};
    std::array<Relay, 3> relays_{};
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
    uint8_t scene_ = 0, relayMask_ = 0;
    bool complete_ = false;
    WorkCounters counters_{}; // Prepared full-frame budgets; row rendering is read-only.
};
}
