#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <vector>
#include "DSP/GojiraSignalChain.h"
#include "DSP/Tuner.h"

struct FactoryPreset {
    const char* name;
    leviathan::dsp::ChainParameters params;
};

class LeviathanXAudioProcessor : public juce::AudioProcessor {
public:
    LeviathanXAudioProcessor();
    ~LeviathanXAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Leviathan X"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.5; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts_; }
    float getInputLevel() const noexcept { return inputLevel_.load(std::memory_order_relaxed); }
    float getOutputLevel() const noexcept { return outputLevel_.load(std::memory_order_relaxed); }
    float getDetectedFreqHz() const noexcept { return tuner_.getFrequencyHz(); }

    // Custom .wav IR loader API
    bool loadIRFile(const juce::File& file);
    void clearIR();
    bool isIRLoaded() const noexcept { return irLoaded_.load(std::memory_order_relaxed); }
    juce::String getIRName() const;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static const std::vector<FactoryPreset>& getFactoryPresets();
    void applyPreset(int index, bool notifyHost = true);

private:
    void syncDspParameters();
    float getRawParam(const char* id, float fallback) const noexcept;

    juce::AudioProcessorValueTreeState apvts_;
    leviathan::dsp::GojiraSignalChain signalChain_;
    leviathan::dsp::GuitarTuner tuner_;
    juce::dsp::Convolution irLoader_;
    juce::CriticalSection irLock_;
    juce::String irPath_;
    std::atomic<bool> irLoaded_{false};

    int currentPreset_ = 0;

    std::atomic<float> inputLevel_{0.0f};
    std::atomic<float> outputLevel_{0.0f};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LeviathanXAudioProcessor)
};
