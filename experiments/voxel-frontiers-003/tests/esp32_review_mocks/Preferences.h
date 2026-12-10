#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
namespace nvs_review {
struct Slot{std::array<uint8_t,64> data{};size_t length=0;};
inline std::array<Slot,6> slots{};
inline bool openResult=true,shortWrite=false,corruptWrite=false;
inline unsigned opens=0,closes=0,reads=0,writes=0;
inline std::string lastNamespace,lastKey;
inline void reset(){slots={};openResult=true;shortWrite=corruptWrite=false;opens=closes=reads=writes=0;lastNamespace.clear();lastKey.clear();}
inline unsigned slot(const char* key){return unsigned(key[1]-'0')*2u+unsigned(key[0]=='b');}
}
class Preferences {
 public:
  bool begin(const char* name,bool){++nvs_review::opens;nvs_review::lastNamespace=name;return nvs_review::openResult;}
  void end(){++nvs_review::closes;}
  size_t getBytesLength(const char* key){return nvs_review::slots.at(nvs_review::slot(key)).length;}
  size_t getBytes(const char* key,void* out,size_t maximum){++nvs_review::reads;const auto& slot=nvs_review::slots.at(nvs_review::slot(key));const size_t size=slot.length<maximum?slot.length:maximum;std::memcpy(out,slot.data.data(),size);return size;}
  size_t putBytes(const char* key,const void* data,size_t bytes){++nvs_review::writes;nvs_review::lastKey=key;auto& slot=nvs_review::slots.at(nvs_review::slot(key));slot.length=nvs_review::shortWrite?bytes/2:bytes;std::memcpy(slot.data.data(),data,slot.length);if(nvs_review::corruptWrite)slot.data[0]^=0x80;return slot.length;}
};
