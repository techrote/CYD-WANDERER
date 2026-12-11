// Actual optional board setup/queue/projection/display/loop against peripheral
// doubles. No serial port, physical display, or board is opened by this test.
#include <cstdio>
#include <cstdlib>
#define setup reviewed_cavern_setup
#define loop reviewed_cavern_loop
#include "../platform/cavern_esp32/main.cpp"
#undef setup
#undef loop
namespace {
unsigned checks = 0;
void check(bool value, int line) {
  ++checks; if (!value) { std::fprintf(stderr, "Cave adapter failure line %d\n", line); std::abort(); }
}
#define CHECK(x) check(bool(x), __LINE__)
void raw(bool down, int x = 2050, int y = 2050, int pressure = 1000) {
  esp32_review::touched = down; esp32_review::rawX = x; esp32_review::rawY = y; esp32_review::rawZ = pressure;
}
void sample() { esp32_review::clockUs += 8000; poll(nullptr); dispatch(); }
}
int main() {
  cavern_nvs_review::reset(); esp32_review::clockUs = 100000; raw(false); reviewed_cavern_setup();
  CHECK(ready && game && touchReady); CHECK(resources.bytes() == sizeof(Session) + 10240);
  CHECK(esp32_review::allocations.size() == 3);
  CHECK(esp32_review::allocations[0].bytes == 5120 && esp32_review::allocations[1].bytes == 5120);
  CHECK(esp32_review::allocations[2].caps == (MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  CHECK(esp32_review::lcdClock == 40000000 && esp32_review::displayRotation == 5);
  CHECK(cavern_nvs_review::lastNamespace == "cydcave003");
  CHECK(tangent_resource_descriptor.mode == 3);
  CHECK(esp32_review::serialMessages.find("host-witness") != std::string::npos);

  // Ordinary raw contact down and displacement traverse the real sensor
  // mapping, acquisition queue, Session router and C++ camera.
  const auto initial = game->game().stateHash();
  raw(true); sample(); raw(true, 2050, 3200); sample(); game->advance(100000);
  CHECK(game->game().stateHash() != initial); CHECK(game->game().status().heading != 1.57079632679f);
  raw(false); sample();

  // Projection callbacks can acquire, queue, yield, and measure only.
  const auto state = game->game().stateHash(); serviceUs = serviceCalls = 0;
  legacyProjectionService = true; serviceBudget.begin(micros());
  raw(true); CHECK(game->beginFrame(1, projectionService, nullptr));
  CHECK(game->frameActive() && serviceCalls == 30); CHECK(serviceUs == 30000);
  CHECK(serviceBudget.yields() == 30 && yieldUs == 30000);
  CHECK(game->game().stateHash() == state); CHECK(!progressStore.service(*game, 999999));
  CHECK(cavern_nvs_review::writes == 0);
  for (unsigned i = 0; i < 40; ++i) { esp32_review::clockUs += 8000; poll(nullptr); }
  CHECK(overflow && inputDrops > 0); CHECK(game->game().stateHash() == state);
  game->endFrame(); dispatch(); CHECK(!overflow && rd == wr && game->paused());
  // A held finger cannot resume or steer after queue cancellation.
  const auto stopped = game->game().stateHash();
  raw(true, 3220, 2050); sample(); game->advance(100000); CHECK(game->game().stateHash() == stopped);
  raw(false); sample(); CHECK(game->paused()); game->pause(false);

  // A paused matched frame exercises real joined row rendering and the DMA
  // pipeline in both dispatch modes. Mock counters do not claim FreeRTOS timing.
  game->pause(true); raw(false); esp32_review::clockPerSubmit = 2000;
  const auto beforeFrames = frames; reviewed_cavern_loop();
  CHECK(frames == beforeFrames + 1 && !game->frameActive());
  CHECK(serviceCalls == 30 && serviceUs == 30000);
  const uint32_t image = esp32_review::displayHash;
  CHECK(esp32_review::rowJobs >= 30);
  const auto rowCount = esp32_review::rowJobs;
  esp32_review::serialInput = "t?"; reviewed_cavern_loop();
  CHECK(esp32_review::rowJobs == rowCount); CHECK(esp32_review::displayHash == image);
  CHECK(esp32_review::serialMessages.find("completed_interval_us") != std::string::npos);
  CHECK(esp32_review::serialMessages.find("projection_service_us") != std::string::npos);
  CHECK(esp32_review::serialMessages.find("simulation_us") != std::string::npos);
  CHECK(esp32_review::serialMessages.find("input_dispatch_us") != std::string::npos);
  CHECK(esp32_review::serialMessages.find("persistence_us") != std::string::npos);
  CHECK(esp32_review::serialMessages.find("projection_yields") != std::string::npos);
  CHECK(esp32_review::serialMessages.find("input_queue_highwater") != std::string::npos);
  // The same real frame under a frozen projection clock has no elapsed-budget
  // sleep. It must still run every acquisition callback and produce every pixel.
  esp32_review::serialInput = "s?"; reviewed_cavern_loop();
  CHECK(!legacyProjectionService && serviceCalls == 30);
  CHECK(serviceBudget.yields() == 0 && yieldUs == 0 && serviceUs == 0);
  CHECK(esp32_review::displayHash == image);
  // Exercise the actual selector at the same paused pose and game state.
  const auto shadeState = game->game().stateHash();
  uint8_t shadeSave[64]{}, shadeAfter[64]{};
  CHECK(game->save(shadeSave,64));
  CHECK(!flatFacesRequested && !lastFlatFaces);
  esp32_review::serialInput = "g?"; reviewed_cavern_loop();
  CHECK(flatFacesRequested && lastFlatFaces);
  CHECK(esp32_review::serialMessages.find("\"flat_shading_requested\":true,\"flat_shading_last_present\":false") != std::string::npos);
  CHECK(esp32_review::displayHash != image && serviceCalls == 30);
  CHECK(game->game().stateHash() == shadeState);
  CHECK(game->save(shadeAfter,64) && std::memcmp(shadeAfter,shadeSave,64)==0);
  esp32_review::serialInput = "g?"; reviewed_cavern_loop();
  CHECK(!flatFacesRequested && !lastFlatFaces);
  CHECK(esp32_review::serialMessages.find("\"flat_shading_requested\":false,\"flat_shading_last_present\":true") != std::string::npos);
  CHECK(esp32_review::displayHash == image);
  // Use the real callback, acquisition queue and frame fence with explicit
  // simulated compute costs. This is a scheduling model, not ESP32 timing.
  for (const uint32_t chunkUs : {50u, 500u, 2000u, 9000u}) {
    rd = wr = 0; overflow = false; raw(false); serviceUs = serviceCalls = yieldUs = 0;
    serviceBudget.begin(micros()); CHECK(game->beginFrame(1));
    const auto unchanged = game->game().stateHash();
    for (unsigned rowBlock = 0; rowBlock < 30; ++rowBlock) {
      esp32_review::clockUs += chunkUs; projectionService(nullptr);
    }
    CHECK(serviceCalls == 30);
    CHECK(serviceBudget.yields() == (chunkUs == 50 ? 0u : chunkUs == 500 ? 1u : chunkUs == 2000 ? 7u : 30u));
    CHECK(serviceUs == serviceBudget.yields() * 1000);
    CHECK(serviceBudget.maxRunUs() <= tangents::cavern_board::ServiceBudget::BudgetUs + chunkUs);
    CHECK(game->game().stateHash() == unchanged && game->frameActive());
    game->endFrame(); dispatch();
  }
  CHECK(!game->frameActive());
  fail("review teardown"); CHECK(!ready && !game && esp32_review::allocations.empty());
  for (unsigned at = 1; at <= 3; ++at) {
    esp32_review::allocationCalls = 0; esp32_review::failAllocation = at;
    reviewed_cavern_setup(); CHECK(!ready && !game && esp32_review::allocations.empty());
  }
  esp32_review::failAllocation = 0; esp32_review::allocationCalls = 0; esp32_review::touchBeginResult = false;
  reviewed_cavern_setup(); CHECK(!ready && !game && esp32_review::allocations.empty());
  esp32_review::touchBeginResult = true; esp32_review::workerBeginResult = false;
  reviewed_cavern_setup(); CHECK(ready && game && !worker.ready());
  reviewed_cavern_loop(); CHECK(!game->frameActive()); fail("review teardown");
  CHECK(esp32_review::allocations.empty());
  std::printf("{\"result\":\"PASS\",\"checks\":%u,\"actual_setup_poll_dispatch_loop\":true,\"real_projection_service\":true,\"physical_hardware\":false}\n", checks);
}
