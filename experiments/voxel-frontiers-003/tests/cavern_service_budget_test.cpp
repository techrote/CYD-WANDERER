#include "../platform/cavern_esp32/service_budget.hpp"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
int main() {
  using tangents::cavern_board::ServiceBudget;
  unsigned checks = 0;
  const auto check = [&](bool ok) { ++checks; if (!ok) std::abort(); };
  for (uint32_t start : {0u, 1u, 0xfffffff0u}) {
    ServiceBudget budget; budget.begin(start);
    check(!budget.due(start, false));
    check(!budget.due(start + 7999u, false));
    check(budget.due(start + 8000u, false));
    check(budget.maxRunUs() == 8000);
    budget.yielded(start + 18000u); // a 10 ms tick cannot count as fresh compute
    check(budget.yields() == 1);
    check(!budget.due(start + 18000u, false));
    check(!budget.due(start + 25999u, false));
    check(budget.due(start + 26000u, false));
    check(budget.due(start + 26000u, true));
    budget.begin(start); check(budget.yields() == 0 && budget.maxRunUs() == 0);
    check(budget.due(start, true));
  }
  std::printf("{\"result\":\"PASS\",\"checks\":%u,\"counter_wrap\":true,\"budget_us\":8000,\"physical_hardware\":false}\n", checks);
}
