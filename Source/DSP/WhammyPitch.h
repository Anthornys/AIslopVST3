#pragma once

#include <cmath>
#include <vector>
#include <algorithm>
#include "BiquadFilter.h"

namespace leviathan::dsp {

// Gojira-inspired dual-grain Pitch / Whammy ("WOW") pedal.
// Supports smooth pitch shifts from -24 to +24 semitones with wet/dry mix.
class WhammyPitch {
public:
    void prepare(double sampleRate) noexcept {
        sampleRate_ = std::max(8000.0, sampleRate);
        const int maxSamples = static_cast<int>(sampleRate_ * 0.12); // 120 ms buffer
        buffer_.assign(static_cast<size_t>(maxSamples), 0.0f);
        bufSize_ = maxSamples;
        windowSamples_ = static_cast<float>(sampleRate_ * 0.045); // 45 ms grain window
        reset();
    }

    void reset() noexcept {
        std::fill(buffer_.begin(), buffer_.end(), 0.0f);
        writePos_ = 0;
        phase_ = 0.0f;
    }

    void setParameters(float semitones, float mix, bool enabled) noexcept {
        semitones_ = std::clamp(semitones, -24.0f, 24.0f);
        mix_ = std::clamp(mix, 0.0f, 1.0f);
        enabled_ = enabled;
        pitchRatio_ = std::pow(2.0f, semitones_ / 12.0f);
    }

    inline float process(float x) noexcept {
        if (!enabled_ || bufSize_ <= 4) return x;
        if (std::abs(semitones_) < 0.05f || mix_ <= 0.001f) return x;

        buffer_[static_cast<size_t>(writePos_)] = x;

        // Read rate difference relative to write head
        const float delta = (1.0f - pitchRatio_) / windowSamples_;
        phase_ += delta;
        if (phase_ >= 1.0f) phase_ -= 1.0f;
        if (phase_ < 0.0f)  phase_ += 1.0f;

        float phase2 = phase_ + 0.5f;
        if (phase2 >= 1.0f) phase2 -= 1.0f;

        // Dual Hann windows offset by 180 degrees for smooth crossfade
        const float w1 = 0.5f * (1.0f - std::cos(2.0f * static_cast<float>(kPi) * phase_));
        const float w2 = 0.5f * (1.0f - std::cos(2.0f * static_cast<float>(kPi) * phase2));

        const float d1 = phase_ * windowSamples_ + 2.0f;
        const float d2 = phase2 * windowSamples_ + 2.0f;

        const float wet = readLinear(d1) * w1 + readLinear(d2) * w2;

        writePos_ = (writePos_ + 1) % bufSize_;
        return x * (1.0f - mix_) + wet * mix_;
    }

private:
    inline float readLinear(float delaySamples) const noexcept {
        float readPos = static_cast<float>(writePos_) - delaySamples;
        while (readPos < 0.0f) readPos += static_cast<float>(bufSize_);
        while (readPos >= static_cast<float>(bufSize_)) readPos -= static_cast<float>(bufSize_);

        const int i0 = static_cast<int>(readPos);
        const int i1 = (i0 + 1) % bufSize_;
        const float frac = readPos - static_cast<float>(i0);
        return buffer_[static_cast<size_t>(i0)] * (1.0f - frac)
             + buffer_[static_cast<size_t>(i1)] * frac;
    }

    double sampleRate_ = 48000.0;
    std::vector<float> buffer_;
    int bufSize_ = 0;
    int writePos_ = 0;
    float windowSamples_ = 2048.0f;
    float phase_ = 0.0f;
    float semitones_ = 0.0f;
    float pitchRatio_ = 1.0f;
    float mix_ = 0.0f;
    bool enabled_ = false;
};

} // namespace leviathan::dsp
