#pragma once
#include <cstddef>
#include <cstdint>

// All experiment modes consume this same fixed-step input and emit bounded rows.
// Geometry remains mode-owned; no generic world or framebuffer is imposed.
namespace reference_tangents {
constexpr int Width = 320, Height = 240;
constexpr float TickSeconds = 1.0f / 60.0f;
enum Button : uint32_t {
    Action = 1u << 0,   // flight cruise/hover; sideworld jump; rover survey
    Alternate = 1u << 1,// mode-defined secondary action (document in mode help)
    Brake = 1u << 2,    // held: flight hover/brake
    Recenter = 1u << 3, // camera recenter, never teleport to an objective
};
struct Input {
    float x = 0;       // -1 left / +1 right
    float y = 0;       // -1 down / +1 up (flight climb, rover away)
    float throttle = 0;// -1 decrease / +1 increase
    uint32_t held = 0, pressed = 0;
    bool pointerDown = false, pointerPressed = false;
    int16_t pointerX = 0, pointerY = 0; // native 320x240 coordinates
};
enum class Quality : uint8_t { Reference = 0, Balanced = 1, Fast = 2 };
struct RenderSettings {
    Quality quality = Quality::Balanced;
    bool calm = true;
    bool guidance = true;
};
struct WorkCounters {
    uint32_t terrainSamples = 0, spans = 0, pixels = 0, faces = 0;
};
struct Status {
    const char* title = "";
    const char* objective = "";
    uint32_t ticks = 0, seed = 0;
    uint16_t collected = 0, total = 0, collisions = 0;
    uint8_t scene = 0;
    bool complete = false, grounded = false;
    float x = 0, y = 0, z = 0;
    float heading = 0, pitch = 0, speed = 0, clearance = 0;
};
constexpr uint16_t rgb565(unsigned r, unsigned g, unsigned b) {
    return uint16_t(((r & 248u) << 8) | ((g & 252u) << 3) | (b >> 3));
}
template <typename T> constexpr T clamp(T value, T low, T high) {
    return value < low ? low : (value > high ? high : value);
}
// Class contract (duck-typed to keep embedded builds small):
//   void reset(uint8_t scene, uint32_t seed);
//   void tick(const Input&);             exactly one 1/60s authoritative step
//   void cancelInput();                  cancel persistent goals/cruise, no tick
//   void prepare(float alpha, const RenderSettings&); alpha in [0,1]
//   void renderRow(int y, int x, int count, uint16_t* out) const;
//   Status status() const;
//   WorkCounters counters() const;
//   static constexpr uint8_t SceneCount;
//   static const char* sceneName(uint8_t);
// renderRow writes exactly count pixels for valid x/y/count. For invalid bounds,
// null output or count<=0 it returns without writing. It never advances gameplay.
// prepare may rebuild fixed render caches, never change simulation authority.
// All mode storage is bounded members. No allocations in reset/tick/prepare/row.
}
