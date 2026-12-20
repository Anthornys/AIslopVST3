#pragma once

#include <cmath>
#include <algorithm>
#include "BiquadFilter.h"

namespace leviathan::dsp {

enum class AmpChannel {
    Clean = 0,
    Crunch = 1,
    Lead = 2 // 5150-style tight high-gain Gojira rhythm/lead
};

// 3-channel high-gain tube amp model with 4x internal oversampling for alias-free saturation.
class TubeAmpModel {
public:
    void prepare(double sampleRate) noexcept {
        sampleRate_ = std::max(8000.0, sampleRate);
        const double osRate = sampleRate_ * 4.0;

        inputTightHpf_.setSampleRate(sampleRate_);
        stage1Hpf_.setSampleRate(osRate);
        stage2Hpf_.setSampleRate(osRate);
        stage3Lpf_.setSampleRate(osRate);
        aaFilter1_.setSampleRate(osRate);
        aaFilter2_.setSampleRate(osRate);

        bassFilter_.setSampleRate(sampleRate_);
        midFilter_.setSampleRate(sampleRate_);
        trebleFilter_.setSampleRate(sampleRate_);
        presenceFilter_.setSampleRate(sampleRate_);
        depthFilter_.setSampleRate(sampleRate_);

        inputTightHpf_.configure(FilterType::HighPass, 85.0, 0.707);
        stage1Hpf_.configure(FilterType::HighPass, 140.0, 0.707);
        stage2Hpf_.configure(FilterType::HighPass, 180.0, 0.707);
        stage3Lpf_.configure(FilterType::LowPass, 6200.0, 0.65);

        // Cascaded 4th-order style anti-aliasing low-pass before decimation
        const double aaCutoff = std::min(19000.0, sampleRate_ * 0.42);
        aaFilter1_.configure(FilterType::LowPass, aaCutoff, 0.54);
        aaFilter2_.configure(FilterType::LowPass, aaCutoff, 1.30);

        updateToneStack(true);
        reset();
    }

    void reset() noexcept {
        inputTightHpf_.reset();
        stage1Hpf_.reset();
        stage2Hpf_.reset();
        stage3Lpf_.reset();
        aaFilter1_.reset();
        aaFilter2_.reset();
        bassFilter_.reset();
        midFilter_.reset();
        trebleFilter_.reset();
        presenceFilter_.reset();
        depthFilter_.reset();
        dcPrevX_ = 0.0f;
        dcPrevY_ = 0.0f;
        prevSample_ = 0.0f;
    }

    void setParameters(AmpChannel channel, float gain, float bass, float mid,
                       float treble, float presence, float depth, float master) noexcept {
        channel_ = channel;
        gain_ = std::clamp(gain, 0.0f, 1.0f);
        bass_ = std::clamp(bass, 0.0f, 1.0f);
        mid_ = std::clamp(mid, 0.0f, 1.0f);
        treble_ = std::clamp(treble, 0.0f, 1.0f);
        presence_ = std::clamp(presence, 0.0f, 1.0f);
        depth_ = std::clamp(depth, 0.0f, 1.0f);
        master_ = std::clamp(master, 0.0f, 1.0f);
        updateToneStack(false);
    }

    inline float process(float x) noexcept {
        float s = inputTightHpf_.process(x);

        // 4x linear-interpolated oversampling into cascaded tube stages
        float osOut = 0.0f;
        for (int i = 0; i < 4; ++i) {
            const float t = static_cast<float>(i + 1) * 0.25f;
            const float up = prevSample_ + (s - prevSample_) * t;
            float amp = processTubeStages(up);
            amp = aaFilter1_.process(amp);
            amp = aaFilter2_.process(amp);
            osOut = amp;
        }
        prevSample_ = s;

        // Subtle DC blocker after asymmetric waveshaping
        const float dcOut = osOut - dcPrevX_ + 0.995f * dcPrevY_;
        dcPrevX_ = osOut;
        dcPrevY_ = flushDenormal(dcOut);

        // Tone stack & power-amp presence/depth voicing
        float voiced = dcOut;
        voiced = bassFilter_.process(voiced);
        voiced = midFilter_.process(voiced);
        voiced = trebleFilter_.process(voiced);
        voiced = depthFilter_.process(voiced);
        voiced = presenceFilter_.process(voiced);

        // Power-amp transformer saturation + master volume
        const float masterGain = 0.15f + master_ * 1.9f;
        return std::tanh(voiced * masterGain * 0.85f) * 0.95f;
    }

private:
    static inline float asymShape(float v) noexcept {
        if (v >= 0.0f) {
            return std::tanh(v);
        }
        return v / (1.0f + std::abs(v) * 0.85f);
    }

