#pragma once

#include <cmath>
#include <algorithm>
#include "BiquadFilter.h"

namespace leviathan::dsp {

// Tight Tube-Screamer inspired overdrive/boost pedal to tighten low end before high-gain amp.
// Gain-staged cleanly to avoid excessive fuzz/fizz when paired with the Lead channel.
class OverdrivePedal {
public:
    void prepare(double sampleRate) noexcept {
        sampleRate_ = std::max(8000.0, sampleRate);
        preHpf_.setSampleRate(sampleRate_);
        midPush_.setSampleRate(sampleRate_);
        toneLpf_.setSampleRate(sampleRate_);
        preHpf_.configure(FilterType::HighPass, 280.0, 0.707);
        midPush_.configure(FilterType::Peaking, 780.0, 0.9, 4.2);
        updateTone();
        reset();
    }

    void reset() noexcept {
        preHpf_.reset();
        midPush_.reset();
        toneLpf_.reset();
    }

    void setParameters(float drive, float tone, float level, bool enabled) noexcept {
        drive_ = std::clamp(drive, 0.0f, 1.0f);
        if (std::abs(tone - tone_) > 0.001f) {
            tone_ = std::clamp(tone, 0.0f, 1.0f);
            updateTone();
        }
        level_ = std::clamp(level, 0.0f, 1.0f);
        enabled_ = enabled;
    }

    inline float process(float x) noexcept {
        if (!enabled_) return x;

        float s = preHpf_.process(x);
        s = midPush_.process(s);

        // Smooth diode soft clipping with lower baseline drive to preserve pick attack
        const float preGain = 1.0f + drive_ * 7.5f;
        const float driven = s * preGain;
        const float clipped = (driven >= 0.0f)
            ? std::tanh(driven * 1.08f)
            : std::tanh(driven * 0.94f) * 0.99f;

        float out = toneLpf_.process(clipped);

        // Balanced output boost (prevents slamming stage 1 into harsh square-wave fizz)
        const float outGain = 0.30f + level_ * 1.45f;
        return out * outGain;
    }

private:
    void updateTone() noexcept {
        const double cutoff = 1100.0 + tone_ * 4200.0;
        toneLpf_.configure(FilterType::LowPass, cutoff, 0.707);
    }

    double sampleRate_ = 48000.0;
    float drive_ = 0.12f;
    float tone_ = 0.65f;
    float level_ = 0.70f;
    bool enabled_ = true;

    BiquadFilter preHpf_;
    BiquadFilter midPush_;
    BiquadFilter toneLpf_;
};

} // namespace leviathan::dsp
