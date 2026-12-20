#pragma once

#include <cmath>
#include <algorithm>
#include "BiquadFilter.h"

namespace leviathan::dsp {

// Built-in 4x12 Celestion V30-inspired cabinet simulator with steep 4th-order low-pass
// to eliminate harsh high-gain digital fizz and match real mic'd metal cab roll-off.
class CabinetSim {
public:
    void prepare(double sampleRate) noexcept {
        sampleRate_ = std::max(8000.0, sampleRate);
        hpf_.setSampleRate(sampleRate_);
        lpf1_.setSampleRate(sampleRate_);
        lpf2_.setSampleRate(sampleRate_);
        cabLowRes_.setSampleRate(sampleRate_);
        cabFizzDip_.setSampleRate(sampleRate_);
        cabHarshNotch_.setSampleRate(sampleRate_);
        v30UpperMid_.setSampleRate(sampleRate_);
        v30Scoop_.setSampleRate(sampleRate_);
        offAxisDip_.setSampleRate(sampleRate_);

        // Core 4x12 V30 + SM57 style voicing curve with smooth fizz control
        cabLowRes_.configure(FilterType::Peaking, 112.0, 2.0, 4.0);
        v30Scoop_.configure(FilterType::Peaking, 360.0, 1.3, -4.0);
        v30UpperMid_.configure(FilterType::Peaking, 1950.0, 1.4, 3.8);
        cabHarshNotch_.configure(FilterType::Peaking, 3400.0, 3.2, -3.8);
        cabFizzDip_.configure(FilterType::Peaking, 4400.0, 2.2, -6.5);
        offAxisDip_.configure(FilterType::Peaking, 2850.0, 1.8, -3.2);

        updateCuts();
        reset();
    }

    void reset() noexcept {
        hpf_.reset();
        lpf1_.reset();
        lpf2_.reset();
        cabLowRes_.reset();
        cabFizzDip_.reset();
        cabHarshNotch_.reset();
        v30UpperMid_.reset();
        v30Scoop_.reset();
        offAxisDip_.reset();
    }

    void setParameters(float lowCutHz, float highCutHz, float micBlend, bool enabled) noexcept {
        enabled_ = enabled;
        micBlend_ = std::clamp(micBlend, 0.0f, 1.0f);
        const float newLow = std::clamp(lowCutHz, 40.0f, 200.0f);
        const float newHigh = std::clamp(highCutHz, 3200.0f, 12000.0f);
        if (std::abs(newLow - lowCutHz_) > 0.5f || std::abs(newHigh - highCutHz_) > 1.0f) {
            lowCutHz_ = newLow;
            highCutHz_ = newHigh;
            updateCuts();
        }
    }

    inline float process(float x) noexcept {
        if (!enabled_) return x;

        float s = hpf_.process(x);
        s = cabLowRes_.process(s);
        s = v30Scoop_.process(s);

        const float sm57 = v30UpperMid_.process(s);
        const float ribbon = offAxisDip_.process(s);
        s = sm57 * (1.0f - micBlend_) + ribbon * micBlend_;

        s = cabHarshNotch_.process(s);
        s = cabFizzDip_.process(s);
        // Steep 24 dB/oct low-pass emulates physical speaker cone roll-off
        s = lpf1_.process(s);
        s = lpf2_.process(s);
        return s * 0.88f;
    }

private:
    void updateCuts() noexcept {
        hpf_.configure(FilterType::HighPass, lowCutHz_, 0.707);
        // Cap effective high-cut gently at 6.5 kHz for realistic metal cab response
        const double effectiveHigh = std::min(static_cast<double>(highCutHz_), 6500.0);
        lpf1_.configure(FilterType::LowPass, effectiveHigh, 0.54);
        lpf2_.configure(FilterType::LowPass, effectiveHigh, 1.30);
    }

    double sampleRate_ = 48000.0;
    float lowCutHz_ = 85.0f;
    float highCutHz_ = 5800.0f;
    float micBlend_ = 0.25f;
    bool enabled_ = true;

    BiquadFilter hpf_;
    BiquadFilter lpf1_;
    BiquadFilter lpf2_;
    BiquadFilter cabLowRes_;
    BiquadFilter cabFizzDip_;
    BiquadFilter cabHarshNotch_;
    BiquadFilter v30UpperMid_;
    BiquadFilter v30Scoop_;
    BiquadFilter offAxisDip_;
};

} // namespace leviathan::dsp
