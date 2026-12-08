#include "sideworld.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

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
uint8_t World::material(int x, int y) const {
    if (x < 0 || x >= WorldWidth || y < 0 || y >= WorldHeight) return 0;
    const unsigned cell = unsigned(y * WorldWidth + x);
    return uint8_t((cells_[cell >> 1] >> ((cell & 1u) * 4u)) & 15u);
}
bool World::solid(int x, int y) const {
    if (x < 0 || x >= WorldWidth || y < 0) return true;
    return material(x, y) != 0;
}
void World::set(int x, int y, uint8_t value) {
    if (x < 0 || x >= WorldWidth || y < 0 || y >= WorldHeight) return;
    const unsigned cell = unsigned(y * WorldWidth + x), shift = (cell & 1u) * 4u;
    cells_[cell >> 1] = uint8_t((cells_[cell >> 1] & ~(15u << shift)) | ((value & 15u) << shift));
}
void World::rectangle(int x0, int y0, int x1, int y1, uint8_t value) {
    for (int y = std::max(0, y0); y < std::min(WorldHeight, y1); ++y)
        for (int x = std::max(0, x0); x < std::min(WorldWidth, x1); ++x) set(x, y, value);
}
int World::surface(int x) const {
    for (int y = 0; y < WorldHeight; ++y) if (material(x, y)) return y;
    return WorldHeight;
}
uint32_t World::hash() const {
    uint32_t h = 2166136261u; for (uint8_t cell : cells_) { h ^= cell; h *= 16777619u; } return h;
}
void World::setExitGate(uint8_t scene, bool closed) {
    for (int x = 179; x < 181; ++x) {
        const int ground = routeSurface(uint8_t(scene % 3), x);
        rectangle(x, ground - 6, x + 1, ground, closed ? 8 : 0);
    }
}
void World::generate(uint8_t scene, uint32_t seed) {
    clear(); scene %= 3;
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
    if (x < -BodyHalfWidth || x > float(WorldWidth) + BodyHalfWidth || feetY < -BodyHeight) return true;
    if (feetY >= float(WorldHeight) + BodyHeight) return false;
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
    const float axis = saneAxis(input.x);
    if (body.grounded) body.coyote = 7;
    else if (body.coyote) --body.coyote;
    if (input.pressed & Action) body.jumpBuffer = 8;
    else if (body.jumpBuffer) --body.jumpBuffer;
    body.vx = approach(body.vx, axis * MaxSpeed, (axis == 0 ? 45.0f : 32.0f) * TickSeconds);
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
                                   float(WorldWidth) - BodyHalfWidth - Epsilon);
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
    return names[scene % SceneCount];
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
    palette_[8] = blend(relayColor_, rgb565(238,97,103), 128);
    for (unsigned i = 0; i < 16; ++i) {
        lightPalette_[i] = blend(palette_[i], rgb565(224,244,236), 70);
        shadePalette_[i] = blend(palette_[i], rgb565(12,17,29), 80);
    }
}
void Sideworld::reset(uint8_t scene, uint32_t seed) {
    scene_ = scene % SceneCount; seed_ = seed; ticks_ = 0; relayMask_ = 0;
    collisions_ = 0; recoveries_ = 0; complete_ = false;
    world_.generate(scene_, seed_); configurePalette();
    body_ = {}; body_.x = 5; body_.y = float(routeSurface(scene_, 5)); body_.grounded = true;
    previous_ = body_; checkpointX_ = body_.x; checkpointY_ = body_.y;
    const int locations[3][3] = {{31, 82, 153}, {27, 69, 153}, {33, 123, 170}};
    for (unsigned i = 0; i < relays_.size(); ++i) {
        relays_[i].x = float(locations[scene_][i]) + 0.5f;
        relays_[i].y = float(routeSurface(scene_, locations[scene_][i])) - 1.0f;
    }
    cameraX_ = previousCameraX_ = 0;
    cameraY_ = previousCameraY_ = clamp(body_.y - 17.5f, 0.0f, float(WorldHeight - Height / CellPixels));
    prepare(1.0f, RenderSettings{});
}
void Sideworld::recover() {
    body_.x = checkpointX_; body_.y = checkpointY_; body_.vx = body_.vy = 0;
    body_.grounded = true; body_.coyote = body_.jumpBuffer = 0; previous_ = body_;
    cameraX_ = previousCameraX_ = clamp(body_.x - 15.0f, 0.0f, float(WorldWidth - Width / CellPixels));
    cameraY_ = previousCameraY_ = clamp(body_.y - 17.5f, 0.0f, float(WorldHeight - Height / CellPixels));
    if (recoveries_ != 65535u) ++recoveries_;
}
void Sideworld::cancelInput() {
    body_.vx = 0; body_.jumpBuffer = 0;
    previous_ = body_; previousCameraX_ = cameraX_; previousCameraY_ = cameraY_;
}
void Sideworld::tick(const Input& input) {
    previous_ = body_; previousCameraX_ = cameraX_; previousCameraY_ = cameraY_;
    ++ticks_;
    if (input.pressed & Alternate) { recover(); return; }
    const MotionResult motion = physicsTick(world_, body_, input);
    if ((motion.wall || motion.ceiling) && collisions_ != 65535u) ++collisions_;
    if (body_.y > 57.5f || !std::isfinite(body_.x) || !std::isfinite(body_.y)) { recover(); return; }
    const uint8_t previousMask = relayMask_;
    for (unsigned i = 0; i < relays_.size(); ++i) {
        const float dx = body_.x - relays_[i].x, dy = body_.y - 0.85f - relays_[i].y;
        if (!(relayMask_ & (1u << i)) && dx * dx + dy * dy < 2.35f * 2.35f) {
            relayMask_ |= uint8_t(1u << i);
            checkpointX_ = relays_[i].x; checkpointY_ = relays_[i].y + 1.0f;
        }
    }
    if (previousMask != 7 && relayMask_ == 7) world_.setExitGate(scene_, false);
    if (relayMask_ == 7 && body_.x > 182.0f && body_.x < 187.0f &&
        std::abs(body_.y - float(routeSurface(scene_, 184))) < 2.5f) complete_ = true;
    const float lookAhead = settings_.calm ? 0.0f : body_.vx * 0.34f;
    const float desiredX = clamp(body_.x - 16.0f + lookAhead, 0.0f, float(WorldWidth - Width / CellPixels));
    const float desiredY = clamp(body_.y - 17.5f, 0.0f, float(WorldHeight - Height / CellPixels));
    // Smooth once per authoritative tick; presentation then interpolates this same camera.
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
    for (const Relay& relay : relays_)
        markOverlay((relay.x - view_.x) * CellPixels, (relay.y - view_.y) * CellPixels, 9, 28, 9);
    markOverlay((184.0f - view_.x) * CellPixels,
                (float(routeSurface(scene_, 184)) - view_.y) * CellPixels, 14, 47, 2);
    counters_ = {};
    // These are explicit prepared full-frame budgets, not mutable row instrumentation.
    // Four occupancy lookups per pixel conservatively cover front/three extrusion taps.
    counters_.terrainSamples = 4 * Width * Height;
    counters_.spans = Height; counters_.pixels = Width * Height;
    const int firstX = floorInt(view_.x), firstY = floorInt(view_.y);
    for (int y = firstY; y <= firstY + Height / CellPixels; ++y)
        for (int x = firstX; x <= firstX + Width / CellPixels; ++x) {
            if (world_.material(x, y)) {
                counters_.faces += world_.material(x, y - 1) == 0;
                counters_.faces += world_.material(x - 1, y) == 0;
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
    if (scene_ == 0) {
        // Fixed sparse stars, not an animated noise field.
        const uint32_t h = mix(uint32_t((x / 2) * 193 + (y / 2) * 719) ^ seed_);
        if (y < 65 && x % 2 == 0 && y % 2 == 0 && (h & 1023u) == 0u) color = rgb565(150,172,195);
    } else if (scene_ == 1 && settings_.quality != Quality::Fast) {
        // Silhouettes have no collision; all foreground caps/stalks are occupancy.
        const float worldX = float(x) + (settings_.calm ? 0.0f : view_.x * CellPixels * 0.18f);
        const int stalk = floorInt(worldX / 61.0f);
        const float local = worldX - float(stalk * 61) - 30.0f;
        const int base = 173 + int(mix(seed_ ^ uint32_t(stalk)) % 28u);
        const int capY = base - 46;
        if (std::abs(local) < 2.0f && y > capY && y < base) color = rgb565(37,68,73);
        if (std::abs(local) < 17 && y > capY - 8 && y < capY + 2 &&
            local * local / 289.0f + float((y - capY) * (y - capY)) / 100.0f < 1.0f)
            color = rgb565(57,68,97);
    } else if (scene_ == 2) {
        const float worldX = float(x) + (settings_.calm ? 0.0f : view_.x * CellPixels * 0.16f);
        const int column = floorInt(worldX / 47.0f);
        const float local = worldX - float(column * 47);
        const int top = 61 + int(mix(seed_ ^ uint32_t(column)) % 54u);
        if (local > 8 && local < 32 && y > top && y < 173) {
            color = blend(farColor_, skyTop_, 48);
            if (y % 17 == 0 && local > 13 && local < 17) color = rgb565(111,103,93);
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
    for (unsigned i = 0; i < relays_.size(); ++i) {
        const float rx = (relays_[i].x - view_.x) * CellPixels;
        const float ry = (relays_[i].y - view_.y) * CellPixels;
        const float ax = std::abs(float(x) + 0.5f - rx), ay = float(y) + 0.5f - ry;
        if (ax < 1.6f && ay > -13 && ay < 8) color = shadePalette_[6];
        if (ax + std::abs(ay + 13) < 6.4f) color = relayMask_ & (1u << i) ? trimColor_ : relayColor_;
        if (relayMask_ & (1u << i)) {
            if (ay > -24 && ay < -21 && ax < 8) color = trimColor_;
        } else if (settings_.guidance && ay > -27 && ay < -23 && ax < 5.0f - std::abs(ay + 25)) color = relayColor_;
    }
    const float exitX = (184.0f - view_.x) * CellPixels;
    const float exitY = (float(routeSurface(scene_, 184)) - view_.y) * CellPixels;
    const float ex = std::abs(float(x) + 0.5f - exitX), ey = float(y) + 0.5f - exitY;
    if (ey > -46 && ey < 0 && ex > 10 && ex < 13) color = lightPalette_[6];
    if (ey > -46 && ey < -42 && ex < 13) color = relayMask_ == 7 ? relayColor_ : shadePalette_[6];
    if (complete_ && ey > -38 && ey < -31 && ex < 8) color = trimColor_;
    return color;
}
void Sideworld::renderRow(int y, int x, int count, uint16_t* out) const {
    if (!out || y < 0 || y >= Height || x < 0 || count <= 0 || count > Width || x > Width - count) return;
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
Status Sideworld::status() const {
    Status result;
    result.title = sceneName(scene_);
    result.objective = complete_ ? "EXPEDITION COMPLETE - RESTART OR EXPLORE" :
        relayMask_ == 7 ? "GATE OPEN - REACH THE EXIT MAST" : "RESTORE 3 RELAYS - JUMP THE BROKEN SPANS";
    result.ticks = ticks_; result.seed = seed_; result.scene = scene_;
    result.collected = countBits(relayMask_); result.total = 3; result.complete = complete_;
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
    return h;
}
}
