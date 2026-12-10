#pragma once

namespace tangents { namespace aviator { namespace detail {
// A bounded raster span starts at offset zero. The renderer admits
// 0 < depth < divisor; each next row therefore crosses at most one band.
// The state is local to one column span, never shared between workers.
class StripeBand {
public:
    StripeBand(int depth, int divisor) : depth_(depth), divisor_(divisor) {}
    bool stripe() const { return band_ == 0; }
    void next() {
        remainder_ += depth_;
        if (remainder_ >= divisor_) {
            remainder_ -= divisor_;
            if (++band_ == 5) band_ = 0;
        }
    }
private:
    const int depth_, divisor_;
    int remainder_ = 0, band_ = 0;
};
}}}
