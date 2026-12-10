#pragma once
#include "../common/contracts.hpp"
#include <array>
#include <cmath>
#include <cstdint>

// Authored route cards, used only by qualification/replay. The pilot observes
// public Status and produces binary ordinary controls. It cannot write game
// state, access occupancy, teleport, or restore progress. This is route-assisted
// playability evidence, not evidence that a new human discovers every secret.
namespace tangents::sideworld::expedition_fixtures {
constexpr uint32_t Seed = 0x12345678u;
enum class Kind : uint8_t { Walk, Climb, Lever, Jump, Finish };
struct Step { Kind kind; float x, y; int8_t exitDirection = 1; };
struct Pilot {
    std::array<Step, 24> steps{};
    uint8_t count = 0, current = 0;
    bool climbing = false;
    uint32_t ticks = 0;
    void reset(uint8_t scene, bool exploration = false, bool highRoad = false) {
        *this = {};
        auto add = [this](Kind k, float x, float y = 0, int8_t direction = 1) { steps[count++] = {k,x,y,direction}; };
        if (scene == 3) {
            add(Kind::Climb,205.2f,50.6f,exploration?-1:1);
            if (exploration) { add(Kind::Walk,192.5f); add(Kind::Jump,201.8f); }
            add(Kind::Lever,215.5f,52); add(Kind::Finish,472);
        } else if (scene == 4) {
            add(Kind::Climb,147.2f,46.6f,exploration?-1:1);
            if (exploration) { add(Kind::Walk,132.5f); add(Kind::Jump,143.8f); }
            add(Kind::Walk,165); add(Kind::Lever,246.5f,78); add(Kind::Finish,504);
        } else if (scene == 5) {
            add(Kind::Climb,123.2f,38.6f,exploration?-1:1);
            if (exploration) { add(Kind::Walk,101.5f); add(Kind::Jump,119.8f); }
            add(Kind::Walk,175.5f); add(Kind::Lever,190.5f,40); add(Kind::Jump,195.8f); add(Kind::Finish,440);
        } else if (scene == 6) {
            if (highRoad) {
                add(Kind::Jump,138.5f); add(Kind::Jump,178.8f); add(Kind::Jump,308.5f); add(Kind::Jump,347.8f);
            } else {
                add(Kind::Climb,182.2f,55.6f); add(Kind::Climb,351.2f,46.6f);
            }
            add(Kind::Finish,504);
        } else {
            add(Kind::Climb,137.2f,44.6f,exploration?-1:1);
            if (exploration) { add(Kind::Walk,112.5f); add(Kind::Jump,133.8f); }
            add(Kind::Lever,176.5f,46);
            add(Kind::Climb,345.2f,36.6f,exploration?-1:1);
            if (exploration) { add(Kind::Walk,316.5f); add(Kind::Jump,341.8f); }
            add(Kind::Lever,368.5f,38); add(Kind::Finish,504);
        }
    }
    Input next(const Status& status) {
        ++ticks; Input input;
        if (status.complete || current >= count) return input;
        const Step step = steps[current];
        const float delta = step.x - status.x;
        if (step.kind == Kind::Finish) { input.x = delta >= 0 ? 1 : -1; return input; }
        if (step.kind == Kind::Walk) {
            if (std::abs(delta) <= .6f) { ++current; return next(status); }
            input.x = delta > 0 ? 1 : -1; return input;
        }
        if (step.kind == Kind::Jump) {
            input.x = 1;
            if (status.x >= step.x && status.grounded) { input.pressed = input.held = Action; ++current; }
            return input;
        }
        if (step.kind == Kind::Lever) {
            if (std::abs(delta) > .8f) { input.x = delta > 0 ? 1 : -1; return input; }
            if (std::abs(status.y - step.y) < 1.7f) { input.pressed = input.held = Action; ++current; }
            return input;
        }
        // Action starts a latched, collision-checked ladder climb. The held
        // direction chooses the normal dismount; one contact is sufficient.
        if (!climbing) {
            if (std::abs(delta) > .6f) { input.x = delta > 0 ? 1 : -1; return input; }
            input.pressed = input.held = Action; input.x = float(step.exitDirection); climbing = true;
        } else {
            input.x = float(step.exitDirection);
            if (status.y <= step.y) { ++current; climbing = false; }
        }
        return input;
    }
};
} // namespace tangents::sideworld::expedition_fixtures
