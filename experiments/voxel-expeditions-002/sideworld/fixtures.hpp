#pragma once
#include "../common/contracts.hpp"
#include <array>

// Recorded ordinary-input routes for the qualified three-stage world.
// Tests only: these do not move the player or edit game flags directly.
namespace tangents::sideworld::fixtures {
struct Route {
    const char* name;
    uint8_t scene;
    uint16_t ticks;
    uint8_t jumpCount;
    std::array<uint16_t, 4> jumpTicks;
    uint32_t expectedStateHash;
};
constexpr uint32_t Seed = 0x12345678u;
constexpr std::array<Route, 4> Routes{{
    {"prism-cut", 0, 1335, 1, {{681, 0, 0, 0}}, 2635295010u},
    {"mycelial-vault-descent-ascent", 1, 1335, 1, {{523, 0, 0, 0}}, 1520803648u},
    {"relay-foundry-gantry", 2, 1343, 4, {{385, 501, 897, 1004}}, 3420971057u},
    {"relay-foundry-service-tunnel", 2, 1359, 3, {{385, 913, 1020, 0}}, 0u}
}};
inline Input inputAt(const Route& route, uint32_t tick) {
    Input input;
    if (tick >= route.ticks) return input;
    input.x = 1;
    for (uint8_t jump = 0; jump < route.jumpCount; ++jump)
        if (tick == route.jumpTicks[jump]) input.held = input.pressed = Action;
    return input;
}
}
