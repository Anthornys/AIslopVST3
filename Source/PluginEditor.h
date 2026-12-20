#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <memory>
#include "PluginProcessor.h"

class LeviathanLookAndFeel : public juce::LookAndFeel_V4 {
public:
    LeviathanLookAndFeel();
    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider&) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&,
                          bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override;
};

class LeviathanXAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer {
public:
    explicit LeviathanXAudioProcessorEditor(LeviathanXAudioProcessor&);
    ~LeviathanXAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    enum class Tab { Pedals, Amp, Cab, Eq, Fx };

    struct KnobItem {
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::Label> label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    };

    struct ToggleItem {
        std::unique_ptr<juce::ToggleButton> button;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attach;
    };

    void timerCallback() override;
    void selectTab(Tab tab);
    void setupKnob(KnobItem& item, const juce::String& paramId, const juce::String& text,
                   const juce::String& suffix = "", bool verticalBar = false);
    void setupToggle(ToggleItem& item, const juce::String& paramId, const juce::String& text);

    LeviathanXAudioProcessor& processor_;
    LeviathanLookAndFeel lnf_;
    Tab activeTab_ = Tab::Amp;

    // Header
    juce::ComboBox presetBox_;
    juce::TextButton tabButtons_[5];
    juce::ComboBox ampChannelBox_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> ampChAttach_;

    KnobItem inGain_, outGain_;

    // Pedals
    ToggleItem gateOn_, pitchOn_, odOn_;
    KnobItem gateThresh_, pitchSemi_, pitchMix_, odDrive_, odTone_, odLevel_;

    // Amp
    KnobItem ampGain_, ampBass_, ampMid_, ampTreble_, ampPresence_, ampDepth_, ampMaster_;

    // Cab
    ToggleItem cabOn_;
    KnobItem cabLowCut_, cabHighCut_, cabMic_;

    // EQ
    ToggleItem eqOn_;
    std::array<KnobItem, 9> eqBands_;

    // FX
    ToggleItem chorusOn_, delayOn_, reverbOn_;
    KnobItem chorusMix_, chorusRate_, delayTime_, delayFb_, delayMix_, reverbDecay_, reverbMix_;

    float meterIn_ = 0.0f;
    float meterOut_ = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LeviathanXAudioProcessorEditor)
};