    inline float tubeStage(float x, float bias, float drive) const noexcept {
        // Subtracting asymShape(bias) guarantees exact 0.0 output at x == 0.0 (zero DC offset).
        return asymShape(x * drive + bias) - asymShape(bias);
    }

    inline float processTubeStages(float x) noexcept {
        switch (channel_) {
            case AmpChannel::Clean: {
                const float d1 = 1.1f + gain_ * 3.0f;
                float s = tubeStage(x, 0.04f, d1);
                return s * 0.65f;
            }
            case AmpChannel::Crunch: {
                const float d1 = 2.0f + gain_ * 7.5f;
                float s = tubeStage(x, 0.12f, d1);
                s = stage1Hpf_.process(s);
                s = tubeStage(s, -0.08f, 1.8f + gain_ * 2.5f);
                s = stage3Lpf_.process(s);
                return s * 0.72f;
            }
            case AmpChannel::Lead:
            default: {
                // High-gain 5150-style cascade: tight input, 3 gain stages with interstage HPF
                const float d1 = 3.2f + gain_ * 12.0f;
                float s = tubeStage(x, 0.14f, d1);
                s = stage1Hpf_.process(s);
                s = tubeStage(s, -0.10f, 3.4f + gain_ * 4.0f);
                s = stage2Hpf_.process(s);
                s = tubeStage(s, 0.09f, 2.2f);
                s = stage3Lpf_.process(s);
                return std::tanh(s * 1.4f) * 0.78f;
            }
        }
    }

    void updateToneStack(bool force) noexcept {
        if (!force &&
            std::abs(bass_ - lastBass_) < 0.002f &&
            std::abs(mid_ - lastMid_) < 0.002f &&
            std::abs(treble_ - lastTreble_) < 0.002f &&
            std::abs(presence_ - lastPresence_) < 0.002f &&
            std::abs(depth_ - lastDepth_) < 0.002f) {
            return;
        }

        lastBass_ = bass_;
        lastMid_ = mid_;
        lastTreble_ = treble_;
        lastPresence_ = presence_;
        lastDepth_ = depth_;

        bassFilter_.configure(FilterType::LowShelf, 130.0, 0.707, (bass_ - 0.5f) * 14.0);
        midFilter_.configure(FilterType::Peaking, 680.0, 0.85, (mid_ - 0.5f) * 14.0);
        trebleFilter_.configure(FilterType::HighShelf, 2600.0, 0.707, (treble_ - 0.5f) * 14.0);
        depthFilter_.configure(FilterType::Peaking, 95.0, 1.1, (depth_ - 0.5f) * 12.0);
        presenceFilter_.configure(FilterType::Peaking, 3800.0, 1.0, (presence_ - 0.5f) * 12.0);
    }

    double sampleRate_ = 48000.0;
    AmpChannel channel_ = AmpChannel::Lead;
    float gain_ = 0.68f, bass_ = 0.55f, mid_ = 0.48f, treble_ = 0.62f;
    float presence_ = 0.60f, depth_ = 0.58f, master_ = 0.65f;
    float lastBass_ = -1.0f, lastMid_ = -1.0f, lastTreble_ = -1.0f;
    float lastPresence_ = -1.0f, lastDepth_ = -1.0f;

    float prevSample_ = 0.0f;
    float dcPrevX_ = 0.0f, dcPrevY_ = 0.0f;

    BiquadFilter inputTightHpf_;
    BiquadFilter stage1Hpf_;
    BiquadFilter stage2Hpf_;
    BiquadFilter stage3Lpf_;
    BiquadFilter aaFilter1_;
    BiquadFilter aaFilter2_;

    BiquadFilter bassFilter_;
    BiquadFilter midFilter_;
    BiquadFilter trebleFilter_;
    BiquadFilter presenceFilter_;
    BiquadFilter depthFilter_;
};

} // namespace leviathan::dsp
