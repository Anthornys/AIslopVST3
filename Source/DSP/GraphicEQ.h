#pragma once

#include <array>
#include <cmath>
#include <algorithm>
#include "BiquadFilter.h"

namespace leviathan::dsp {

// 9-band graphic EQ modeled for sculpting modern metal guitars.
class GraphicEQ {
public:
    static constexpr size_t kNumBands = 9;
    static constexpr std::array<double, kNumBands> kFrequencies = {
        63.0, 125.0, 250.0, 500.0, 1000.0, 2000.0, 4000.0, 8000.0, 16000.0
    };

    void prepare(double sampleRate) noexcept {
        sampleRate_ = std::max(8000.0, sampleRate);
        for (size_t i = 0; i < kNumBands; ++i) {
            bands_[i].setSampleRate(sampleRate_);
            lastGains_[i] = 999.0f;
        }
        reset();
    }

    void reset() noexcept {
        for (auto& b : bands_) b.reset();
    }

    void setBandGainDb(size_t index, float gainDb) noexcept {
        if (index >= kNumBands) return;
        const float clamped = std::clamp(gainDb, -12.0f, 12.0f);
        if (std::abs(clamped - lastGains_[index]) > 0.05f) {
            lastGains_[index] = clamped;
            bands_[index].configure(FilterType::Peaking, kFrequencies[index], 1.4, clamped);
        }
    }

    void setEnabled(bool enabled) noexcept { enabled_ = enabled; }

    inline float process(float x) noexcept {
        if (!enabled_) return x;
        float s = x;
        for (auto& b : bands_) {
            s = b.process(s);
        }
        return s;
    }

private:
    double sampleRate_ = 48000.0;
    bool enabled_ = true;
    std::array<BiquadFilter, kNumBands> bands_{};
    std::array<float, kNumBands> lastGains_{};
};

} // namespace leviathan::dsp
