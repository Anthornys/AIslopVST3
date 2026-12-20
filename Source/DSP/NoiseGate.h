#pragma once

#include <cmath>
#include <algorithm>
#include "BiquadFilter.h"

namespace leviathan::dsp {

// Fast, tight noise gate with hysteresis for high-gain metal palm mutes.
class NoiseGate {
public:
    void prepare(double sampleRate) noexcept {
        sampleRate_ = std::max(8000.0, sampleRate);
        updateCoeffs();
        reset();
    }

    void reset() noexcept {
        envelope_ = 0.0f;
        gain_ = 0.0f;
        gateOpen_ = false;
    }

    void setParameters(float thresholdDb, bool enabled) noexcept {
        thresholdDb_ = std::clamp(thresholdDb, -90.0f, -10.0f);
        enabled_ = enabled;
        openThresh_ = std::pow(10.0f, thresholdDb_ / 20.0f);
        closeThresh_ = std::pow(10.0f, (thresholdDb_ - 4.0f) / 20.0f); // 4 dB hysteresis
    }

    inline float process(float x) noexcept {
        if (!enabled_) return x;

        const float absX = std::abs(x);
        const float envCoeff = (absX > envelope_) ? envAttack_ : envRelease_;
        envelope_ = flushDenormal(envCoeff * envelope_ + (1.0f - envCoeff) * absX);

        if (!gateOpen_ && envelope_ >= openThresh_) {
            gateOpen_ = true;
        } else if (gateOpen_ && envelope_ <= closeThresh_) {
            gateOpen_ = false;
        }

        const float targetGain = gateOpen_ ? 1.0f : 0.0f;
        const float gCoeff = gateOpen_ ? gainAttack_ : gainRelease_;
        gain_ = flushDenormal(gCoeff * gain_ + (1.0f - gCoeff) * targetGain);

        return x * gain_;
    }

private:
    void updateCoeffs() noexcept {
        envAttack_ = static_cast<float>(std::exp(-1.0 / (0.0005 * sampleRate_)));  // 0.5 ms
        envRelease_ = static_cast<float>(std::exp(-1.0 / (0.035 * sampleRate_)));  // 35 ms
        gainAttack_ = static_cast<float>(std::exp(-1.0 / (0.0008 * sampleRate_))); // 0.8 ms
        gainRelease_ = static_cast<float>(std::exp(-1.0 / (0.045 * sampleRate_))); // 45 ms
    }

    double sampleRate_ = 48000.0;
    float thresholdDb_ = -52.0f;
    float openThresh_ = 0.0025f;
    float closeThresh_ = 0.0016f;
    float envelope_ = 0.0f;
    float gain_ = 0.0f;
    float envAttack_ = 0.9f, envRelease_ = 0.999f;
    float gainAttack_ = 0.9f, gainRelease_ = 0.999f;
    bool gateOpen_ = false;
    bool enabled_ = true;
};

} // namespace leviathan::dsp
