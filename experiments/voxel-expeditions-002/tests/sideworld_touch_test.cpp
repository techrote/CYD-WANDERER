// Independent end-to-end single-contact witnesses. No state editing or direct
// Engine::step is used for the touch-controlled game.
#include "../common/engine.hpp"
#include "../sideworld/fixtures.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace tangents;
namespace {
unsigned checks = 0;
void check(bool value, const char* why) {
    ++checks;
    if (!value) { std::fprintf(stderr, "SIDEWORLD TOUCH FAIL: %s\n", why); std::exit(1); }
}
void ticks(Engine& engine, unsigned count) {
    for (unsigned tick = 0; tick < count; ++tick) engine.advance(16667);
}
void gestureEdges() {
    for (int startX : {40, 280}) {
        InputRouter input; input.mode(Mode::Sideworld);
        const float direction = startX < 80 ? -1.0f : 1.0f;
        input.pointer(true, startX, 228);
        check(input.consume().x == direction, "footer contact starts captured direction");
        input.pointer(true, startX, 210); // Exactly eighteen pixels upward.
        auto state = input.consume();
        check(state.x == direction && (state.pressed & Action), "captured footer supports upward jump");
        for (int held = 0; held < 30; ++held) {
            input.pointer(true, startX, 205);
            state = input.consume();
            check(state.x == direction && !(state.pressed & Action), "held-high contact does not repeat jump edge");
        }
        input.pointer(true, startX, 221); input.consume(); // Seven pixels away: not rearmed.
        input.pointer(true, startX, 205);
        check(!(input.consume().pressed & Action), "hysteresis excludes near-threshold chatter");
        input.pointer(true, startX, 223); input.consume(); // Within five pixels: rearmed.
        input.pointer(true, startX, 205);
        check(input.consume().pressed & Action, "return near origin permits another jump without release");
        input.pointer(true, 320 - startX, 205);
        check(input.consume().x == direction, "crossing to opposite footer retains captured direction");
        input.pointer(false, 320 - startX, 228);
        state = input.consume();
        check(state.x == 0 && state.pressed == 0 && !state.pointerPressed && input.command() == UiCommand::None,
              "dragged release never taps another button or world target");
    }
    InputRouter input; input.mode(Mode::Sideworld);
    input.pointer(true, 270, 170); input.pointer(true, 270, 150);
    auto state = input.consume();
    check(state.x == 1 && (state.pressed & Action), "scene steering retains equivalent single-contact gesture");
}
void fences() {
    Engine engine; check(engine.select(Mode::Sideworld, 0, 0x12345678u), "select Sideworld");
    engine.pointer(true, 280, 228); ticks(engine, 60);
    check(engine.status().x > 10, "ordinary footer hold moves the integrated game");
    engine.pointer(true, -1, 228, false);
    const float stoppedX = engine.status().x;
    const uint32_t beforeGapTicks = engine.status().ticks;
    engine.advance(500000);
    check(engine.status().x == stoppedX && engine.status().ticks - beforeGapTicks == 8,
          "invalid acquisition cancels momentum and bounded catch-up cannot move it");
    engine.pointer(true, 280, 228); ticks(engine, 2);
    check(engine.status().x == stoppedX, "valid held samples cannot bypass invalid-acquisition fence");
    engine.pointer(false, 280, 228); engine.pointer(true, 280, 228); ticks(engine, 2);
    check(engine.status().x > stoppedX, "valid release then fresh contact resumes control");
    engine.menu(); const uint32_t menuTicks = engine.status().ticks; const float menuX = engine.status().x;
    check(engine.paused(), "menu pauses while contact is held"); ticks(engine, 30);
    check(engine.status().ticks == menuTicks, "menu owns input without simulation ticks");
    engine.menu(); engine.pointer(true, 280, 205); ticks(engine, 3);
    check(engine.status().x == menuX && engine.status().grounded, "held contact and swipe cannot leak across menu resume");
    engine.pointer(false, 280, 228); engine.pointer(true, 280, 228); ticks(engine, 2);
    check(engine.status().x > menuX, "fresh post-menu contact works");
    engine.focusLost(); const float focusX = engine.status().x; const uint32_t focusTicks = engine.status().ticks;
    check(engine.paused(), "focus loss pauses the game"); ticks(engine, 30);
    check(engine.status().ticks == focusTicks, "focus loss does not advance simulation");
    // A newly reported contact while paused is still fenced on resume.
    engine.pointer(true, 280, 228); engine.pause(false); ticks(engine, 3);
    check(engine.status().x == focusX, "held focus-return contact cannot move through resume fence");
    engine.pointer(false, 280, 228); engine.pointer(true, 280, 228); ticks(engine, 2);
    check(engine.status().x > focusX, "fresh post-focus contact works");
    check(engine.nextScene(), "scene changes outside a prepared frame");
    const float freshX = engine.status().x; engine.pointer(true, 280, 205); ticks(engine, 3);
    check(engine.status().x == freshX && engine.status().grounded, "held gesture cannot move or jump in a newly selected scene");
    engine.pointer(false, 280, 228); engine.pointer(true, 280, 228); ticks(engine, 3);
    check(engine.status().x > freshX, "fresh contact starts the new scene");
}
void fullRoutes() {
    std::puts("{\"routes\":[");
    unsigned routeIndex = 0;
    for (const auto& route : sideworld::fixtures::Routes) {
        Engine engine; check(engine.select(Mode::Sideworld, route.scene, sideworld::fixtures::Seed), "route selects its scene");
        sideworld::Sideworld reference; reference.reset(route.scene, sideworld::fixtures::Seed);
        // Exactly one down event. It remains held until after challenge completion.
        engine.pointer(true, 280, 228);
        int returnAt = -1;
        for (uint32_t tick = 0; tick < route.ticks; ++tick) {
            const Input recorded = sideworld::fixtures::inputAt(route, tick);
            if (int(tick) == returnAt) engine.pointer(true, 280, 228);
            if (recorded.pressed & Action) {
                engine.pointer(true, 280, 204); returnAt = int(tick) + 4;
            }
            engine.advance(16667); reference.tick(recorded);
            check(engine.status().ticks == tick + 1, "integrated clock issues one fixed tick per sample");
            const auto actual = engine.status(), expected = reference.status();
            check(std::abs(actual.x - expected.x) < .00001f && std::abs(actual.y - expected.y) < .00001f,
                  "one-contact position matches independently replayed ordinary-input reference");
            check(actual.collected == expected.collected && actual.complete == expected.complete,
                  "one-contact world interaction matches recorded challenge");
        }
        const auto status = engine.status();
        check(status.complete && status.collected == 3, "single held contact completes the whole challenge");
        check(reference.recoveries() == 0, "reference route needed no recovery or teleport");
        if (route.expectedStateHash) check(reference.stateHash() == route.expectedStateHash, "touch fixture is bound to expected authority hash");
        std::printf("%s{\"name\":\"%s\",\"scene\":%u,\"ticks\":%u,\"single_contact\":true,\"upward_swipes\":%u,\"collected\":%u,\"complete\":true}",
                    routeIndex++ ? ",\n" : "", route.name, unsigned(route.scene), status.ticks, unsigned(route.jumpCount), unsigned(status.collected));
        engine.pointer(false, 280, 228);
    }
    std::printf("\n],\"checks\":%u,\"status\":\"PASS\",\"physical_touch\":\"NOT RUN\"}\n", checks);
}
}
int main() { gestureEdges(); fences(); fullRoutes(); }
