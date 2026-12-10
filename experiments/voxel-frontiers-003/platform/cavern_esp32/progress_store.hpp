#pragma once
#include "../../cavern/session.hpp"
#include "../../common/progress.hpp"
#include <Preferences.h>
#include <cstring>

namespace tangents::cavern_board {
// This transport has its own namespace. It never reads or overwrites the
// established three-engine campaign records in cydexp002.
struct Record {
  static constexpr size_t Bytes = 80, PayloadOffset = 12;
  static void encode(uint8_t* out, uint32_t sequence, const uint8_t* payload) {
    std::memset(out, 0, Bytes);
    std::memcpy(out, "C3NV", 4); out[4] = 1; out[5] = uint8_t(Bytes);
    CampaignProgress::put(out + 8, sequence);
    std::memcpy(out + PayloadOffset, payload, cavern::Cavern::SaveBytes);
    CampaignProgress::put(out + 76, CampaignProgress::crc(out, 76));
  }
  static bool decode(const uint8_t* data, size_t size, uint32_t& sequence) {
    if (!data || size != Bytes || std::memcmp(data, "C3NV", 4) ||
        data[4] != 1 || data[5] != Bytes || data[6] || data[7] ||
        CampaignProgress::get(data + 76) != CampaignProgress::crc(data, 76)) return false;
    sequence = CampaignProgress::get(data + 8);
    return true;
  }
  static bool newer(uint32_t a, uint32_t b) { return a != b && uint32_t(a - b) < 0x80000000u; }
};

class ProgressStore {
 public:
  enum class Error : uint8_t { None, Open, InvalidRecord, Write, Readback };
  bool begin(cavern::Session& session, uint32_t now) {
    end();
    ready_ = preferences_.begin("cydcave003", false);
    if (!ready_) { error_ = Error::Open; return false; }
    uint8_t data[2][Record::Bytes]{};
    uint32_t sequence[2]{};
    bool valid[2]{}, any = false;
    for (unsigned i = 0; i < 2; ++i) {
      const size_t bytes = preferences_.getBytesLength(key(i));
      any = any || bytes != 0;
      valid[i] = bytes == Record::Bytes &&
        preferences_.getBytes(key(i), data[i], Record::Bytes) == Record::Bytes &&
        Record::decode(data[i], Record::Bytes, sequence[i]);
    }
    const unsigned first = valid[1] && (!valid[0] || Record::newer(sequence[1], sequence[0])) ? 1 : 0;
    active_ = 1; sequence_ = 0;
    for (unsigned attempt = 0; attempt < 2; ++attempt) {
      const unsigned i = first ^ attempt;
      // Session::load performs the CAV3 semantic/CRC checks before mutation.
      if (valid[i] && session.load(data[i] + Record::PayloadOffset, cavern::Cavern::SaveBytes)) {
        active_ = i; sequence_ = sequence[i]; restored_ = true; break;
      }
    }
    error_ = any && !restored_ ? Error::InvalidRecord : Error::None;
    observed_ = saved_ = session.game().revision();
    changed_ = lastAttempt_ = now; pending_ = attempted_ = false;
    return true;
  }
  void end() {
    if (ready_) preferences_.end();
    ready_ = pending_ = restored_ = false; error_ = Error::None;
  }
  bool service(cavern::Session& session, uint32_t now) {
    if (!ready_ || session.frameActive()) return false;
    const uint32_t revision = session.game().revision();
    if (revision != observed_) { observed_ = revision; changed_ = now; pending_ = revision != saved_; }
    if (!pending_ || uint32_t(now - changed_) < 2000 ||
        (attempted_ && uint32_t(now - lastAttempt_) < 5000)) return false;
    attempted_ = true; lastAttempt_ = now;
    uint8_t payload[cavern::Cavern::SaveBytes]{}, data[Record::Bytes]{}, readback[Record::Bytes]{};
    if (!session.save(payload, sizeof payload)) return false;
    Record::encode(data, sequence_ + 1u, payload);
    const unsigned destination = active_ ^ 1u;
    if (preferences_.putBytes(key(destination), data, sizeof data) != sizeof data) {
      error_ = Error::Write; return false;
    }
    uint32_t sequence = 0;
    if (preferences_.getBytesLength(key(destination)) != sizeof data ||
        preferences_.getBytes(key(destination), readback, sizeof readback) != sizeof readback ||
        std::memcmp(data, readback, sizeof data) ||
        !Record::decode(readback, sizeof readback, sequence) || sequence != sequence_ + 1u) {
      error_ = Error::Readback; return false;
    }
    active_ = destination; sequence_ = sequence; saved_ = observed_;
    pending_ = false; error_ = Error::None; ++writes_; return true;
  }
  bool ready() const { return ready_; }
  bool restored() const { return restored_; }
  bool pending() const { return pending_; }
  Error error() const { return error_; }
  uint32_t writes() const { return writes_; }
 private:
  static const char* key(unsigned i) { return i ? "cave-b" : "cave-a"; }
  Preferences preferences_;
  uint32_t observed_ = 0, saved_ = 0, changed_ = 0, lastAttempt_ = 0, sequence_ = 0, writes_ = 0;
  unsigned active_ = 1;
  bool ready_ = false, restored_ = false, pending_ = false, attempted_ = false;
  Error error_ = Error::None;
};
}
