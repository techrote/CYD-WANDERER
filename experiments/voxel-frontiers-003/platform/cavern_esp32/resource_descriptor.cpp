#include "../esp32/resource_descriptor.hpp"
#include "../esp32/board.hpp"
#include "../../cavern/session.hpp"
#if defined(ARDUINO_ARCH_ESP32)
#include <sdkconfig.h>
#else
#define CONFIG_ARDUINO_LOOP_STACK_SIZE 8192
#endif
extern "C" const TangentResourceDescriptor tangent_resource_descriptor = {
  0x54474e31u, 1, 3, sizeof(tangents::cavern::Session),
  sizeof(tangents::cavern::Cavern), 320u * 8u * sizeof(uint16_t), 2,
  tangents::board::WorkerStackBytes, CONFIG_ARDUINO_LOOP_STACK_SIZE,
  tangents::board::TouchQueueCapacity * sizeof(tangents::board::TouchSample)
};
