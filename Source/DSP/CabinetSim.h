#pragma once

#include <cmath>
#include <algorithm>
#include "BiquadFilter.h"

namespace leviathan::dsp {

// Built-in 4x12 Celestion V30-inspired cabinet & dual-mic voicing simulator.
// Provides selectable Mic 1/2 balance, low/high cuts, and room feel without requiring external IR files.
// Can be bypassed when loading custom IRs in a DAW convolution loader.
class CabinetSim {
public:
    void prepare(double sampleRate) noexcept {
        sampleRate_ = std::max(8000.0, sampleRate);
        hpf_.setSampleRate(sampleRate_);
        lpf_.setSampleRate(sampleRate_);
        cabLowRes_.setSampleRate(sampleRate_);
        cabFizzDip_.setSampleRate(sampleRate_);
        v30UpperMid_.setSampleRate(sampleRate_);
        v30Scoop_.setSampleRate(sampleRate_);
        offAxisDip_.setSampleRate(sampleRate_);

        // Core 4x12 V30 + SM57 style voicing curve
        cabLowRes_.configure(FilterType::Peaking, 112.0, 2.2, 4.5);
        v30Scoop_.configure(FilterType::Peaking, 360.0, 1.3, -4.2);
        v30UpperMid_.configure(FilterType::Peaking, 2150.0, 1.6, 5.2);
        cabFizzDip_.configure(FilterType::Peaking, 4400.0, 2.8, -5.0);
        offAxisDip_.configure(FilterType::Peaking, 3100.0, 2.0, -3.5);

        updateCuts();
        reset();
    }

    void reset() noexcept {
        hpf_.reset();
        lpf_.reset();
        cabLowRes_.reset();
        cabFizzDip_.reset();
        v30UpperMid_.reset();
        v30Scoop_.reset();
        offAxisDip_.reset();
    }

    void setParameters(float lowCutHz, float highCutHz, float micBlend, bool enabled) noexcept {
        enabled_ = enabled;
        micBlend_ = std::clamp(micBlend, 0.0f, 1.0f); // 0 = SM57 bite, 1 = Ribbon dark/fat
        const float newLow = std::clamp(lowCutHz, 40.0f, 200.0f);
        const float newHigh = std::clamp(highCutHz, 3500.0f, 14000.0f);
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

        // Parallel blend between tight SM57 mid bite and darker ribbon/off-axis contour
        const float sm57 = v30UpperMid_.process(s);
        const float ribbon = offAxisDip_.process(s);
        s = sm57 * (1.0f - micBlend_) + ribbon * micBlend_;

        s = cabFizzDip_.process(s);
        s = lpf_.process(s);
        return s * 0.85f;
    }

private:
    void updateCuts() noexcept {
        hpf_.configure(FilterType::HighPass, lowCutHz_, 0.707);
        lpf_.configure(FilterType::LowPass, highCutHz_, 0.85);
    }

    double sampleRate_ = 48000.0;
    float lowCutHz_ = 80.0f;
    float highCutHz_ = 8200.0f;
    float micBlend_ = 0.25f;
    bool enabled_ = true;

    BiquadFilter hpf_;
    BiquadFilter lpf_;
    BiquadFilter cabLowRes_;
    BiquadFilter cabFizzDip_;
    BiquadFilter v30UpperMid_;
    BiquadFilter v30Scoop_;
    BiquadFilter offAxisDip_;
};

} // namespace leviathan::dsp
