#include "session.hpp"
#include <cstdint>
// Descriptor only, compiled by the pinned actual Xtensa toolchain. This does not
// instantiate a firmware game or claim device frame rate / runtime heap margin.
extern "C" const uint32_t cyd_cavern_research_sizes[6] = {
    sizeof(tangents::cavern::Cavern), sizeof(tangents::cavern::Session),
    tangents::cavern::Cavern::WorldBytes, tangents::cavern::Cavern::ImageBytes,
    tangents::cavern::Cavern::SaveBytes, 0x003ca7e0u
};
