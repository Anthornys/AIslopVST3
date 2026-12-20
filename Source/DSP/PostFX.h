#pragma once

#include <array>
#include <cmath>
#include <vector>
#include <algorithm>
#include "BiquadFilter.h"

namespace leviathan::dsp {

// Stereo Chorus + Tape/Digital Delay + Lush Ambient Hall Reverb.
class StereoPostFX {
public:
    void prepare(double sampleRate) noexcept {
        sampleRate_ = std::max(8000.0, sampleRate);

        // Chorus buffer (~40 ms)
        const int chorusLen = static_cast<int>(sampleRate_ * 0.05);
        chorusBufL_.assign(static_cast<size_t>(chorusLen), 0.0f);
        chorusBufR_.assign(static_cast<size_t>(chorusLen), 0.0f);
        chorusWrite_ = 0;

        // Delay buffer (up to 1.2s)
        const int delayLen = static_cast<int>(sampleRate_ * 1.25);
        delayBufL_.assign(static_cast<size_t>(delayLen), 0.0f);
        delayBufR_.assign(static_cast<size_t>(delayLen), 0.0f);
        delayWrite_ = 0;
        delayDampL_.setSampleRate(sampleRate_);
        delayDampR_.setSampleRate(sampleRate_);
        delayDampL_.configure(FilterType::LowPass, 3400.0, 0.707);
        delayDampR_.configure(FilterType::LowPass, 3400.0, 0.707);

        // Reverb comb & allpass sizes scaled to sample rate
        const double scale = sampleRate_ / 44100.0;
        const std::array<int, 4> combBase = {1116, 1188, 1277, 1356};
        const std::array<int, 2> apBase = {556, 441};
        for (size_t i = 0; i < 4; ++i) {
            combL_[i].assign(static_cast<size_t>(combBase[i] * scale), 0.0f);
            combR_[i].assign(static_cast<size_t>((combBase[i] + 23) * scale), 0.0f);
            combIdxL_[i] = 0;
            combIdxR_[i] = 0;
        }
        for (size_t i = 0; i < 2; ++i) {
            apL_[i].assign(static_cast<size_t>(apBase[i] * scale), 0.0f);
            apR_[i].assign(static_cast<size_t>((apBase[i] + 23) * scale), 0.0f);
            apIdxL_[i] = 0;
            apIdxR_[i] = 0;
        }

        reset();
    }

    void reset() noexcept {
        std::fill(chorusBufL_.begin(), chorusBufL_.end(), 0.0f);
        std::fill(chorusBufR_.begin(), chorusBufR_.end(), 0.0f);
        std::fill(delayBufL_.begin(), delayBufL_.end(), 0.0f);
        std::fill(delayBufR_.begin(), delayBufR_.end(), 0.0f);
        for (size_t i = 0; i < 4; ++i) {
            std::fill(combL_[i].begin(), combL_[i].end(), 0.0f);
            std::fill(combR_[i].begin(), combR_[i].end(), 0.0f);
            combIdxL_[i] = 0;
            combIdxR_[i] = 0;
        }
        for (size_t i = 0; i < 2; ++i) {
            std::fill(apL_[i].begin(), apL_[i].end(), 0.0f);
            std::fill(apR_[i].begin(), apR_[i].end(), 0.0f);
            apIdxL_[i] = 0;
            apIdxR_[i] = 0;
        }
        delayDampL_.reset();
        delayDampR_.reset();
        chorusWrite_ = 0;
        delayWrite_ = 0;
        lfoPhase_ = 0.0f;
    }

    void setChorus(float mix, float rateHz, bool enabled) noexcept {
        chorusMix_ = std::clamp(mix, 0.0f, 1.0f);
        chorusRateHz_ = std::clamp(rateHz, 0.1f, 5.0f);
        chorusEnabled_ = enabled;
    }

    void setDelay(float timeMs, float feedback, float mix, bool enabled) noexcept {
        delayTimeMs_ = std::clamp(timeMs, 40.0f, 1100.0f);
        delayFeedback_ = std::clamp(feedback, 0.0f, 0.88f);
        delayMix_ = std::clamp(mix, 0.0f, 1.0f);
        delayEnabled_ = enabled;
    }

    void setReverb(float decay, float mix, bool enabled) noexcept {
        reverbDecay_ = std::clamp(decay, 0.1f, 0.92f);
        reverbMix_ = std::clamp(mix, 0.0f, 1.0f);
        reverbEnabled_ = enabled;
    }

