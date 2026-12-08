#include "resource_descriptor.hpp"
#include "board.hpp"
#include "../../common/engine.hpp"
#if defined(ARDUINO_ARCH_ESP32)
#include <sdkconfig.h>
#else
// The host peripheral-double witness uses the pinned framework's value.
#define CONFIG_ARDUINO_LOOP_STACK_SIZE 8192
#endif
static_assert(TANGENT_ONLY >= 0, "Firmware contains one mode per image");
extern "C" const TangentResourceDescriptor tangent_resource_descriptor = {
  0x54474e31u, 1, unsigned(TANGENT_ONLY), sizeof(tangents::Engine),
  tangents::Engine::storageBytes(), 320u * 8u * sizeof(uint16_t), 2,
  tangents::board::WorkerStackBytes, CONFIG_ARDUINO_LOOP_STACK_SIZE,
  tangents::board::TouchQueueCapacity * sizeof(tangents::board::TouchSample)
};
