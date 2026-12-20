#pragma once

#include <cmath>
#include <algorithm>
#include "BiquadFilter.h"

namespace leviathan::dsp {

// Tight Tube-Screamer inspired overdrive/boost pedal to tighten low end before high-gain amp.
class OverdrivePedal {
public:
    void prepare(double sampleRate) noexcept {
        sampleRate_ = std::max(8000.0, sampleRate);
        preHpf_.setSampleRate(sampleRate_);
        midPush_.setSampleRate(sampleRate_);
        toneLpf_.setSampleRate(sampleRate_);
        preHpf_.configure(FilterType::HighPass, 260.0, 0.707);
        midPush_.configure(FilterType::Peaking, 780.0, 0.9, 5.5);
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

        // Pre-emphasis tightens mud below 260 Hz and boosts 780 Hz bark
        float s = preHpf_.process(x);
        s = midPush_.process(s);

        // Asymmetric soft diode clipping
        const float preGain = 1.0f + drive_ * 14.0f;
        const float driven = s * preGain;
        float clipped = 0.0f;
        if (driven >= 0.0f) {
            clipped = std::tanh(driven * 1.15f);
        } else {
            clipped = std::tanh(driven * 0.92f) * 0.98f;
        }

        // Tone shaping
        float out = toneLpf_.process(clipped);

        // Level (0.5 = unity boost around +6 dB for hitting amp hard)
        const float outGain = 0.25f + level_ * 2.5f;
        return out * outGain;
    }

private:
    void updateTone() noexcept {
        const double cutoff = 1200.0 + tone_ * 5200.0;
        toneLpf_.configure(FilterType::LowPass, cutoff, 0.707);
    }

    double sampleRate_ = 48000.0;
    float drive_ = 0.15f;
    float tone_ = 0.65f;
    float level_ = 0.72f;
    bool enabled_ = true;

    BiquadFilter preHpf_;
    BiquadFilter midPush_;
    BiquadFilter toneLpf_;
};

} // namespace leviathan::dsp
