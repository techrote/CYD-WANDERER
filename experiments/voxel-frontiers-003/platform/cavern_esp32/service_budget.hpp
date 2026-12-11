#pragma once
#include <cstdint>

namespace tangents::cavern_board {
// Acquisition still happens after every four internal rows. Only the decision
// to sleep for a scheduler tick changes. Unsigned elapsed arithmetic deliberately
// handles the ESP32 microsecond counter wrapping; no wall-clock FPS is inferred.
class ServiceBudget {
public:
  static constexpr uint32_t BudgetUs = 8000;
  void begin(uint32_t now) { lastYield_ = now; maxRun_ = yields_ = 0; }
  bool due(uint32_t now, bool legacy) {
    const uint32_t elapsed = now - lastYield_;
    if (elapsed > maxRun_) maxRun_ = elapsed;
    return legacy || elapsed >= BudgetUs;
  }
  void yielded(uint32_t now) { lastYield_ = now; ++yields_; }
  uint32_t yields() const { return yields_; }
  uint32_t maxRunUs() const { return maxRun_; }
private:
  uint32_t lastYield_ = 0, maxRun_ = 0, yields_ = 0;
};
static_assert(sizeof(ServiceBudget) == 12, "One bounded service accounting record");
}
