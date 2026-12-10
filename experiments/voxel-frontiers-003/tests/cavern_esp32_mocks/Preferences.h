#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
namespace cavern_nvs_review {
struct Slot { std::array<uint8_t, 128> data{}; size_t length = 0; };
inline std::map<std::string, Slot> slots;
inline bool openResult = true, shortWrite = false, corruptWrite = false;
inline unsigned opens = 0, closes = 0, reads = 0, writes = 0;
inline std::string lastNamespace, lastKey;
inline void reset() {
  slots.clear(); openResult = true; shortWrite = corruptWrite = false;
  opens = closes = reads = writes = 0; lastNamespace.clear(); lastKey.clear();
}
}
class Preferences {
  std::string namespace_;
 public:
  bool begin(const char* name, bool) {
    ++cavern_nvs_review::opens; namespace_ = name;
    cavern_nvs_review::lastNamespace = name; return cavern_nvs_review::openResult;
  }
  void end() { ++cavern_nvs_review::closes; }
  size_t getBytesLength(const char* key) { return cavern_nvs_review::slots[namespace_ + "/" + key].length; }
  size_t getBytes(const char* key, void* out, size_t maximum) {
    ++cavern_nvs_review::reads; const auto& slot = cavern_nvs_review::slots[namespace_ + "/" + key];
    const size_t count = slot.length < maximum ? slot.length : maximum;
    std::memcpy(out, slot.data.data(), count); return count;
  }
  size_t putBytes(const char* key, const void* data, size_t bytes) {
    ++cavern_nvs_review::writes; cavern_nvs_review::lastKey = key;
    auto& slot = cavern_nvs_review::slots[namespace_ + "/" + key];
    slot.length = cavern_nvs_review::shortWrite ? bytes / 2 : bytes;
    if (slot.length > slot.data.size()) return 0;
    std::memcpy(slot.data.data(), data, slot.length);
    if (cavern_nvs_review::corruptWrite) slot.data[0] ^= 0x80;
    return slot.length;
  }
};
