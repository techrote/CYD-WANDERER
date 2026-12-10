#include "sideworld.hpp"
#include "expedition_world.hpp"
#include "frontier_world.hpp"
#include "../common/progress.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#ifndef SIDEWORLD_ROLLING_COVERAGE
#define SIDEWORLD_ROLLING_COVERAGE 1
#endif

namespace tangents::sideworld {
namespace {
constexpr float Epsilon = 0.0002f;
constexpr float MaxSpeed = 8.0f;
constexpr float JumpSpeed = 14.5f;
constexpr float Gravity = 28.0f;
uint32_t mix(uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; return x ^ (x >> 16);
}
float approach(float value, float target, float amount) {
    return value < target ? std::min(target, value + amount) : std::max(target, value - amount);
}
float saneAxis(float value) { return std::isfinite(value) ? clamp(value, -1.0f, 1.0f) : 0.0f; }
int floorInt(float value) { return int(std::floor(value)); }
uint16_t blend(uint16_t a, uint16_t b, unsigned amount) {
    amount = std::min(256u, amount);
    const unsigned inverse = 256u - amount;
    const unsigned r = (((a >> 11) & 31u) * inverse + ((b >> 11) & 31u) * amount + 128u) >> 8;
    const unsigned g = (((a >> 5) & 63u) * inverse + ((b >> 5) & 63u) * amount + 128u) >> 8;
    const unsigned blue = ((a & 31u) * inverse + (b & 31u) * amount + 128u) >> 8;
    return uint16_t((r << 11) | (g << 5) | blue);
}
int floorQ8(int32_t value) {
    // Division and explicit correction avoid implementation-defined negative shifts.
    const int q = int(value / 256); return q - (value < 0 && value % 256 != 0 ? 1 : 0);
}
float ridge(float coordinate, uint32_t seed, int period, float scale) {
    const float cell = coordinate / float(period);
    const int left = floorInt(cell);
    const float t = cell - float(left);
    const float smooth = t * t * (3.0f - 2.0f * t);
    const float a = float(mix(uint32_t(left) ^ seed) & 255u) / 255.0f;
    const float b = float(mix(uint32_t(left + 1) ^ seed) & 255u) / 255.0f;
    return (a + (b - a) * smooth) * scale;
}
int routeSurface(uint8_t scene, int x) {
    if (scene == 0) {
        if (x < 24) return 48;
        if (x < 48) return 48 - (x - 24) / 4;
        if (x < 62) return 42;
        if (x < 86) return 42 + (x - 62) / 4;
        if (x < 106) return 48;
        if (x < 126) return 48 - (x - 106) / 4;
        if (x < 142) return 43;
        if (x < 158) return 43 - (x - 142) / 4;
        if (x < 178) return 40 + (x - 158) / 5;
        return 44;
    }
    if (scene == 1) {
        if (x < 18) return 30;
        if (x < 54) return 30 + (x - 18) / 2;
        if (x < 88) return 48;
        if (x < 118) return 48 - (x - 88) / 3;
        if (x < 140) return 38 - (x - 118) / 3;
        if (x < 165) return 31;
        if (x < 185) return 31 + (x - 165) / 4;
        return 36;
    }
    if (x < 22) return 49;
    if (x < 64) return 49 - (x - 22) / 3;
    if (x < 94) return 35;
    if (x < 118) return 35 + (x - 94) / 2;
    if (x < 150) return 46;
    if (x < 174) return 46 - (x - 150) / 2;
    return 34;
}
bool isGap(uint8_t scene, int x) {
    return scene == 0 ? x >= 97 && x < 102 :
        scene == 1 ? x >= 76 && x < 81 :
        (x >= 72 && x < 77) || (x >= 139 && x < 144);
}
uint8_t countBits(uint8_t bits) {
    uint8_t count = 0; for (; bits; bits >>= 1) count += bits & 1u; return count;
}
}

void World::clear() { cells_.fill(0); }
bool World::configure(int width, int height) {
    if (width < 4 || width > MaxWorldWidth || height < 4 || height > MaxWorldHeight || (width & 1)) return false;
    width_ = uint16_t(width); height_ = uint16_t(height); clear(); return true;
}
uint8_t World::material(int x, int y) const {
    if (x < 0 || x >= width_ || y < 0 || y >= height_) return 0;
    const unsigned cell = unsigned(y * width_ + x);
    return uint8_t((cells_[cell >> 1] >> ((cell & 1u) * 4u)) & 15u);
}
bool World::solid(int x, int y) const {
    if (x < 0 || x >= width_ || y < 0) return true;
    return solidMaterial(material(x, y));
}
void World::set(int x, int y, uint8_t value) {
    if (x < 0 || x >= width_ || y < 0 || y >= height_) return;
    const unsigned cell = unsigned(y * width_ + x), shift = (cell & 1u) * 4u;
    cells_[cell >> 1] = uint8_t((cells_[cell >> 1] & ~(15u << shift)) | ((value & 15u) << shift));
}
void World::rectangle(int x0, int y0, int x1, int y1, uint8_t value) {
    for (int y = std::max(0, y0); y < std::min(int(height_), y1); ++y)
        for (int x = std::max(0, x0); x < std::min(int(width_), x1); ++x) set(x, y, value);
}
int World::surface(int x) const {
    for (int y = 0; y < height_; ++y) if (solidMaterial(material(x, y))) return y;
    return height_;
}
uint32_t World::hash() const {
    uint32_t h = 2166136261u; for (unsigned i = 0; i < unsigned(width_) * unsigned(height_) / 2; ++i) { h ^= cells_[i]; h *= 16777619u; } return h;
}
void World::setExitGate(uint8_t scene, bool closed) {
    if (scene == frontier::Scene) return;
    if (scene >= 3) {
        const auto& layout = expeditionLayout(scene);
        const int gate = int(layout.exitX) - 5, floor = int(layout.exitY);
        rectangle(gate, floor - 8, gate + 2, floor, closed ? 8 : 0);
        return;
    }
    for (int x = 179; x < 181; ++x) {
        const int ground = routeSurface(uint8_t(scene % 3), x);
        rectangle(x, ground - 6, x + 1, ground, closed ? 8 : 0);
    }
}
void World::generate(uint8_t scene, uint32_t seed) {
    scene %= Sideworld::SceneCount;
    if (scene == frontier::Scene) { frontier::generate(*this, seed); return; }
    if (scene >= 3 && scene < Sideworld::SceneCount) { expedition::generate(*this, scene, seed); return; }
    configure(WorldWidth, WorldHeight); scene %= 3;
    for (int x = 0; x < WorldWidth; ++x) {
        const int top = isGap(scene, x) ? 60 : routeSurface(scene, x);
        for (int y = top; y < WorldHeight; ++y) {
            const uint32_t detail = mix(seed ^ uint32_t(x * 757 + y * 977));
            const uint8_t material = y == top ? 2 : y < top + 3 ? 3 :
                ((detail & 31u) == 0u ? 5 : uint8_t(1 + ((y / 5 + x / 22) & 1) * 3));
            set(x, y, material);
        }
    }
    if (scene == 0) {
        // Real solid rock roof, with an empty underpass. It is not a sprite.
        rectangle(68, 29, 85, 32, 4);
        rectangle(68, 32, 71, 38, 1);
        rectangle(82, 32, 85, 39, 1);
        rectangle(111, 28, 130, 31, 4);
        rectangle(117, 31, 122, 35, 1);
        // Optional upper mineral ledges; the lower expedition route remains broad.
        rectangle(52, 35, 59, 36, 5);
        rectangle(146, 33, 151, 34, 5);
        for (int x = 10; x < 190; x += 29) {
            const int y = routeSurface(scene, x);
            rectangle(x, y + 4, x + 3, y + 5, 6);
        }
    } else if (scene == 1) {
        // A continuous occupied cave ceiling with bounded stalactites.
        for (int x = 0; x < WorldWidth; ++x) {
            const int bottom = 14 + int(mix(seed + uint32_t(x / 5)) % 5u);
            for (int y = 0; y < bottom; ++y) set(x, y, y >= bottom - 2 ? 2 : 1);
        }
        rectangle(51, 25, 70, 28, 4);
        rectangle(53, 18, 57, 44, 1);
        rectangle(62, 28, 66, 37, 4);
        rectangle(91, 23, 114, 26, 4);
        rectangle(101, 26, 109, 30, 1);
        rectangle(142, 19, 159, 22, 4);
        // Fungal caps and stalks are real occupancy on optional upper ledges.
        rectangle(30, 23, 40, 25, 6); rectangle(34, 25, 36, 30, 3);
        rectangle(162, 20, 174, 22, 6); rectangle(167, 22, 169, 26, 3);
        rectangle(54, 54, 88, 55, 5);
    } else {
        // Girders, hanging machine housings and actual two-cell crates.
        rectangle(8, 18, 65, 20, 6); rectangle(79, 18, 118, 20, 6);
        rectangle(129, 18, 184, 20, 6);
        for (int x : {14, 38, 86, 105, 151, 175}) {
            int clearanceFloor = WorldHeight;
            for (int column = x - 2; column < x + 4; ++column)
                clearanceFloor = std::min(clearanceFloor, routeSurface(scene, column));
            const int bottom = clearanceFloor - 4;
            rectangle(x, 20, x + 2, bottom - 3, 3);
            rectangle(x - 2, bottom - 3, x + 4, bottom, 4);
        }
        rectangle(58, 35, 60, 37, 7);
        rectangle(125, 44, 128, 46, 7);
        rectangle(129, 34, 137, 36, 6);
        rectangle(161, 23, 177, 26, 4);
        // A real service void under the raised gantry, rather than a painted depth layer.
        rectangle(62, 39, 94, 56, 0);
        rectangle(62, 56, 94, WorldHeight, 1);
        // Missing a bridge jump reaches a playable service tunnel. Its continuous
        // stepped ramp rejoins the lower workshop; it is not a hidden recovery floor.
        for (int x = 86; x < 117; ++x) {
            const int floor = 56 - (x - 86) / 3;
            rectangle(x, floor - 4, x + 1, floor, 0);
            rectangle(x, floor, x + 1, WorldHeight, 1);
            set(x, floor, 2);
        }
    }
    setExitGate(scene, true);
}

bool overlapsSolid(const World& world, float x, float feetY) {
    if (!std::isfinite(x) || !std::isfinite(feetY)) return true;
    // Reject unrepresentable/outside coordinates before float-to-int conversion.
    if (x < -BodyHalfWidth || x > float(world.width()) + BodyHalfWidth || feetY < -BodyHeight) return true;
    if (feetY >= float(world.height()) + BodyHeight) return false;
    const int left = floorInt(x - BodyHalfWidth + Epsilon);
    const int right = floorInt(x + BodyHalfWidth - Epsilon);
    const int top = floorInt(feetY - BodyHeight + Epsilon);
    const int bottom = floorInt(feetY - Epsilon);
    for (int y = top; y <= bottom; ++y)
        for (int cellX = left; cellX <= right; ++cellX)
            if (world.solid(cellX, y)) return true;
    return false;
}
MotionResult physicsTick(const World& world, Body& body, const Input& input) {
    MotionResult result;
    if (!std::isfinite(body.x) || !std::isfinite(body.y) || std::abs(body.x) > 100000.0f || std::abs(body.y) > 100000.0f) {
        result.invalid = true; return result;
    }
    if (!std::isfinite(body.vx) || !std::isfinite(body.vy)) { body.vx = body.vy = 0; result.invalid = true; }
    body.vx = clamp(body.vx, -32.0f, 32.0f); body.vy = clamp(body.vy, -40.0f, 40.0f);
    const float axis = saneAxis(input.x);
    const float vertical = saneAxis(input.y);
    if (body.climbCooldown) --body.climbCooldown;
    if (!body.climbing && !body.climbCooldown && (std::abs(vertical) > .2f || (input.pressed & Action))) {
        const int cx = floorInt(body.x), cy = floorInt(body.y - .85f);
        if (world.climbable(cx, cy)) {
            int left = cx, right = cx, top = cy, bottom = cy;
            while (left > 0 && world.climbable(left - 1, cy)) --left;
            while (right + 1 < world.width() && world.climbable(right + 1, cy)) ++right;
            while (top > 0 && world.climbable(cx, top - 1)) --top;
            while (bottom + 1 < world.height() && world.climbable(cx, bottom + 1)) ++bottom;
            body.ladderLeft = int16_t(left); body.ladderRight = int16_t(right);
            body.ladderTop = int16_t(top); body.ladderBottom = int16_t(bottom);
            body.climbing = true; body.climbDirection = vertical < -.2f ? -1 : 1;
            body.vx = body.vy = 0; body.jumpBuffer = body.coyote = 0;
        }
    }
    if (body.climbing) {
        if (vertical > .2f) body.climbDirection = 1;
        if (vertical < -.2f) body.climbDirection = -1;
        const float center = float(body.ladderLeft + body.ladderRight + 1) * .5f;
        const float aligned = approach(body.x, center, 4.0f * TickSeconds);
        if (!overlapsSolid(world, aligned, body.y)) body.x = aligned;
        const float target = body.climbDirection > 0 ? float(body.ladderTop) + .4f : float(body.ladderBottom + 1);
        const float wantedY = approach(body.y, target, 6.0f * TickSeconds);
        body.vx = 0; body.vy = body.climbDirection > 0 ? -6.0f : 6.0f;
        body.grounded = false; result.substeps = 1;
        if (!overlapsSolid(world, body.x, wantedY)) body.y = wantedY;
        else { body.climbing = false; body.vy = 0; body.climbCooldown = 24; result.ceiling = body.climbDirection > 0; }
        if (body.y == target) {
            body.climbing = false; body.climbCooldown = 24;
            body.grounded = body.climbDirection < 0 && overlapsSolid(world, body.x, body.y + .02f);
            // A small controllable dismount impulse clears the three-cell opening;
            // it changes velocity, never position, and is still swept by physics.
            body.vx = axis * 4.0f; body.vy = body.climbDirection > 0 ? -3.0f : 0;
        }
        return result;
    }
    if (body.grounded) body.coyote = 7;
    else if (body.coyote) --body.coyote;
    if (input.pressed & Action) body.jumpBuffer = 8;
    else if (body.jumpBuffer) --body.jumpBuffer;
    const float walkingSpeed = (input.held & Brake) ? 1.2f : world.damp(floorInt(body.x), floorInt(body.y - .5f)) ? 5.6f : MaxSpeed;
    body.vx = approach(body.vx, axis * walkingSpeed, (axis == 0 ? 45.0f : 32.0f) * TickSeconds);
    if (body.jumpBuffer && body.coyote) {
        body.vy = -JumpSpeed; body.grounded = false; body.coyote = 0; body.jumpBuffer = 0;
        result.jumped = true;
    }
    body.vy = std::min(20.0f, body.vy + Gravity * TickSeconds);
    const float deltaX = body.vx * TickSeconds, deltaY = body.vy * TickSeconds;
    const int steps = std::max(1, int(std::ceil(std::max(std::abs(deltaX), std::abs(deltaY)) / 0.18f)));
    result.substeps = uint8_t(std::min(steps, 8));
    const float dx = deltaX / float(steps), dy = deltaY / float(steps);
    bool supported = body.grounded;
    body.grounded = false;
    for (int step = 0; step < steps; ++step) {
        const float wantedX = clamp(body.x + dx, BodyHalfWidth + Epsilon,
                                   float(world.width()) - BodyHalfWidth - Epsilon);
        if (!overlapsSolid(world, wantedX, body.y)) body.x = wantedX;
        else if (supported && body.vy >= 0 && !overlapsSolid(world, wantedX, body.y - 1.01f)) {
            // Grounded one-cell step. The entire raised AABB must fit the real world.
            body.x = wantedX; body.y -= 1.01f; supported = false;
        } else {
            result.wall = true; body.vx = 0;
        }
        const float wantedY = body.y + dy;
        if (!overlapsSolid(world, body.x, wantedY)) body.y = wantedY;
        else if (dy > 0) {
            const int left = floorInt(body.x - BodyHalfWidth + Epsilon);
            const int right = floorInt(body.x + BodyHalfWidth - Epsilon);
            float contact = wantedY;
            for (int x = left; x <= right; ++x)
                for (int y = floorInt(body.y - Epsilon); y <= floorInt(wantedY - Epsilon); ++y)
                    if (world.solid(x, y)) contact = std::min(contact, float(y));
            body.y = contact; body.vy = 0; body.grounded = true; supported = true; result.landed = true;
        } else if (dy < 0) {
            const int left = floorInt(body.x - BodyHalfWidth + Epsilon);
            const int right = floorInt(body.x + BodyHalfWidth - Epsilon);
            float contact = wantedY;
            for (int x = left; x <= right; ++x)
                for (int y = floorInt(wantedY - BodyHeight + Epsilon);
                     y <= floorInt(body.y - BodyHeight + Epsilon); ++y)
                    if (world.solid(x, y)) contact = std::max(contact, float(y + 1) + BodyHeight);
            body.y = contact; body.vy = 0; result.ceiling = true;
        }
    }
    return result;
}

const char* Sideworld::sceneName(uint8_t scene) {
    static const char* names[] = {"PRISM CUT", "MYCELIAL VAULT", "RELAY FOUNDRY"};
    scene %= SceneCount;
    return scene < 3 ? names[scene] : expeditionLayout(scene).title;
}
void Sideworld::configurePalette() {
    if (scene_ == 0) {
        palette_ = {0, rgb565(49,57,86), rgb565(109,158,181), rgb565(77,103,130),
            rgb565(64,71,105), rgb565(126,216,223), rgb565(209,173,110), rgb565(84,117,143)};
        skyTop_ = rgb565(16,25,52); skyBottom_ = rgb565(86,109,144);
        farColor_ = rgb565(43,60,94); nearColor_ = rgb565(51,73,112);
        relayColor_ = rgb565(255,213,125); trimColor_ = rgb565(150,232,239);
    } else if (scene_ == 1) {
        palette_ = {0, rgb565(35,42,65), rgb565(91,112,120), rgb565(57,72,80),
            rgb565(48,56,80), rgb565(115,207,164), rgb565(187,116,224), rgb565(72,127,127)};
        skyTop_ = rgb565(8,16,28); skyBottom_ = rgb565(27,51,62);
        farColor_ = rgb565(22,38,51); nearColor_ = rgb565(33,57,65);
        relayColor_ = rgb565(180,249,160); trimColor_ = rgb565(187,143,237);
    } else {
        palette_ = {0, rgb565(46,51,65), rgb565(156,160,147), rgb565(85,95,103),
            rgb565(56,67,79), rgb565(110,196,195), rgb565(196,141,79), rgb565(157,96,65)};
        skyTop_ = rgb565(31,26,44); skyBottom_ = rgb565(131,99,93);
        farColor_ = rgb565(61,49,65); nearColor_ = rgb565(77,64,74);
        relayColor_ = rgb565(115,241,211); trimColor_ = rgb565(235,184,112);
    }
    if (scene_ == 3) {
        palette_ = {0, rgb565(35,49,74), rgb565(138,186,195), rgb565(67,96,117),
            rgb565(46,62,99), rgb565(122,233,229), rgb565(188,153,105), rgb565(105,134,151)};
        skyTop_ = rgb565(12,24,51); skyBottom_ = rgb565(89,133,158);
        farColor_ = rgb565(35,58,88); nearColor_ = rgb565(49,80,108);
        relayColor_ = rgb565(255,221,125); trimColor_ = rgb565(141,244,231);
    } else if (scene_ == 4) {
        palette_ = {0, rgb565(24,44,43), rgb565(102,151,120), rgb565(47,84,68),
            rgb565(35,66,63), rgb565(136,223,155), rgb565(170,112,210), rgb565(74,120,96)};
        skyTop_ = rgb565(4,15,25); skyBottom_ = rgb565(23,66,66);
        farColor_ = rgb565(18,37,52); nearColor_ = rgb565(28,60,65);
        relayColor_ = rgb565(222,252,156); trimColor_ = rgb565(215,152,244);
    } else if (scene_ == 5) {
        palette_ = {0, rgb565(42,43,54), rgb565(175,176,151), rgb565(83,90,91),
            rgb565(58,61,74), rgb565(100,201,198), rgb565(200,143,79), rgb565(169,91,54)};
        skyTop_ = rgb565(27,24,39); skyBottom_ = rgb565(125,79,65);
        farColor_ = rgb565(56,43,58); nearColor_ = rgb565(72,56,68);
        relayColor_ = rgb565(115,241,211); trimColor_ = rgb565(247,189,105);
    } else if (scene_ == 6) {
        palette_ = {0, rgb565(37,46,70), rgb565(158,181,209), rgb565(72,96,125),
            rgb565(49,61,94), rgb565(145,226,244), rgb565(111,121,160), rgb565(140,111,148)};
        skyTop_ = rgb565(22,16,57); skyBottom_ = rgb565(94,100,160);
        farColor_ = rgb565(51,44,100); nearColor_ = rgb565(57,65,112);
        relayColor_ = rgb565(253,206,150); trimColor_ = rgb565(157,239,244);
    } else if (scene_ == 7) {
        palette_ = {0, rgb565(36,42,52), rgb565(185,177,132), rgb565(87,91,90),
            rgb565(52,63,76), rgb565(213,228,151), rgb565(192,146,77), rgb565(119,102,85)};
        skyTop_ = rgb565(10,22,34); skyBottom_ = rgb565(64,80,76);
        farColor_ = rgb565(26,43,57); nearColor_ = rgb565(40,62,66);
        relayColor_ = rgb565(255,233,150); trimColor_ = rgb565(132,232,204);
    }
    if (scene_ == frontier::Scene) {
        palette_ = {0,rgb565(26,43,50),rgb565(151,172,150),rgb565(57,83,78),
            rgb565(44,61,71),rgb565(123,219,196),rgb565(171,127,77),rgb565(111,84,59)};
        skyTop_=rgb565(7,19,30);skyBottom_=rgb565(47,80,91);
        farColor_=rgb565(22,43,59);nearColor_=rgb565(31,59,67);
        relayColor_=rgb565(255,213,142);trimColor_=rgb565(143,230,196);
    }
    palette_[9] = trimColor_; palette_[10] = rgb565(47,126,136);
    palette_[8] = blend(relayColor_, rgb565(238,97,103), 128);
    for (unsigned i = 0; i < 16; ++i) {
        lightPalette_[i] = blend(palette_[i], rgb565(224,244,236), 70);
        shadePalette_[i] = blend(palette_[i], rgb565(12,17,29), 80);
    }
}
void Sideworld::reset(uint8_t scene, uint32_t seed) {
    scene_ = scene % SceneCount; seed_ = seed; ticks_ = 0; relayMask_ = 0;
    switchMask_ = discoveryMask_ = 0; mechanismCue_ = 0; frontierCheckpoint_ = 0;
    collisions_ = 0; recoveries_ = 0; complete_ = false;
    world_.generate(scene_, seed_); configurePalette();
    body_ = {}; relays_ = {};
    if (scene_ < 3) {
        body_.x = 5; body_.y = float(routeSurface(scene_, 5)); relayCount_ = 3;
        const int locations[3][3] = {{31, 82, 153}, {27, 69, 153}, {33, 123, 170}};
        for (unsigned i = 0; i < relayCount_; ++i) {
            relays_[i].x = float(locations[scene_][i]) + 0.5f;
            relays_[i].y = float(routeSurface(scene_, locations[scene_][i])) - 1.0f;
        }
        exitX_ = 184; exitY_ = float(routeSurface(scene_, 184));
    } else {
        const auto& layout = expeditionLayout(scene_);
        body_.x = layout.spawnX; body_.y = layout.spawnY;
        relayCount_ = layout.relayCount; relays_ = layout.relays;
        exitX_ = layout.exitX; exitY_ = layout.exitY;
    }
    body_.grounded = true;
    previous_ = body_; checkpointX_ = body_.x; checkpointY_ = body_.y;
    cameraX_ = previousCameraX_ = 0;
    cameraY_ = previousCameraY_ = clamp(body_.y - (scene_ < 3 ? 17.5f : 22.0f), 0.0f, float(world_.height() - Height / CellPixels));
    prepare(1.0f, RenderSettings{});
}
void Sideworld::recover() {
    body_.x = checkpointX_; body_.y = checkpointY_; body_.vx = body_.vy = 0;
    body_.grounded = true; body_.coyote = body_.jumpBuffer = 0; body_.climbing = false; body_.climbCooldown = 0; previous_ = body_;
    cameraX_ = previousCameraX_ = clamp(body_.x - 15.0f, 0.0f, float(world_.width() - Width / CellPixels));
    cameraY_ = previousCameraY_ = clamp(body_.y - (scene_ < 3 ? 17.5f : 22.0f), 0.0f, float(world_.height() - Height / CellPixels));
    if (recoveries_ != 65535u) ++recoveries_;
}
void Sideworld::cancelInput() {
    body_.vx = 0; body_.jumpBuffer = 0; body_.climbing = false;
    previous_ = body_; previousCameraX_ = cameraX_; previousCameraY_ = cameraY_;
}
bool Sideworld::setCheckpoint(float x, float feetY) {
    if (overlapsSolid(world_, x, feetY) || !overlapsSolid(world_, x, feetY + .04f)) return false;
    checkpointX_ = x; checkpointY_ = feetY; return true;
}
void Sideworld::updateExitGate() {
    if (scene_ == frontier::Scene) return;
    const uint8_t allRelays = uint8_t((1u << relayCount_) - 1u);
    const uint8_t allSwitches = scene_ < 3 ? 0 : uint8_t((1u << expeditionLayout(scene_).mechanismCount) - 1u);
    world_.setExitGate(scene_, relayMask_ != allRelays || switchMask_ != allSwitches);
}
void Sideworld::updateExpedition(const Input& input) {
    if (scene_ == frontier::Scene) { updateFrontier(input); return; }
    const auto& layout = expeditionLayout(scene_);
    if (mechanismCue_) --mechanismCue_;
    for (unsigned i = 0; i < layout.mechanismCount; ++i) {
        const auto& mechanism = layout.mechanisms[i];
        const float dx = body_.x - mechanism.x, dy = body_.y - .85f - mechanism.y;
        if (!(switchMask_ & (1u << i)) && dx * dx + dy * dy < 2.6f * 2.6f && (input.pressed & Action)) {
            switchMask_ |= uint8_t(1u << i); mechanismCue_ = 150;
            world_.rectangle(mechanism.gateX, mechanism.gateY,
                             mechanism.gateX + mechanism.gateWidth, mechanism.gateY + mechanism.gateHeight, 0);
            setCheckpoint(mechanism.x, mechanism.y + 1.0f);
        }
    }
    for (unsigned i = 0; i < layout.archiveCount; ++i) {
        const auto& archive = layout.archives[i];
        const float dx = body_.x - archive.x, dy = body_.y - .85f - archive.y;
        if (dx * dx + dy * dy < 1.8f * 1.8f) discoveryMask_ |= uint8_t(1u << i);
    }
}
void Sideworld::tick(const Input& input) {
    previous_ = body_; previousCameraX_ = cameraX_; previousCameraY_ = cameraY_;
    ++ticks_;
    if (input.pressed & Alternate) { recover(); return; }
    Input movement = input;
    if (scene_ >= 3) {
        const uint8_t switches = switchMask_;
        updateExpedition(input);
        if (switches != switchMask_) movement.pressed &= ~Action;
    }
    const MotionResult motion = physicsTick(world_, body_, movement);
    if ((motion.wall || motion.ceiling) && collisions_ != 65535u) ++collisions_;
    const float recoveryFloor = scene_ < 3 ? 57.5f : float(world_.height()) - 2.5f;
    if (body_.y > recoveryFloor || !std::isfinite(body_.x) || !std::isfinite(body_.y)) { recover(); return; }
    const uint8_t previousMask = relayMask_;
    for (unsigned i = 0; i < relayCount_; ++i) {
        const float dx = body_.x - relays_[i].x, dy = body_.y - 0.85f - relays_[i].y;
        if (!(relayMask_ & (1u << i)) && dx * dx + dy * dy < 2.35f * 2.35f) {
            relayMask_ |= uint8_t(1u << i);
            if (scene_ < 3) { checkpointX_ = relays_[i].x; checkpointY_ = relays_[i].y + 1.0f; }
            else if (scene_ == frontier::Scene) setFrontierCheckpoint(uint8_t(i == 0 ? 2 : i == 1 ? 3 : 5));
            else setCheckpoint(relays_[i].x, relays_[i].y + 1.0f);
        }
    }
    const uint8_t allRelays = uint8_t((1u << relayCount_) - 1u);
    if (scene_ < 3) {
        if (previousMask != 7 && relayMask_ == 7) world_.setExitGate(scene_, false);
    } else updateExitGate();
    const uint8_t allSwitches = scene_ < 3 ? 0 : uint8_t((1u << expeditionLayout(scene_).mechanismCount) - 1u);
    if (relayMask_ == allRelays && switchMask_ == (scene_ == frontier::Scene ? frontier::RestoredSwitches : allSwitches) && body_.x > exitX_ - 2.0f && body_.x < exitX_ + 3.0f &&
        std::abs(body_.y - exitY_) < 2.5f) complete_ = true;
    const float lookAhead = settings_.calm ? 0.0f : body_.vx * 0.34f;
    const float desiredX = clamp(body_.x - 16.0f + lookAhead, 0.0f, float(world_.width() - Width / CellPixels));
    // New expeditions show more overhead route structure while keeping the feet
    // above the shared footer. Legacy scenes keep their original framing.
    const float desiredY = clamp(body_.y - (scene_ < 3 ? 17.5f : 22.0f), 0.0f, float(world_.height() - Height / CellPixels));
    cameraX_ += (desiredX - cameraX_) * 0.14f;
    cameraY_ += (desiredY - cameraY_) * 0.10f;
    if (input.pressed & Recenter) { cameraX_ = desiredX; cameraY_ = desiredY; }
}
void Sideworld::prepare(float alpha, const RenderSettings& settings) {
    alpha = std::isfinite(alpha) ? clamp(alpha, 0.0f, 1.0f) : 1.0f;
    settings_ = settings;
    view_.x = previousCameraX_ + (cameraX_ - previousCameraX_) * alpha;
    view_.y = previousCameraY_ + (cameraY_ - previousCameraY_) * alpha;
    view_.playerX = previous_.x + (body_.x - previous_.x) * alpha;
    view_.playerY = previous_.y + (body_.y - previous_.y) * alpha;
    cameraPixelXQ8_ = int32_t(std::floor(view_.x * CellPixels * 256.0f));
    cameraPixelYQ8_ = int32_t(std::floor(view_.y * CellPixels * 256.0f));
    const float farShift = settings.calm ? 0.0f : view_.x * CellPixels * 0.12f;
    const float nearShift = settings.calm ? 0.0f : view_.x * CellPixels * 0.26f;
    for (int x = 0; x < Width; ++x) {
        const float far = 69.0f + ridge(float(x) + farShift, seed_ ^ 0x9121u, 90, 62.0f);
        const float near = 112.0f + ridge(float(x) + nearShift, seed_ ^ 0x8173u, 48, 57.0f);
        farLine_[x] = int16_t(std::lround(far * 16.0f));
        nearLine_[x] = int16_t(std::lround(near * 16.0f));
    }
    for (int y = 0; y < Height; ++y) skyRows_[y] = blend(skyTop_, skyBottom_, unsigned(y * 256 / Height));
    overlayLeft_.fill(Width); overlayRight_.fill(-1);
    auto markOverlay = [this](float x, float y, float radius, float above, float below) {
        const int left = std::max(0, floorInt(x - radius - 1));
        const int right = std::min(Width - 1, int(std::ceil(x + radius + 1)));
        if (right < left) return;
        const int top = std::max(0, floorInt(y - above - 1));
        const int bottom = std::min(Height - 1, int(std::ceil(y + below + 1)));
        for (int row = top; row <= bottom; ++row) {
            overlayLeft_[row] = int16_t(std::min(int(overlayLeft_[row]), left));
            overlayRight_[row] = int16_t(std::max(int(overlayRight_[row]), right));
        }
    };
    markOverlay((view_.playerX - view_.x) * CellPixels, (view_.playerY - view_.y) * CellPixels, 6, 19, 2);
    for (unsigned i = 0; i < relayCount_; ++i) { const Relay& relay = relays_[i];
        markOverlay((relay.x - view_.x) * CellPixels, (relay.y - view_.y) * CellPixels, 9, 28, 9); }
    markOverlay((exitX_ - view_.x) * CellPixels,
                (exitY_ - view_.y) * CellPixels, 14, 47, 2);
    if (scene_ >= 3) {
        const auto& layout = expeditionLayout(scene_);
        for (unsigned i = 0; i < layout.mechanismCount; ++i)
            markOverlay((layout.mechanisms[i].x - view_.x) * CellPixels,
                        (layout.mechanisms[i].y - view_.y) * CellPixels, 11, 29, 10);
        for (unsigned i = 0; i < layout.archiveCount; ++i)
            markOverlay((layout.archives[i].x - view_.x) * CellPixels,
                        (layout.archives[i].y - view_.y) * CellPixels, 8, 13, 7);
    }
    counters_ = {};
    // These are explicit prepared full-frame budgets, not mutable row instrumentation.
    // Four occupancy lookups per pixel conservatively cover front/three extrusion taps.
    counters_.terrainSamples = scene_ < 3 ? 4 * Width * Height :
        settings.quality == Quality::Balanced ? (SIDEWORLD_ROLLING_COVERAGE ? 8 * (Width + 1) * Height : 20 * Width * Height) :
        settings.quality == Quality::Reference ? 16 * Width * Height : 5 * Width * Height;
    counters_.spans = Height; counters_.pixels = Width * Height;
    const int firstX = floorInt(view_.x), firstY = floorInt(view_.y);
    for (int y = firstY; y <= firstY + Height / CellPixels; ++y)
        for (int x = firstX; x <= firstX + Width / CellPixels; ++x) {
            if (solidMaterial(world_.material(x, y))) {
                counters_.faces += !solidMaterial(world_.material(x, y - 1));
                counters_.faces += !solidMaterial(world_.material(x - 1, y));
            }
        }
}
uint16_t Sideworld::backgroundPixel(int x, int y) const {
    uint16_t color = skyRows_[y];
    const int sample = y * 16 + 8;
    const int farCover = clamp(sample - int(farLine_[x]) + 8, 0, 16);
    const int nearCover = clamp(sample - int(nearLine_[x]) + 8, 0, 16);
    if (farCover) color = blend(color, farColor_, unsigned(farCover * 16));
    if (nearCover) color = blend(color, nearColor_, unsigned(nearCover * 16));
    if (scene_ == 0 || scene_ == 3 || scene_ == 6) {
        if (scene_ == 6 && x >= 232 && x <= 270 && y >= 32 && y <= 70) {
            const float mx = float(x) - 251.0f, my = float(y) - 51.0f;
            const float distance = std::sqrt(mx * mx + my * my);
            if (distance < 18.5f) color = blend(color, rgb565(208,213,219), unsigned(clamp(18.5f - distance, 0.0f, 1.0f) * 200));
        }
        // Fixed sparse stars, not an animated noise field.
        const uint32_t h = mix(uint32_t((x / 2) * 193 + (y / 2) * 719) ^ seed_);
        if (y < 65 && x % 2 == 0 && y % 2 == 0 && (h & 1023u) == 0u) color = rgb565(150,172,195);
    } else if ((scene_ == 1 || scene_ == 4) && settings_.quality != Quality::Fast) {
        // Silhouettes have no collision; all foreground caps/stalks are occupancy.
        const float worldX = float(x) + (settings_.calm ? 0.0f : view_.x * CellPixels * 0.18f);
        const int stalk = floorInt(worldX / 61.0f);
        const float local = worldX - float(stalk * 61) - 30.0f;
        const int base = 173 + int(mix(seed_ ^ uint32_t(stalk)) % 28u);
        const int capY = base - 46;
        if (scene_ < 3) {
            if (std::abs(local) < 2.0f && y > capY && y < base) color = rgb565(37,68,73);
            if (std::abs(local) < 17 && y > capY - 8 && y < capY + 2 &&
                local * local / 289.0f + float((y - capY) * (y - capY)) / 100.0f < 1.0f)
                color = rgb565(57,68,97);
        } else {
            if (y > capY && y < base) color = blend(color, rgb565(37,68,73), unsigned(clamp(2.5f - std::abs(local), 0.0f, 1.0f) * 256));
            if (y > capY - 8 && y < capY + 2) {
                const float edge = 1.0f - local * local / 289.0f - float((y - capY) * (y - capY)) / 100.0f;
                color = blend(color, rgb565(57,68,97), unsigned(clamp(edge * 8.5f, 0.0f, 1.0f) * 256));
            }
        }
    } else if (scene_ == 2 || scene_ == 5 || scene_ == 7) {
        const float worldX = float(x) + (settings_.calm ? 0.0f : view_.x * CellPixels * 0.16f);
        const int column = floorInt(worldX / 47.0f);
        const float local = worldX - float(column * 47);
        const int top = 61 + int(mix(seed_ ^ uint32_t(column)) % 54u);
        if (local > 8 && local < 32 && y > top && y < 173) {
            const uint16_t silhouette = blend(farColor_, skyTop_, 48);
            if (scene_ < 3) color = silhouette;
            else color = blend(color, silhouette, unsigned(clamp(std::min(local - 8.0f, 32.0f - local), 0.0f, 1.0f) * 256));
            if (y % 17 == 0 && local > 13 && local < 17) {
                if (scene_ < 3) color = rgb565(111,103,93);
                else color = blend(color, rgb565(111,103,93), unsigned(clamp(std::min(local - 13.0f, 17.0f - local), 0.0f, 1.0f) * 256));
            }
        }
    }
    if (scene_ == frontier::Scene) {
        // Architecture belongs to the current world position, independent of
        // parallax/calm settings. Analytic edge coverage follows subpixel motion.
        const float wx=view_.x+float(x)/CellPixels, wy=view_.y+float(y)/CellPixels;
        const auto ink=[&](uint16_t tint,float coverage){color=blend(color,tint,unsigned(clamp(coverage,0.f,1.f)*256));};
        // Broad authored masonry bays replace the inherited screen-fixed skyline
        // in this chapter. Their scale explains the depth of the lower service
        // hall; the upper aqueduct opens onto the distant landscape above it.
        if(wx>174&&wx<433&&wy>47&&wy<80){
            ink(rgb565(33,56,64),.78f);
            const float bay=std::fmod(wx-174.f,48.f),arch=(bay-24.f)*(bay-24.f)/400.f+(wy-77.f)*(wy-77.f)/784.f;
            if(arch<1&&wy<77)ink(rgb565(9,27,38),clamp((1-arch)*10.f,0.f,.92f));
            const float ring=std::abs(arch-1.f)*14.f;
            if(ring<1.6f&&wy<77)ink(rgb565(62,84,86),clamp(1.6f-ring,0.f,.7f));
            if(bay<1.2f||bay>46.8f)ink(rgb565(63,82,87),.62f);
            if(wy>76.5f)ink(rgb565(29,70,73),.4f);
        }
        if(wx>6&&wx<74&&wy>64&&wy<80){
            const float arch=(wx-39.f)*(wx-39.f)/900.f+(wy-80.f)*(wy-80.f)/196.f;
            if(arch<1)ink(rgb565(14,36,43),clamp((1-arch)*10.f,0.f,.75f));
            if(std::abs(arch-1.f)<.09f)ink(rgb565(62,86,81),.55f);
        }
        if(wx>124&&wx<149&&wy>23&&wy<43){
            // Upper cistern gauge fits the actual valve view (world y22..52).
            // Its waterline is driven by the same flow bit as both west shutters.
            const float dx=(wx-136.f)*8.f,dy=(wy-33.f)*8.f,rr=dx*dx+dy*dy;
            constexpr float radius=66.f;
            if(rr<radius*radius){ink(rgb565(13,35,43),.95f);
                if(wy>((switchMask_&1)?36.5f:30.5f))ink(rgb565(53,142,135),.76f);
                if(std::abs(dx)<1.f||std::abs(dy)<1.f)ink(rgb565(119,153,139),.45f);
            }
            const float edge=std::abs(rr-radius*radius)/(2.f*radius);
            if(edge<2.2f)ink(rgb565(176,139,86),clamp(2.2f-edge,0.f,.92f));
            if((std::abs(wx-126.5f)<.45f||std::abs(wx-145.5f)<.45f)&&wy>26)ink(rgb565(96,130,122),.7f);
        }
        if(wx>226&&wx<287&&wy>24&&wy<46){
            const float dx=(wx-253.f)*8.f,dy=(wy-30.f)*8.f,rr=dx*dx+dy*dy;
            if(std::abs(rr-26.f*26.f)<75.f)ink(rgb565(150,133,90),.85f);
            if((std::abs(wx-251.f)<.2f||std::abs(wx-255.f)<.2f)&&wy>30)ink(rgb565(112,130,122),.75f);
        }
        if(wx>77&&wx<177&&wy>47&&wy<80){
            ink(rgb565(26,58,63),.72f);
            const float bay=std::fmod(wx-78.f,24.f), arch=(bay-12.f)*(bay-12.f)/144.f+(wy-68.f)*(wy-68.f)/324.f;
            if(wy<68&&arch<1)ink(rgb565(12,34,43),clamp((1-arch)*8.f,0.f,.8f));
            if(bay<1.5f||bay>22.5f)ink(rgb565(55,86,86),.8f);
            if(wy>76.5f)ink(rgb565(44,111,110),.35f);
            // Cistern gauge is behind the walking channel, not extra solid water.
            if(wx>122&&wx<125&&wy>53&&wy<75){
                ink(rgb565(89,130,125),.65f);
                const float level=(switchMask_&1)?70.f:58.f;
                if(wy>level)ink(rgb565(84,172,155),.8f);
            }
        }
        if(wx>226&&wx<287&&wy>46&&wy<80){
            const float column=std::fmod(wx-226.f,14.f);
            if(column<1.1f)ink(rgb565(67,91,98),.72f);
            const float diagonal=std::abs(column*2.f-(wy-48.f));
            if(diagonal<.6f)ink(rgb565(52,78,87),1-diagonal/.6f);
            if(wx>251&&wx<254)ink(rgb565(131,120,87),.7f);
            if(wx>246&&wx<260&&wy>((switchMask_&2)?60:50)&&wy<((switchMask_&2)?68:58))ink(rgb565(59,84,91),.85f);
        }
        if(wx>433&&wx<480&&wy>37&&wy<80){
            ink(rgb565(43,50,57),.62f);
            const float dx=(wx-455.f)*8.f,dy=(wy-69.f)*8.f;
            const float square=dx*dx+dy*dy, radius=72.f;
            const float edge=std::abs(square-radius*radius)/(2.f*radius);
            if(edge<2.2f)ink(rgb565(154,119,75),clamp(2.2f-edge,0.f,.88f));
            if(square<radius*radius){
                const float spoke=std::min(std::min(std::abs(dx),std::abs(dy)),std::min(std::abs(dx-dy),std::abs(dx+dy))*.7071f);
                if(spoke<1.8f)ink(rgb565(111,96,71),clamp(1.8f-spoke,0.f,.8f));
                if(square<14.f*14.f)ink((switchMask_&2)?rgb565(94,188,161):rgb565(155,113,65),.85f);
            }
        }
    }
    return color;
}
uint16_t Sideworld::frontColor(int wx, int wy, int localX, int localY, uint8_t material) const {
    uint16_t color = palette_[material];
    if (!world_.material(wx, wy - 1) && localY == 0) color = lightPalette_[material];
    else if (!world_.material(wx - 1, wy) && localX == 0) color = shadePalette_[material];
    else if (settings_.quality != Quality::Fast) {
        const uint32_t h = mix(seed_ ^ uint32_t(wx * 757 + wy * 977));
        if ((h & 3u) == 0 && localY == 4 && localX >= 2 && localX <= 5) color = shadePalette_[material];
        if (material == 5 && ((localX + localY) % 7 == 0)) color = lightPalette_[material];
        if (scene_ == 2 && material == 7 && ((localX + localY) % 8 < 2)) color = rgb565(224,174,92);
        if (material == 8 && (localX == 2 || localX == 5)) color = shadePalette_[material];
    }
    return color;
}
uint16_t Sideworld::geometryPixel(int x, int y, uint16_t background) const {
    const int px = floorQ8(cameraPixelXQ8_ + x * 256 + 128);
    const int py = floorQ8(cameraPixelYQ8_ + y * 256 + 128);
    const int wx = px / CellPixels, wy = py / CellPixels;
    const uint8_t material = world_.material(wx, wy);
    if (material) return frontColor(wx, wy, px % CellPixels, py % CellPixels, material);
    // Empty-cell interior cannot intersect the three-pixel extrusion of a neighbour.
    if (px % CellPixels >= 3 && py % CellPixels < CellPixels - 3) return background;
    // An oblique three-pixel extrusion of the SAME occupied front geometry.
    // This depth face is presentation; the front cross-section remains collision authority.
    for (int depth = 1; depth <= 3; ++depth) {
        const int bx = px - depth, by = py + depth;
        if (bx < 0) continue;
        const uint8_t behind = world_.material(bx / CellPixels, by / CellPixels);
        if (behind) {
            return by / CellPixels != wy ? lightPalette_[behind] : shadePalette_[behind];
        }
    }
    return background;
}
uint16_t Sideworld::sampleGeometry(int px, int py, uint16_t background) const {
    if (px < 0 || py < 0) return background;
    const int wx = px / CellPixels, wy = py / CellPixels;
    const int lx = px % CellPixels, ly = py % CellPixels;
    const uint8_t material = world_.material(wx, wy);
    if (material == LadderMaterial) {
        const bool leftRail = world_.material(wx - 1, wy) != LadderMaterial && lx <= 1;
        const bool rightRail = world_.material(wx + 1, wy) != LadderMaterial && lx >= 6;
        if (leftRail || rightRail) return lightPalette_[6];
        if (ly == 2 || ly == 3) return palette_[6];
        return background;
    }
    if (material == ShallowWaterMaterial) {
        if (ly == 0 && world_.material(wx, wy - 1) != ShallowWaterMaterial) return lightPalette_[10];
        return blend(background, palette_[10], 122u + unsigned(ly) * 8u);
    }
    if (solidMaterial(material)) return frontColor(wx, wy, lx, ly, material);
    if (lx >= 3 && ly < CellPixels - 3) return background;
    for (int depth = 1; depth <= 3; ++depth) {
        const int bx = px - depth, by = py + depth;
        if (bx < 0) continue;
        const uint8_t behind = world_.material(bx / CellPixels, by / CellPixels);
        if (solidMaterial(behind)) return by / CellPixels != wy ? lightPalette_[behind] : shadePalette_[behind];
    }
    return background;
}
uint32_t Sideworld::coverageSample(int px, int py) const {
    // Packed exact geometry colour and 0..256 coverage. Reusable across adjacent
    // output pixels even when each has a different decorative background.
    constexpr uint32_t Opaque = 256u << 16;
    if (px < 0 || py < 0) return 0;
    const int wx = px / CellPixels, wy = py / CellPixels;
    const int lx = px % CellPixels, ly = py % CellPixels;
    const uint8_t material = world_.material(wx, wy);
    if (material == LadderMaterial) {
        const bool leftRail = world_.material(wx - 1, wy) != LadderMaterial && lx <= 1;
        const bool rightRail = world_.material(wx + 1, wy) != LadderMaterial && lx >= 6;
        if (leftRail || rightRail) return Opaque | lightPalette_[6];
        if (ly == 2 || ly == 3) return Opaque | palette_[6];
        return 0;
    }
    if (material == ShallowWaterMaterial) {
        if (ly == 0 && world_.material(wx, wy - 1) != ShallowWaterMaterial) return Opaque | lightPalette_[10];
        return ((122u + unsigned(ly) * 8u) << 16) | palette_[10];
    }
    if (solidMaterial(material)) return Opaque | frontColor(wx, wy, lx, ly, material);
    if (lx >= 3 && ly < CellPixels - 3) return 0;
    for (int depth = 1; depth <= 3; ++depth) {
        const int bx = px - depth, by = py + depth;
        if (bx < 0) continue;
        const uint8_t behind = world_.material(bx / CellPixels, by / CellPixels);
        if (solidMaterial(behind)) return Opaque | (by / CellPixels != wy ? lightPalette_[behind] : shadePalette_[behind]);
    }
    return 0;
}
uint16_t Sideworld::expeditionGeometry(int x, int y, uint16_t background) const {
    const int32_t qx = cameraPixelXQ8_ + x * 256, qy = cameraPixelYQ8_ + y * 256;
    const int px = floorQ8(qx), py = floorQ8(qy);
    if (settings_.quality == Quality::Fast) return sampleGeometry(px, py, background);
    const unsigned fx = unsigned(qx - px * 256), fy = unsigned(qy - py * 256);
    const uint16_t a = sampleGeometry(px, py, background);
    const uint16_t b = fx ? sampleGeometry(px + 1, py, background) : a;
    const uint16_t top = fx && a != b ? blend(a, b, fx) : a;
    if (!fy) return top;
    const uint16_t c = sampleGeometry(px, py + 1, background);
    const uint16_t d = fx ? sampleGeometry(px + 1, py + 1, background) : c;
    const uint16_t bottom = fx && c != d ? blend(c, d, fx) : c;
    return top == bottom ? top : blend(top, bottom, fy);
}
uint16_t Sideworld::overlayPixel(int x, int y, uint16_t color) const {
    const float sx = (view_.playerX - view_.x) * CellPixels;
    const float sy = (view_.playerY - view_.y) * CellPixels;
    const float dx = float(x) + 0.5f - sx, dy = float(y) + 0.5f - sy;
    // Ground shadow and a small articulated survey robot. No independent collision sprite.
    if (body_.grounded && dy >= -0.3f && dy < 1.2f && std::abs(dx) < 5.0f)
        color = blend(color, rgb565(7,14,22), 100);
    const bool torso = std::abs(dx) <= 3.4f && dy >= -12.1f && dy <= -3.2f;
    const bool head = std::abs(dx) <= 4.3f && dy >= -14.2f && dy <= -8.5f;
    const bool feet = std::abs(dx) <= 4.0f && std::abs(dx) >= 1.3f && dy > -3.2f && dy < 0;
    if (torso || head || feet) {
        color = rgb565(192,225,222);
        if ((head && dy > -11.7f && dy < -9.3f) || (torso && std::abs(dx) > 2.4f)) color = rgb565(29,70,87);
        if (head && dy > -11.4f && dy < -9.7f && std::abs(dx) > 1.2f && std::abs(dx) < 3.1f) color = relayColor_;
        if (feet) color = rgb565(54,86,100);
    }
    if (std::abs(dx) < 0.7f && dy >= -18 && dy < -14) color = trimColor_;
    for (unsigned i = 0; i < relayCount_; ++i) {
        const float rx = (relays_[i].x - view_.x) * CellPixels;
        const float ry = (relays_[i].y - view_.y) * CellPixels;
        const float ax = std::abs(float(x) + 0.5f - rx), ay = float(y) + 0.5f - ry;
        if (ax < 1.6f && ay > -13 && ay < 8) color = shadePalette_[6];
        if (ax + std::abs(ay + 13) < 6.4f) color = relayMask_ & (1u << i) ? trimColor_ : relayColor_;
        if (relayMask_ & (1u << i)) {
            if (ay > -24 && ay < -21 && ax < 8) color = trimColor_;
        } else if (settings_.guidance && ay > -27 && ay < -23 && ax < 5.0f - std::abs(ay + 25)) color = relayColor_;
    }
    if (scene_ >= 3) {
        const auto& layout = expeditionLayout(scene_);
        for (unsigned i = 0; i < layout.mechanismCount; ++i) {
            const auto& m = layout.mechanisms[i];
            const float mx = float(x) + .5f - (m.x - view_.x) * CellPixels;
            const float my = float(y) + .5f - (m.y - view_.y) * CellPixels;
            const bool on = (switchMask_ & (1u << i)) != 0;
            if (std::abs(mx) < 7 && my > -7 && my < 8) color = shadePalette_[6];
            if (std::abs(mx) < 5 && my > -5 && my < 6) color = palette_[6];
            if (std::abs(mx - (on ? 3.0f : -3.0f)) < 1.6f && my > -16 && my < 1) color = lightPalette_[6];
            if (std::abs(mx - (on ? 3.0f : -3.0f)) < 3 && my > -17 && my < -12) color = on ? trimColor_ : relayColor_;
            if (settings_.guidance && !on && std::abs(mx) + std::abs(my + 25) < 3.6f) color = relayColor_;
        }
        for (unsigned i = 0; i < layout.archiveCount; ++i) {
            const auto& a = layout.archives[i];
            const float ax = std::abs(float(x) + .5f - (a.x - view_.x) * CellPixels);
            const float ay = float(y) + .5f - (a.y - view_.y) * CellPixels;
            const bool found = (discoveryMask_ & (1u << i)) != 0;
            if (ax < 5 && ay > -8 && ay < 5) color = found ? shadePalette_[5] : palette_[5];
            if (ax < 3 && (std::abs(ay + 5) < 1 || std::abs(ay + 1) < 1 || std::abs(ay - 3) < 1)) color = found ? palette_[5] : lightPalette_[5];
        }
    }
    const float exitX = (exitX_ - view_.x) * CellPixels;
    const float exitY = (exitY_ - view_.y) * CellPixels;
    const float ex = std::abs(float(x) + 0.5f - exitX), ey = float(y) + 0.5f - exitY;
    if (ey > -46 && ey < 0 && ex > 10 && ex < 13) color = lightPalette_[6];
    if (ey > -46 && ey < -42 && ex < 13) color = relayMask_ == uint8_t((1u << relayCount_) - 1u) ? relayColor_ : shadePalette_[6];
    if (complete_ && ey > -38 && ey < -31 && ex < 8) color = trimColor_;
    return color;
}
void Sideworld::renderRow(int y, int x, int count, uint16_t* out) const {
    if (!out || y < 0 || y >= Height || x < 0 || count <= 0 || count > Width || x > Width - count) return;
    if (scene_ >= 3 && settings_.quality == Quality::Balanced && SIDEWORLD_ROLLING_COVERAGE) {
        const int32_t qy = cameraPixelYQ8_ + y * 256;
        const int py = floorQ8(qy), baseX = floorQ8(cameraPixelXQ8_);
        const unsigned fx = unsigned(cameraPixelXQ8_ - baseX * 256), fy = unsigned(qy - py * 256);
        uint32_t a = coverageSample(baseX + x, py);
        uint32_t c = fy ? coverageSample(baseX + x, py + 1) : a;
        for (int i = 0; i < count; ++i) {
            const int screenX = x + i, px = baseX + screenX;
            const uint32_t b = fx ? coverageSample(px + 1, py) : a;
            const uint32_t d = fy ? (fx ? coverageSample(px + 1, py + 1) : c) : b;
            const bool opaque = (a >> 16) == 256 && (!fx || (b >> 16) == 256) &&
                                (!fy || ((c >> 16) == 256 && (!fx || (d >> 16) == 256)));
            const uint16_t background = opaque ? 0 : backgroundPixel(screenX, y);
            const auto resolve = [background](uint32_t sample) {
                const unsigned alpha = sample >> 16;
                return alpha == 256 ? uint16_t(sample) : alpha == 0 ? background :
                       blend(background, uint16_t(sample), alpha);
            };
            const uint16_t ca = resolve(a), cb = fx ? resolve(b) : ca;
            const uint16_t top = fx && ca != cb ? blend(ca, cb, fx) : ca;
            uint16_t color = top;
            if (fy) {
                const uint16_t cc = resolve(c), cd = fx ? resolve(d) : cc;
                const uint16_t bottom = fx && cc != cd ? blend(cc, cd, fx) : cc;
                if (top != bottom) color = blend(top, bottom, fy);
            }
            if (screenX >= overlayLeft_[y] && screenX <= overlayRight_[y])
                color = overlayPixel(screenX, y, color);
            out[i] = color;
            if (i + 1 < count) {
                a = fx ? b : coverageSample(px + 1, py);
                c = fy ? (fx ? d : coverageSample(px + 1, py + 1)) : a;
            }
        }
        return;
    }
    if (scene_ >= 3) {
        const int py = floorQ8(cameraPixelYQ8_ + y * 256);
        const int baseX = floorQ8(cameraPixelXQ8_);
        const bool blendX = settings_.quality != Quality::Fast && cameraPixelXQ8_ % 256 != 0;
        const bool blendY = settings_.quality != Quality::Fast && cameraPixelYQ8_ % 256 != 0;
        for (int i = 0; i < count; ++i) {
            const int screenX = x + i, px = baseX + screenX;
            bool opaque = false;
            if (settings_.quality != Quality::Reference) {
                opaque = world_.solid(px / CellPixels, py / CellPixels);
                if (opaque && blendX && px % CellPixels == 7) opaque = world_.solid((px + 1) / CellPixels, py / CellPixels);
                if (opaque && blendY && py % CellPixels == 7) {
                    opaque = world_.solid(px / CellPixels, (py + 1) / CellPixels);
                    if (opaque && blendX && px % CellPixels == 7) opaque = world_.solid((px + 1) / CellPixels, (py + 1) / CellPixels);
                }
            }
            uint16_t color = expeditionGeometry(screenX, y, opaque ? 0 : backgroundPixel(screenX, y));
            if (settings_.quality == Quality::Reference || (screenX >= overlayLeft_[y] && screenX <= overlayRight_[y]))
                color = overlayPixel(screenX, y, color);
            out[i] = color;
        }
        return;
    }
    if (settings_.quality == Quality::Reference) {
        for (int i = 0; i < count; ++i) {
            const int screenX = x + i;
            out[i] = overlayPixel(screenX, y, geometryPixel(screenX, y, backgroundPixel(screenX, y)));
        }
        return;
    }
    const int pixelBaseX = floorQ8(cameraPixelXQ8_ + 128);
    const int py = floorQ8(cameraPixelYQ8_ + y * 256 + 128), wy = py / CellPixels, localY = py % CellPixels;
    for (int i = 0; i < count;) {
        const int px = pixelBaseX + x + i, wx = px / CellPixels, localX = px % CellPixels;
        const int length = std::min(CellPixels - localX, count - i);
        const uint8_t material = world_.material(wx, wy);
        if (material) {
            const bool top = world_.material(wx, wy - 1) == 0;
            const bool left = world_.material(wx - 1, wy) == 0;
            const uint32_t detail = mix(seed_ ^ uint32_t(wx * 757 + wy * 977));
            for (int k = 0; k < length; ++k) {
                const int cellX = localX + k;
                uint16_t color = palette_[material];
                if (top && localY == 0) color = lightPalette_[material];
                else if (left && cellX == 0) color = shadePalette_[material];
                else if (settings_.quality != Quality::Fast) {
                    if ((detail & 3u) == 0 && localY == 4 && cellX >= 2 && cellX <= 5) color = shadePalette_[material];
                    if (material == 5 && ((cellX + localY) % 7 == 0)) color = lightPalette_[material];
                    if (scene_ == 2 && material == 7 && ((cellX + localY) % 8 < 2)) color = rgb565(224,174,92);
                    if (material == 8 && (cellX == 2 || cellX == 5)) color = shadePalette_[material];
                }
                out[i + k] = color;
            }
        } else {
            for (int k = 0; k < length; ++k) {
                const int screenX = x + i + k;
                out[i + k] = geometryPixel(screenX, y, backgroundPixel(screenX, y));
            }
        }
        i += length;
    }
    const int overlayStart = std::max(x, int(overlayLeft_[y]));
    const int overlayEnd = std::min(x + count - 1, int(overlayRight_[y]));
    for (int screenX = overlayStart; screenX <= overlayEnd; ++screenX) {
        out[screenX - x] = overlayPixel(screenX, y, out[screenX - x]);
    }
}
uint8_t Sideworld::discoveries() const { return countBits(discoveryMask_); }
Status Sideworld::status() const {
    Status result;
    result.title = sceneName(scene_);
    if (scene_ < 3) {
        result.objective = complete_ ? "EXPEDITION COMPLETE - RESTART OR EXPLORE" :
            relayMask_ == 7 ? "GATE OPEN - REACH THE EXIT MAST" : "RESTORE 3 RELAYS - JUMP THE BROKEN SPANS";
        result.collected = countBits(relayMask_); result.total = 3;
    } else {
        const auto& layout = expeditionLayout(scene_);
        result.collected = countBits(relayMask_) + countBits(switchMask_);
        result.total = relayCount_ + layout.mechanismCount;
        result.objective = complete_ ? (scene_ == 7 ? "LANTERN ENGINE RESTORED - EXPEDITION COMPLETE" : "SITE RESTORED - CONTINUE OR EXPLORE") :
            result.collected == result.total ? "PATH OPEN - REACH THE EXIT MAST" :
            body_.climbing ? "CLIMBING - WALK ONTO THE UPPER DECK" :
            mechanismCue_ ? "CIRCUIT RESTORED - GATE OPEN - CHECKPOINT SET" : layout.brief;
        for (unsigned i = 0; i < layout.mechanismCount && !complete_; ++i) {
            const auto& m = layout.mechanisms[i];
            if (!(switchMask_ & (1u << i)) && std::abs(body_.x - m.x) < 3 && std::abs(body_.y - m.y - 1) < 3)
                result.objective = "LEVER: TAP ACTION OR SWIPE UP TO OPEN THE GATE";
        }
        if (!body_.climbing && world_.climbable(floorInt(body_.x), floorInt(body_.y - .85f)) && !complete_)
            result.objective = "LADDER: SWIPE UP OR PRESS ACTION TO CLIMB";
    }
    if (scene_ == frontier::Scene) {
        result.collected = countBits(relayMask_) + ((switchMask_ & 2) ? 1 : 0); result.total = 4;
        result.objective = complete_ ? (frontier::atCamp(body_.x,body_.y) ? "TIDEWORKS RESTORED - CAMP REACHED" : "EXPEDITION COMPLETE - FREE EXPLORATION") :
            body_.climbing ? "CLIMBING - WALK ONTO THE NEXT LEVEL" :
            relayMask_ == 7 && switchMask_ == 2 ? "RETURN WEST TO THE CAMP LANTERN" :
            relayMask_ == 7 && (switchMask_ & 1) ? "RETURN TO THE HIGH VALVE - RESTORE WEST FLOW" :
            (switchMask_ & 1) ? "EAST FLOW - WEST SLUICE OPEN - FIND THE MILL" :
            "HIGH VALVE DIVERTS FLOW AND OPENS THE WEST SLUICE";
        if (std::abs(body_.x - 136.5f) < 3 && std::abs(body_.y - 44) < 3)
            result.objective = (switchMask_ & 1) ? "ACTION: RESTORE WEST FLOW" : "ACTION: DIVERT FLOW TO THE EAST";
        if (std::abs(body_.x - 454.5f) < 3 && std::abs(body_.y - 80) < 3)
            result.objective = (switchMask_ & 2) ? "ACTION: LOWER THE RETURN BRIDGE" : "ACTION: RAISE THE RETURN BRIDGE";
    }
    result.ticks = ticks_; result.seed = seed_; result.scene = scene_; result.complete = complete_;
    result.collisions = collisions_; result.grounded = body_.grounded;
    result.x = body_.x; result.y = body_.y; result.z = -body_.y;
    result.speed = body_.vx; result.clearance = body_.grounded ? 0.0f : 1.0f;
    return result;
}
uint32_t Sideworld::stateHash() const {
    uint32_t h = 2166136261u;
    auto add = [&h](uint32_t value) { for (unsigned i = 0; i < 4; ++i) { h ^= (value >> (i * 8)) & 255u; h *= 16777619u; } };
    add(ticks_); add(seed_); add(scene_); add(relayMask_); add(complete_ ? 1u : 0u);
    add(recoveries_); add(collisions_);
    for (float value : {body_.x, body_.y, body_.vx, body_.vy, cameraX_, cameraY_, checkpointX_, checkpointY_}) {
        uint32_t bits; std::memcpy(&bits, &value, sizeof(bits)); add(bits);
    }
    add(body_.grounded ? 1u : 0u); add(body_.coyote); add(body_.jumpBuffer);
    if (scene_ >= 3) { add(switchMask_); add(discoveryMask_); add(body_.climbing); add(uint32_t(body_.climbDirection)); add(body_.climbCooldown);
        add(mechanismCue_); add(uint32_t(body_.ladderLeft)); add(uint32_t(body_.ladderRight));
        add(uint32_t(body_.ladderTop)); add(uint32_t(body_.ladderBottom));
    }
    if (scene_ == frontier::Scene) add(frontierCheckpoint_);
    return h;
}
void Sideworld::setFrontierCheckpoint(uint8_t id) {
    const auto point = frontier::checkpoint(id);
    if (setCheckpoint(point.x,point.y)) frontierCheckpoint_ = id;
}
void Sideworld::updateFrontier(const Input& input) {
    if (mechanismCue_) --mechanismCue_;
    const auto& layout = expeditionLayout(scene_);
    for(unsigned i=0;i<2;++i) {
        const auto& m=layout.mechanisms[i];
        const float dx=body_.x-m.x,dy=body_.y-.85f-m.y;
        if((input.pressed&Action) && dx*dx+dy*dy<2.6f*2.6f) {
            const uint8_t wanted=uint8_t(switchMask_^(1u<<i));
            frontier::apply(world_,wanted);
            // Never close a gate around the body or revoke its occupied floor.
            if(overlapsSolid(world_,body_.x,body_.y)) frontier::apply(world_,switchMask_);
            else {switchMask_=wanted;mechanismCue_=150;setFrontierCheckpoint(i?4:1);}
            break;
        }
    }
    for(unsigned i=0;i<layout.archiveCount;++i) {
        const auto& a=layout.archives[i];const float dx=body_.x-a.x,dy=body_.y-.85f-a.y;
        if(dx*dx+dy*dy<1.8f*1.8f)discoveryMask_|=uint8_t(1u<<i);
    }
}
bool Sideworld::validFrontier(const uint8_t* p,size_t size) {
    return CampaignProgress::validFrontier(p,size);
}
bool Sideworld::exportFrontier(uint8_t* p,size_t size)const {
    if(!p||size!=16||scene_!=frontier::Scene)return false;
    std::memset(p,0,size);p[0]='F';p[1]='R';p[2]=1;p[3]=2;
    p[4]=switchMask_;p[5]=relayMask_;p[6]=discoveryMask_;p[7]=complete_;p[8]=frontierCheckpoint_;
    return true;
}
bool Sideworld::importFrontier(const uint8_t* p,size_t size) {
    if(scene_!=frontier::Scene||!validFrontier(p,size)||p[0]==0)return false;
    switchMask_=p[4];relayMask_=p[5];discoveryMask_=p[6];complete_=p[7];
    frontier::apply(world_,switchMask_);
    // Recipe1 allowed an upper bypass. Preserve its progress, but move an old
    // closed-gate/east-side checkpoint to the reachable west valve in recipe2.
    const uint8_t checkpoint=(p[3]==1&&!(switchMask_&1)&&p[8]>=2)?1:p[8];
    setFrontierCheckpoint(checkpoint);
    recover();recoveries_=0;return true;
}

}