    inline void processStereo(float& inL, float& inR) noexcept {
        float l = inL;
        float r = inR;

        // 1. Stereo Chorus
        if (chorusEnabled_ && chorusMix_ > 0.001f && !chorusBufL_.empty()) {
            const float lfoInc = chorusRateHz_ / static_cast<float>(sampleRate_);
            lfoPhase_ += lfoInc;
            if (lfoPhase_ >= 1.0f) lfoPhase_ -= 1.0f;

            const float modL = 0.5f + 0.5f * std::sin(2.0f * static_cast<float>(kPi) * lfoPhase_);
            const float modR = 0.5f + 0.5f * std::sin(2.0f * static_cast<float>(kPi) * (lfoPhase_ + 0.25f));

            const float baseDelay = static_cast<float>(sampleRate_ * 0.012);
            const float depth = static_cast<float>(sampleRate_ * 0.004);

            chorusBufL_[static_cast<size_t>(chorusWrite_)] = l;
            chorusBufR_[static_cast<size_t>(chorusWrite_)] = r;

            const float wetL = readDelayLinear(chorusBufL_, chorusWrite_, baseDelay + depth * modL);
            const float wetR = readDelayLinear(chorusBufR_, chorusWrite_, baseDelay + depth * modR);

            chorusWrite_ = (chorusWrite_ + 1) % static_cast<int>(chorusBufL_.size());
            l = l * (1.0f - chorusMix_ * 0.5f) + wetL * (chorusMix_ * 0.5f);
            r = r * (1.0f - chorusMix_ * 0.5f) + wetR * (chorusMix_ * 0.5f);
        }

        // 2. Stereo Delay (subtle ping-pong offset on R)
        if (delayEnabled_ && delayMix_ > 0.001f && !delayBufL_.empty()) {
            const float maxD = static_cast<float>(delayBufL_.size() - 2);
            const float dL = std::min(maxD, static_cast<float>(sampleRate_ * (delayTimeMs_ / 1000.0f)));
            const float dR = std::min(maxD, dL * 1.015f);

            const float tapL = delayDampL_.process(readDelayLinear(delayBufL_, delayWrite_, dL));
            const float tapR = delayDampR_.process(readDelayLinear(delayBufR_, delayWrite_, dR));

            delayBufL_[static_cast<size_t>(delayWrite_)] = flushDenormal(l + tapR * delayFeedback_);
            delayBufR_[static_cast<size_t>(delayWrite_)] = flushDenormal(r + tapL * delayFeedback_);
            delayWrite_ = (delayWrite_ + 1) % static_cast<int>(delayBufL_.size());

            l += tapL * delayMix_;
            r += tapR * delayMix_;
        }

        // 3. Lush Hall Reverb
        if (reverbEnabled_ && reverbMix_ > 0.001f && !combL_[0].empty()) {
            const float monoIn = (l + r) * 0.5f * 0.25f;
            float sumL = 0.0f;
            float sumR = 0.0f;
            const float fb = 0.55f + reverbDecay_ * 0.36f;

            for (size_t i = 0; i < 4; ++i) {
                sumL += processComb(combL_[i], combIdxL_[i], monoIn, fb);
                sumR += processComb(combR_[i], combIdxR_[i], monoIn, fb);
            }
            for (size_t i = 0; i < 2; ++i) {
                sumL = processAllPass(apL_[i], apIdxL_[i], sumL, 0.5f);
                sumR = processAllPass(apR_[i], apIdxR_[i], sumR, 0.5f);
            }

            l = l * (1.0f - reverbMix_ * 0.35f) + sumL * reverbMix_;
            r = r * (1.0f - reverbMix_ * 0.35f) + sumR * reverbMix_;
        }

        inL = l;
        inR = r;
    }

private:
    static inline float readDelayLinear(const std::vector<float>& buf, int writePos, float delaySamples) noexcept {
        const int sz = static_cast<int>(buf.size());
        float rp = static_cast<float>(writePos) - delaySamples;
        while (rp < 0.0f) rp += static_cast<float>(sz);
        while (rp >= static_cast<float>(sz)) rp -= static_cast<float>(sz);
        const int i0 = static_cast<int>(rp);
        const int i1 = (i0 + 1) % sz;
        const float frac = rp - static_cast<float>(i0);
        return buf[static_cast<size_t>(i0)] * (1.0f - frac) + buf[static_cast<size_t>(i1)] * frac;
    }

    static inline float processComb(std::vector<float>& buf, int& idx, float input, float fb) noexcept {
        const float out = buf[static_cast<size_t>(idx)];
        buf[static_cast<size_t>(idx)] = flushDenormal(input + out * fb);
        idx = (idx + 1) % static_cast<int>(buf.size());
        return out;
    }

    static inline float processAllPass(std::vector<float>& buf, int& idx, float input, float g) noexcept {
        const float bufOut = buf[static_cast<size_t>(idx)];
        const float out = -input + bufOut;
        buf[static_cast<size_t>(idx)] = flushDenormal(input + bufOut * g);
        idx = (idx + 1) % static_cast<int>(buf.size());
        return out;
    }

    double sampleRate_ = 48000.0;

    std::vector<float> chorusBufL_, chorusBufR_;
    int chorusWrite_ = 0;
    float lfoPhase_ = 0.0f;
    float chorusMix_ = 0.0f, chorusRateHz_ = 1.2f;
    bool chorusEnabled_ = false;

    std::vector<float> delayBufL_, delayBufR_;
    int delayWrite_ = 0;
    BiquadFilter delayDampL_, delayDampR_;
    float delayTimeMs_ = 380.0f, delayFeedback_ = 0.38f, delayMix_ = 0.22f;
    bool delayEnabled_ = false;

    std::array<std::vector<float>, 4> combL_, combR_;
    std::array<int, 4> combIdxL_{}, combIdxR_{};
    std::array<std::vector<float>, 2> apL_, apR_;
    std::array<int, 2> apIdxL_{}, apIdxR_{};
    float reverbDecay_ = 0.55f, reverbMix_ = 0.22f;
    bool reverbEnabled_ = true;
};

} // namespace leviathan::dsp
