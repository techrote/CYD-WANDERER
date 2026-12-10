#include "stripe_band.hpp"
#include <cassert>
#include <cstdint>
#include <cstdio>

int main() {
    uint64_t compared = 0;
    // Cover every admitted source focal length, every positive depth up to
    // the production maximum (including non-grid values), and all row offsets.
    // The oracle uses the original closed-form integer division expression.
    for (int focal = 128; focal <= 176; ++focal) {
        for (int depth = 1; depth <= 24576; ++depth) {
            const int divisor = focal * 256;
            tangents::aviator::detail::StripeBand band(depth, divisor);
            for (int row = 0; row < 240; ++row) {
                const bool reference = ((row * depth / divisor) % 5) == 0;
                assert(band.stripe() == reference);
                band.next();
                ++compared;
            }
        }
    }
    std::printf("{\"status\":\"PASS\",\"closed_form_pixel_comparisons\":%llu,"
                "\"focal_range\":[128,176],\"depth_range\":[1,24576],"
                "\"span_rows\":240,\"persistent_bytes_added\":0,\"physical_timing\":false}\n",
                static_cast<unsigned long long>(compared));
}
