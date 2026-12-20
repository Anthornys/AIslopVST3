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

// 3-channel high-gain tube amp model with 4x internal oversampling.
// Tuned for punchy, articulate metal palm-mutes without harsh digital fizz.
class TubeAmpModel {
public:
    void prepare(double sampleRate) noexcept {
        sampleRate_ = std::max(8000.0, sampleRate);
        const double osRate = sampleRate_ * 4.0;

        inputTightHpf_.setSampleRate(sampleRate_);
        stage1Hpf_.setSampleRate(osRate);
        stage2Hpf_.setSampleRate(osRate);
        stage1Lpf_.setSampleRate(osRate);
        stage3Lpf_.setSampleRate(osRate);
        aaFilter1_.setSampleRate(osRate);
        aaFilter2_.setSampleRate(osRate);

        bassFilter_.setSampleRate(sampleRate_);
        midFilter_.setSampleRate(sampleRate_);
        trebleFilter_.setSampleRate(sampleRate_);
        presenceFilter_.setSampleRate(sampleRate_);
        depthFilter_.setSampleRate(sampleRate_);

        // Tighten sub-mud before distortion
        inputTightHpf_.configure(FilterType::HighPass, 95.0, 0.707);
        stage1Hpf_.configure(FilterType::HighPass, 145.0, 0.707);
        stage2Hpf_.configure(FilterType::HighPass, 190.0, 0.707);

        // Interstage high-cut removes ultrasonic grit & ice-pick fizz before next gain stage
        stage1Lpf_.configure(FilterType::LowPass, 5600.0, 0.65);
        stage3Lpf_.configure(FilterType::LowPass, 4800.0, 0.707);

        // Steep 4th-order anti-aliasing filter before 4x decimation
        const double aaCutoff = std::min(16000.0, sampleRate_ * 0.36);
        aaFilter1_.configure(FilterType::LowPass, aaCutoff, 0.54);
        aaFilter2_.configure(FilterType::LowPass, aaCutoff, 1.30);

        updateToneStack(true);
        reset();
    }

    void reset() noexcept {
        inputTightHpf_.reset();
        stage1Hpf_.reset();
        stage2Hpf_.reset();
        stage1Lpf_.reset();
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

        // 4x oversampling into cascaded warm triode stages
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

        // Warm power-amp compression + headroom-safe master
        const float masterGain = 0.12f + master_ * 1.25f;
        return std::tanh(voiced * masterGain * 0.72f) * 0.92f;
    }

private:
    static inline float asymShape(float v) noexcept {
        if (v >= 0.0f) {
            return std::tanh(v);
        }
        return std::tanh(v * 0.90f) * 1.02f;
    }

    inline float tubeStage(float x, float bias, float drive) const noexcept {
        // Zero-centered at x == 0.0 (no DC offset or gate pop)
        return asymShape(x * drive + bias) - asymShape(bias);
    }

    inline float processTubeStages(float x) noexcept {
        switch (channel_) {
            case AmpChannel::Clean: {
                const float d1 = 0.9f + gain_ * 2.2f;
                return tubeStage(x, 0.03f, d1) * 0.65f;
            }
            case AmpChannel::Crunch: {
                const float d1 = 1.6f + gain_ * 4.8f;
                float s = tubeStage(x, 0.08f, d1);
                s = stage1Hpf_.process(s);
                s = stage1Lpf_.process(s);
                s = tubeStage(s, -0.06f, 1.5f + gain_ * 1.8f);
                s = stage3Lpf_.process(s);
                return s * 0.68f;
            }
            case AmpChannel::Lead:
            default: {
                // Balanced 5150-style cascade: tight articulation without square-wave fuzz
                const float d1 = 2.0f + gain_ * 6.5f;
                float s = tubeStage(x, 0.10f, d1);
                s = stage1Hpf_.process(s);
                s = stage1Lpf_.process(s);
                s = tubeStage(s, -0.08f, 2.1f + gain_ * 2.2f);
                s = stage2Hpf_.process(s);
                s = tubeStage(s, 0.06f, 1.45f);
                s = stage3Lpf_.process(s);
                return std::tanh(s * 1.15f) * 0.72f;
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

        bassFilter_.configure(FilterType::LowShelf, 130.0, 0.707, (bass_ - 0.5f) * 12.0);
        midFilter_.configure(FilterType::Peaking, 680.0, 0.85, (mid_ - 0.5f) * 12.0);
        trebleFilter_.configure(FilterType::HighShelf, 2200.0, 0.707, (treble_ - 0.5f) * 11.0);
        depthFilter_.configure(FilterType::Peaking, 95.0, 1.1, (depth_ - 0.5f) * 10.0);
        presenceFilter_.configure(FilterType::Peaking, 3200.0, 0.9, (presence_ - 0.5f) * 9.0);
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
    BiquadFilter stage1Lpf_;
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
