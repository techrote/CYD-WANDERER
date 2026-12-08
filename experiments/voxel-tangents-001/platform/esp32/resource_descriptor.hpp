#pragma once
#include <cstdint>

namespace tangents::board {
constexpr unsigned WorkerStackBytes = 4096;
constexpr unsigned TouchQueueCapacity = 32;
}

// Retained in the linked ELF and decoded by tools/elf_resources.py. Values are
// calculated by the target compiler, not inferred from native sizeof().
struct TangentResourceDescriptor {
  uint32_t magic;
  uint32_t version;
  uint32_t mode;
  uint32_t engine_bytes;
  uint32_t mode_storage_bytes;
  uint32_t dma_strip_bytes;
  uint32_t dma_strip_count;
  uint32_t worker_stack_bytes;
  uint32_t loop_stack_bytes;
  uint32_t touch_queue_bytes;
};
extern "C" const TangentResourceDescriptor tangent_resource_descriptor;
