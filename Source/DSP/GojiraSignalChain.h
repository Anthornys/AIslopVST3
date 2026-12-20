#pragma once

#include <array>
#include <cmath>
#include <algorithm>
#include "NoiseGate.h"
#include "WhammyPitch.h"
#include "OverdrivePedal.h"
#include "TubeAmpModel.h"
#include "CabinetSim.h"
#include "GraphicEQ.h"
#include "PostFX.h"

namespace leviathan::dsp {

struct ChainParameters {
    float inputGainDb = 0.0f;
    float outputGainDb = 0.0f;

    bool gateEnabled = true;
    float gateThreshDb = -52.0f;

    bool pitchEnabled = false;
    float pitchSemitones = 0.0f;
    float pitchMix = 0.5f;

    bool odEnabled = true;
    float odDrive = 0.15f;
    float odTone = 0.68f;
    float odLevel = 0.72f;

    int ampChannel = 2; // 0=Clean, 1=Crunch, 2=Lead
    float ampGain = 0.68f;
    float ampBass = 0.52f;
    float ampMid = 0.48f;
    float ampTreble = 0.64f;
    float ampPresence = 0.62f;
    float ampDepth = 0.58f;
    float ampMaster = 0.65f;

    bool cabEnabled = true;
    float cabLowCutHz = 80.0f;
    float cabHighCutHz = 8200.0f;
    float cabMicBlend = 0.22f;

    bool eqEnabled = true;
    std::array<float, GraphicEQ::kNumBands> eqBands = {0.0f, 0.0f, -1.5f, -0.5f, 1.0f, 1.5f, 1.0f, 0.0f, -1.0f};

    bool chorusEnabled = false;
    float chorusMix = 0.3f;
    float chorusRate = 1.1f;

    bool delayEnabled = false;
    float delayTimeMs = 380.0f;
    float delayFeedback = 0.36f;
    float delayMix = 0.20f;

    bool reverbEnabled = false;
    float reverbDecay = 0.55f;
    float reverbMix = 0.18f;
};

// Complete JUCE-independent signal chain for unit testing and DAW audio processing.
class GojiraSignalChain {
public:
    void prepare(double sampleRate) noexcept {
        gate_.prepare(sampleRate);
        pitch_.prepare(sampleRate);
        od_.prepare(sampleRate);
        amp_.prepare(sampleRate);
        cab_.prepare(sampleRate);
        eq_.prepare(sampleRate);
        fx_.prepare(sampleRate);
        reset();
    }

    void reset() noexcept {
        gate_.reset();
        pitch_.reset();
        od_.reset();
        amp_.reset();
        cab_.reset();
        eq_.reset();
        fx_.reset();
    }

    void applyParameters(const ChainParameters& p) noexcept {
        inGainLin_ = std::pow(10.0f, std::clamp(p.inputGainDb, -24.0f, 24.0f) / 20.0f);
        outGainLin_ = std::pow(10.0f, std::clamp(p.outputGainDb, -24.0f, 24.0f) / 20.0f);

        gate_.setParameters(p.gateThreshDb, p.gateEnabled);
        pitch_.setParameters(p.pitchSemitones, p.pitchMix, p.pitchEnabled);
        od_.setParameters(p.odDrive, p.odTone, p.odLevel, p.odEnabled);

        const auto ch = static_cast<AmpChannel>(std::clamp(p.ampChannel, 0, 2));
        amp_.setParameters(ch, p.ampGain, p.ampBass, p.ampMid, p.ampTreble,
                           p.ampPresence, p.ampDepth, p.ampMaster);

        cab_.setParameters(p.cabLowCutHz, p.cabHighCutHz, p.cabMicBlend, p.cabEnabled);

        eq_.setEnabled(p.eqEnabled);
        for (size_t i = 0; i < GraphicEQ::kNumBands; ++i) {
            eq_.setBandGainDb(i, p.eqBands[i]);
        }

        fx_.setChorus(p.chorusMix, p.chorusRate, p.chorusEnabled);
        fx_.setDelay(p.delayTimeMs, p.delayFeedback, p.delayMix, p.delayEnabled);
        fx_.setReverb(p.reverbDecay, p.reverbMix, p.reverbEnabled);
    }

    inline void processStereoSample(float& left, float& right) noexcept {
        // Mono sum guitar DI input into mono amp/cab rig, then expand to stereo post-FX
        float mono = 0.5f * (left + right) * inGainLin_;
        mono = gate_.process(mono);
        mono = pitch_.process(mono);
        mono = od_.process(mono);
        mono = amp_.process(mono);
        mono = cab_.process(mono);
        mono = eq_.process(mono);

        float outL = mono;
        float outR = mono;
        fx_.processStereo(outL, outR);

        // Gentle safety limiter to protect monitors/ears
        left = std::tanh(outL * outGainLin_);
        right = std::tanh(outR * outGainLin_);
    }

private:
    float inGainLin_ = 1.0f;
    float outGainLin_ = 1.0f;

    NoiseGate gate_;
    WhammyPitch pitch_;
    OverdrivePedal od_;
    TubeAmpModel amp_;
    CabinetSim cab_;
    GraphicEQ eq_;
    StereoPostFX fx_;
};

} // namespace leviathan::dsp
