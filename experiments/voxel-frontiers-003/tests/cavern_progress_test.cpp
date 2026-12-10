#include "../platform/cavern_esp32/progress_store.hpp"
#include <cstdio>
#include <cstdlib>
using tangents::cavern::Session;
using tangents::cavern_board::Record;
using tangents::cavern_board::ProgressStore;
namespace {
unsigned checks = 0;
void check(bool value, int line) {
  ++checks; if (!value) { std::fprintf(stderr, "Cave NVS failure line %d\n", line); std::abort(); }
}
#define CHECK(x) check(bool(x), __LINE__)
void install(unsigned slot, uint32_t sequence, const uint8_t* payload) {
  auto& record = cavern_nvs_review::slots[slot ? "cydcave003/cave-b" : "cydcave003/cave-a"];
  record.length = Record::Bytes; Record::encode(record.data.data(), sequence, payload);
}
}
int main() {
  namespace mock = cavern_nvs_review;
  mock::reset();
  // A distinct production namespace sentinel must survive every operation.
  auto& sentinel = mock::slots["cydexp002/a2"]; sentinel.length = 64; sentinel.data.fill(0xa5);
  const auto production = sentinel;
  Session session; ProgressStore store;
  CHECK(store.begin(session, 0)); CHECK(!store.restored()); CHECK(mock::lastNamespace == "cydcave003");
  session.speed(3.0f);
  CHECK(!store.service(session, 100)); CHECK(!store.service(session, 2099)); CHECK(mock::writes == 0);
  CHECK(session.beginFrame(1)); CHECK(!store.service(session, 2200)); CHECK(mock::writes == 0); session.endFrame();
  CHECK(store.service(session, 2200)); CHECK(store.writes() == 1); CHECK(mock::lastKey == "cave-a");
  CHECK(!store.service(session, 10000)); CHECK(mock::writes == 1);
  Session restored; ProgressStore restoredStore;
  CHECK(restoredStore.begin(restored, 0)); CHECK(restoredStore.restored()); CHECK(restored.game().cruiseSpeed() == 3.0f);
  session.speed(.8f); CHECK(!store.service(session, 11000));
  mock::corruptWrite = true; CHECK(!store.service(session, 13000)); CHECK(store.error() == ProgressStore::Error::Readback);
  Session fallback; ProgressStore fallbackStore;
  CHECK(fallbackStore.begin(fallback, 0)); CHECK(fallbackStore.restored()); CHECK(fallback.game().cruiseSpeed() == 3.0f);
  CHECK(!store.service(session, 14000)); mock::corruptWrite = false;
  CHECK(store.service(session, 18000)); CHECK(store.writes() == 2); CHECK(store.error() == ProgressStore::Error::None);
  Session latest; ProgressStore latestStore;
  CHECK(latestStore.begin(latest, 0)); CHECK(latestStore.restored()); CHECK(latest.game().cruiseSpeed() == .8f);
  session.speed(1.5f); CHECK(!store.service(session, 19000)); mock::shortWrite = true;
  CHECK(!store.service(session, 21000)); CHECK(store.error() == ProgressStore::Error::None);
  CHECK(!store.service(session, 23000)); CHECK(store.error() == ProgressStore::Error::Write);
  Session torn; ProgressStore tornStore;
  CHECK(tornStore.begin(torn, 0)); CHECK(tornStore.restored()); CHECK(torn.game().cruiseSpeed() == .8f);
  CHECK(mock::slots["cydexp002/a2"].length == production.length);
  CHECK(mock::slots["cydexp002/a2"].data == production.data);

  uint8_t low[64]{}, high[64]{};
  Session source; source.speed(.6f); CHECK(source.save(low, 64)); source.speed(3); CHECK(source.save(high, 64));
  // Sequence wrap and newest-selection are independent of gameplay revision.
  mock::reset(); install(0, 0xffffffffu, low); install(1, 0u, high);
  Session wrapped; ProgressStore wrapStore;
  CHECK(wrapStore.begin(wrapped, 0)); CHECK(wrapStore.restored()); CHECK(wrapped.game().cruiseSpeed() == 3);
  // A wrapper with a good CRC but semantically impossible CAV3 data falls back.
  high[6] = 8; tangents::CampaignProgress::put(high + 60, tangents::CampaignProgress::crc(high, 60));
  install(1, 1, high); Session semantic; ProgressStore semanticStore;
  CHECK(semanticStore.begin(semantic, 0)); CHECK(semanticStore.restored()); CHECK(semantic.game().cruiseSpeed() == .6f);
  for (unsigned byte = 0; byte < Record::Bytes; ++byte) {
    uint8_t raw[Record::Bytes]{}; Record::encode(raw, 42, low); raw[byte] ^= 1;
    uint32_t seq = 0; CHECK(!Record::decode(raw, sizeof raw, seq));
  }
  mock::reset(); mock::slots["cydcave003/cave-a"].length = 17;
  Session invalid; ProgressStore invalidStore;
  CHECK(invalidStore.begin(invalid, 0)); CHECK(!invalidStore.restored());
  CHECK(invalidStore.error() == ProgressStore::Error::InvalidRecord);
  CHECK(!invalidStore.service(invalid, 9000)); CHECK(mock::writes == 0);
  const auto damaged = mock::slots["cydcave003/cave-a"];
  CHECK(!invalidStore.service(invalid, 12000)); CHECK(mock::slots["cydcave003/cave-a"].data == damaged.data);
  invalid.speed(3); CHECK(!invalidStore.service(invalid, 13000));
  CHECK(invalidStore.service(invalid, 15000)); CHECK(mock::writes == 1);
  Session afterInvalid; ProgressStore afterInvalidStore;
  CHECK(afterInvalidStore.begin(afterInvalid, 0)); CHECK(afterInvalidStore.restored());
  CHECK(afterInvalid.game().cruiseSpeed() == 3);
  mock::openResult = false; ProgressStore unavailable;
  CHECK(!unavailable.begin(invalid, 0)); CHECK(!unavailable.service(invalid, 9000));
  CHECK(unavailable.error() == ProgressStore::Error::Open);
  mock::reset(); Session timer; ProgressStore timerStore;
  CHECK(timerStore.begin(timer, 0xfffffff0u)); timer.speed(3);
  CHECK(!timerStore.service(timer, 0xfffffff0u)); CHECK(!timerStore.service(timer, 1000));
  CHECK(timerStore.service(timer, 2000));
  std::printf("{\"result\":\"PASS\",\"checks\":%u,\"actual_transport\":true,\"separate_namespace\":true,\"physical_power_loss\":\"NOT RUN\"}\n", checks);
}
