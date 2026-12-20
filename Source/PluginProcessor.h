#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <vector>
#include "DSP/GojiraSignalChain.h"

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
    void changeProgramName(int index, const juce::String& newName) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts_; }
    float getInputLevel() const noexcept { return inputLevel_.load(std::memory_order_relaxed); }
    float getOutputLevel() const noexcept { return outputLevel_.load(std::memory_order_relaxed); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static const std::vector<FactoryPreset>& getFactoryPresets();
    void applyPreset(int index, bool notifyHost = true);

private:
    void syncDspParameters();
    float getRawParam(const char* id, float fallback) const noexcept;

    juce::AudioProcessorValueTreeState apvts_;
    leviathan::dsp::GojiraSignalChain signalChain_;
    int currentPreset_ = 0;

    std::atomic<float> inputLevel_{0.0f};
    std::atomic<float> outputLevel_{0.0f};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LeviathanXAudioProcessor)
};
