#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace {

inline void setBoolParam(juce::AudioProcessorValueTreeState& apvts, const char* id, bool val, bool notifyHost) {
    if (auto* p = apvts.getParameter(id)) {
        const float norm = val ? 1.0f : 0.0f;
        if (notifyHost)
            p->setValueNotifyingHost(norm);
        else
            p->setValue(norm);
    }
}

inline void setFloatParam(juce::AudioProcessorValueTreeState& apvts, const char* id, float val, bool notifyHost) {
    if (auto* p = apvts.getParameter(id)) {
        const float norm = juce::jlimit(0.0f, 1.0f, p->convertTo0to1(val));
        if (notifyHost)
            p->setValueNotifyingHost(norm);
        else
            p->setValue(norm);
    }
}

} // namespace

LeviathanXAudioProcessor::LeviathanXAudioProcessor()
    : AudioProcessor(BusesProperties()
                     .withInput("Input", juce::AudioChannelSet::stereo(), true)
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts_(*this, nullptr, "PARAMETERS", createParameterLayout()) {
    currentPreset_ = 0;
}

float LeviathanXAudioProcessor::getRawParam(const char* id, float fallback) const noexcept {
    if (auto* raw = apvts_.getRawParameterValue(id))
        return raw->load(std::memory_order_relaxed);
    return fallback;
}

bool LeviathanXAudioProcessor::loadIRFile(const juce::File& file) {
    if (!file.existsAsFile()) return false;
    irLoader_.loadImpulseResponse(
        file,
        juce::dsp::Convolution::Stereo::no,
        juce::dsp::Convolution::Trim::yes,
        0,
        juce::dsp::Convolution::Normalise::yes
    );
    {
        const juce::ScopedLock sl(irLock_);
        irPath_ = file.getFullPathName();
    }
    irLoaded_.store(true, std::memory_order_relaxed);
    setBoolParam(apvts_, "ir_on", true, true);
    return true;
}

void LeviathanXAudioProcessor::clearIR() {
    {
        const juce::ScopedLock sl(irLock_);
        irPath_.clear();
    }
    irLoaded_.store(false, std::memory_order_relaxed);
    setBoolParam(apvts_, "ir_on", false, true);
}

juce::String LeviathanXAudioProcessor::getIRName() const {
    const juce::ScopedLock sl(irLock_);
    if (irPath_.isEmpty()) return "No IR loaded (Built-in 4x12 V30 active)";
    return juce::File(irPath_).getFileName();
}

const std::vector<FactoryPreset>& LeviathanXAudioProcessor::getFactoryPresets() {
    static const std::vector<FactoryPreset> kPresets = {
        {
            "Gojira Rhythm (Tight)",
            [] {
                leviathan::dsp::ChainParameters p;
                p.gateEnabled = true;  p.gateThreshDb = -48.0f;
                p.pitchEnabled = false; p.pitchSemitones = 0.0f; p.pitchMix = 0.0f;
                p.odEnabled = true;    p.odDrive = 0.12f; p.odTone = 0.70f; p.odLevel = 0.74f;
                p.ampChannel = 2;      p.ampGain = 0.68f; p.ampBass = 0.50f; p.ampMid = 0.48f;
                p.ampTreble = 0.64f;   p.ampPresence = 0.62f; p.ampDepth = 0.56f; p.ampMaster = 0.66f;
                p.cabEnabled = true;   p.cabLowCutHz = 82.0f; p.cabHighCutHz = 8200.0f; p.cabMicBlend = 0.22f;
                p.eqEnabled = true;    p.eqBands = {0.5f, 0.0f, -2.0f, -0.5f, 1.0f, 1.8f, 1.0f, 0.0f, -1.5f};
                p.chorusEnabled = false; p.delayEnabled = false; p.reverbEnabled = false;
                return p;
            }()
        },
        {
            "Silvera Pitch Lead",
            [] {
                leviathan::dsp::ChainParameters p;
                p.gateEnabled = true;  p.gateThreshDb = -52.0f;
                p.pitchEnabled = true; p.pitchSemitones = 12.0f; p.pitchMix = 0.32f;
                p.odEnabled = true;    p.odDrive = 0.28f; p.odTone = 0.66f; p.odLevel = 0.78f;
                p.ampChannel = 2;      p.ampGain = 0.78f; p.ampBass = 0.48f; p.ampMid = 0.62f;
                p.ampTreble = 0.66f;   p.ampPresence = 0.60f; p.ampDepth = 0.52f; p.ampMaster = 0.64f;
                p.cabEnabled = true;   p.cabLowCutHz = 95.0f; p.cabHighCutHz = 7800.0f; p.cabMicBlend = 0.32f;
                p.eqEnabled = true;    p.eqBands = {-1.0f, -0.5f, -1.0f, 1.0f, 2.0f, 1.5f, 0.5f, -0.5f, -1.5f};
                p.chorusEnabled = false;
                p.delayEnabled = true; p.delayTimeMs = 410.0f; p.delayFeedback = 0.38f; p.delayMix = 0.26f;
                p.reverbEnabled = true; p.reverbDecay = 0.58f; p.reverbMix = 0.24f;
                return p;
            }()
        },
        {
            "Flying Whales Ambient",
            [] {
                leviathan::dsp::ChainParameters p;
                p.gateEnabled = true;  p.gateThreshDb = -68.0f;
                p.pitchEnabled = false; p.odEnabled = false;
                p.ampChannel = 0;      p.ampGain = 0.36f; p.ampBass = 0.58f; p.ampMid = 0.52f;
                p.ampTreble = 0.66f;   p.ampPresence = 0.58f; p.ampDepth = 0.60f; p.ampMaster = 0.72f;
                p.cabEnabled = true;   p.cabLowCutHz = 70.0f; p.cabHighCutHz = 10500.0f; p.cabMicBlend = 0.45f;
                p.eqEnabled = true;    p.eqBands = {0.5f, 1.0f, -1.0f, -0.5f, 0.5f, 1.0f, 1.5f, 1.5f, 0.5f};
                p.chorusEnabled = true; p.chorusMix = 0.48f; p.chorusRate = 0.9f;
                p.delayEnabled = true;  p.delayTimeMs = 520.0f; p.delayFeedback = 0.52f; p.delayMix = 0.36f;
                p.reverbEnabled = true; p.reverbDecay = 0.82f; p.reverbMix = 0.44f;
                return p;
            }()
        },
        {
            "Magma Crunch",
            [] {
                leviathan::dsp::ChainParameters p;
                p.gateEnabled = true;  p.gateThreshDb = -50.0f;
                p.pitchEnabled = false;
                p.odEnabled = true;    p.odDrive = 0.20f; p.odTone = 0.64f; p.odLevel = 0.70f;
                p.ampChannel = 1;      p.ampGain = 0.72f; p.ampBass = 0.54f; p.ampMid = 0.64f;
                p.ampTreble = 0.60f;   p.ampPresence = 0.58f; p.ampDepth = 0.60f; p.ampMaster = 0.68f;
                p.cabEnabled = true;   p.cabLowCutHz = 78.0f; p.cabHighCutHz = 8600.0f; p.cabMicBlend = 0.30f;
                p.eqEnabled = true;    p.eqBands = {0.0f, 0.5f, -1.0f, 0.5f, 1.5f, 1.2f, 0.5f, 0.0f, -1.0f};
                p.chorusEnabled = false; p.delayEnabled = false;
                p.reverbEnabled = true; p.reverbDecay = 0.32f; p.reverbMix = 0.12f;
                return p;
            }()
        },
        {
            "Stranded Brutal",
            [] {
                leviathan::dsp::ChainParameters p;
                p.gateEnabled = true;  p.gateThreshDb = -44.0f;
                p.pitchEnabled = false;
                p.odEnabled = true;    p.odDrive = 0.08f; p.odTone = 0.75f; p.odLevel = 0.80f;
                p.ampChannel = 2;      p.ampGain = 0.80f; p.ampBass = 0.46f; p.ampMid = 0.38f;
                p.ampTreble = 0.68f;   p.ampPresence = 0.66f; p.ampDepth = 0.64f; p.ampMaster = 0.65f;
                p.cabEnabled = true;   p.cabLowCutHz = 88.0f; p.cabHighCutHz = 8000.0f; p.cabMicBlend = 0.16f;
                p.eqEnabled = true;    p.eqBands = {1.5f, 0.0f, -3.0f, -1.5f, 0.5f, 2.2f, 1.5f, 0.0f, -2.0f};
                p.chorusEnabled = false; p.delayEnabled = false; p.reverbEnabled = false;
                return p;
            }()
        },
        {
            "Backbone Chainsaw",
            [] {
                leviathan::dsp::ChainParameters p;
                p.gateEnabled = true;  p.gateThreshDb = -42.0f;
                p.pitchEnabled = false;
                p.odEnabled = true;    p.odDrive = 0.18f; p.odTone = 0.80f; p.odLevel = 0.85f;
                p.ampChannel = 2;      p.ampGain = 0.84f; p.ampBass = 0.42f; p.ampMid = 0.44f;
                p.ampTreble = 0.74f;   p.ampPresence = 0.76f; p.ampDepth = 0.50f; p.ampMaster = 0.66f;
                p.cabEnabled = true;   p.cabLowCutHz = 95.0f; p.cabHighCutHz = 8600.0f; p.cabMicBlend = 0.10f;
                p.eqEnabled = true;    p.eqBands = {0.0f, -1.0f, -2.5f, 0.0f, 1.5f, 3.0f, 2.2f, 0.5f, -2.5f};
                p.chorusEnabled = false; p.delayEnabled = false; p.reverbEnabled = false;
                return p;
            }()
        },
        {
            "L'Enfant Sauvage Wide",
            [] {
                leviathan::dsp::ChainParameters p;
                p.gateEnabled = true;  p.gateThreshDb = -50.0f;
                p.pitchEnabled = false;
                p.odEnabled = true;    p.odDrive = 0.14f; p.odTone = 0.64f; p.odLevel = 0.72f;
                p.ampChannel = 2;      p.ampGain = 0.70f; p.ampBass = 0.56f; p.ampMid = 0.52f;
                p.ampTreble = 0.60f;   p.ampPresence = 0.56f; p.ampDepth = 0.64f; p.ampMaster = 0.68f;
                p.cabEnabled = true;   p.cabLowCutHz = 76.0f; p.cabHighCutHz = 7900.0f; p.cabMicBlend = 0.34f;
                p.eqEnabled = true;    p.eqBands = {1.0f, 0.5f, -1.5f, 0.0f, 0.8f, 1.2f, 0.8f, -0.5f, -1.5f};
                p.chorusEnabled = false; p.delayEnabled = false;
                p.reverbEnabled = true; p.reverbDecay = 0.34f; p.reverbMix = 0.14f;
                return p;
            }()
        },
        {
            "Amazonia Tribal Fuzz",
            [] {
                leviathan::dsp::ChainParameters p;
                p.gateEnabled = true;  p.gateThreshDb = -52.0f;
                p.pitchEnabled = false;
                p.odEnabled = true;    p.odDrive = 0.58f; p.odTone = 0.56f; p.odLevel = 0.78f;
                p.ampChannel = 1;      p.ampGain = 0.82f; p.ampBass = 0.62f; p.ampMid = 0.68f;
                p.ampTreble = 0.54f;   p.ampPresence = 0.50f; p.ampDepth = 0.68f; p.ampMaster = 0.66f;
                p.cabEnabled = true;   p.cabLowCutHz = 68.0f; p.cabHighCutHz = 7200.0f; p.cabMicBlend = 0.48f;
                p.eqEnabled = true;    p.eqBands = {2.0f, 1.5f, -0.5f, 1.8f, 1.2f, 0.0f, -1.0f, -1.5f, -2.5f};
                p.chorusEnabled = false; p.delayEnabled = false;
                p.reverbEnabled = true; p.reverbDecay = 0.42f; p.reverbMix = 0.16f;
                return p;
            }()
        },
        {
            "Born For One Thing Drop C",
            [] {
                leviathan::dsp::ChainParameters p;
                p.gateEnabled = true;  p.gateThreshDb = -41.0f;
                p.pitchEnabled = false;
                p.odEnabled = true;    p.odDrive = 0.06f; p.odTone = 0.78f; p.odLevel = 0.84f;
                p.ampChannel = 2;      p.ampGain = 0.74f; p.ampBass = 0.44f; p.ampMid = 0.46f;
                p.ampTreble = 0.70f;   p.ampPresence = 0.72f; p.ampDepth = 0.58f; p.ampMaster = 0.65f;
                p.cabEnabled = true;   p.cabLowCutHz = 92.0f; p.cabHighCutHz = 8400.0f; p.cabMicBlend = 0.18f;
                p.eqEnabled = true;    p.eqBands = {0.5f, -0.5f, -2.8f, -1.0f, 1.2f, 2.6f, 1.8f, 0.0f, -2.0f};
                p.chorusEnabled = false; p.delayEnabled = false; p.reverbEnabled = false;
                return p;
            }()
        },
        {
            "Art of Dying Octaver",
            [] {
                leviathan::dsp::ChainParameters p;
                p.gateEnabled = true;  p.gateThreshDb = -46.0f;
                p.pitchEnabled = true; p.pitchSemitones = -12.0f; p.pitchMix = 0.36f;
                p.odEnabled = true;    p.odDrive = 0.14f; p.odTone = 0.72f; p.odLevel = 0.78f;
                p.ampChannel = 2;      p.ampGain = 0.72f; p.ampBass = 0.46f; p.ampMid = 0.52f;
                p.ampTreble = 0.68f;   p.ampPresence = 0.66f; p.ampDepth = 0.50f; p.ampMaster = 0.64f;
                p.cabEnabled = true;   p.cabLowCutHz = 88.0f; p.cabHighCutHz = 8000.0f; p.cabMicBlend = 0.24f;
                p.eqEnabled = true;    p.eqBands = {1.5f, -0.5f, -2.2f, -0.5f, 1.0f, 2.0f, 1.2f, 0.0f, -1.8f};
                p.chorusEnabled = false; p.delayEnabled = false; p.reverbEnabled = false;
                return p;
            }()
        },
        {
            "Gift of Guilt Clean",
            [] {
                leviathan::dsp::ChainParameters p;
                p.gateEnabled = true;  p.gateThreshDb = -70.0f;
                p.pitchEnabled = false; p.odEnabled = false;
                p.ampChannel = 0;      p.ampGain = 0.28f; p.ampBass = 0.52f; p.ampMid = 0.46f;
                p.ampTreble = 0.72f;   p.ampPresence = 0.68f; p.ampDepth = 0.52f; p.ampMaster = 0.76f;
                p.cabEnabled = true;   p.cabLowCutHz = 65.0f; p.cabHighCutHz = 11500.0f; p.cabMicBlend = 0.35f;
                p.eqEnabled = true;    p.eqBands = {0.0f, 0.5f, -1.5f, -1.0f, 0.5f, 1.5f, 2.0f, 2.0f, 1.0f};
                p.chorusEnabled = true; p.chorusMix = 0.60f; p.chorusRate = 1.25f;
                p.delayEnabled = true;  p.delayTimeMs = 460.0f; p.delayFeedback = 0.48f; p.delayMix = 0.32f;
                p.reverbEnabled = true; p.reverbDecay = 0.76f; p.reverbMix = 0.38f;
                return p;
            }()
        },
        {
            "Fortitude Solo Liquid",
            [] {
                leviathan::dsp::ChainParameters p;
                p.gateEnabled = true;  p.gateThreshDb = -56.0f;
                p.pitchEnabled = false;
                p.odEnabled = true;    p.odDrive = 0.34f; p.odTone = 0.62f; p.odLevel = 0.80f;
                p.ampChannel = 2;      p.ampGain = 0.82f; p.ampBass = 0.50f; p.ampMid = 0.68f;
                p.ampTreble = 0.62f;   p.ampPresence = 0.56f; p.ampDepth = 0.54f; p.ampMaster = 0.66f;
                p.cabEnabled = true;   p.cabLowCutHz = 96.0f; p.cabHighCutHz = 7400.0f; p.cabMicBlend = 0.38f;
                p.eqEnabled = true;    p.eqBands = {-1.0f, -0.5f, -0.5f, 1.5f, 2.4f, 1.8f, 0.5f, -0.5f, -2.0f};
                p.chorusEnabled = false;
                p.delayEnabled = true;  p.delayTimeMs = 430.0f; p.delayFeedback = 0.44f; p.delayMix = 0.30f;
                p.reverbEnabled = true; p.reverbDecay = 0.68f; p.reverbMix = 0.28f;
                return p;
            }()
        }
    };
    return kPresets;
}

juce::AudioProcessorValueTreeState::ParameterLayout LeviathanXAudioProcessor::createParameterLayout() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto pctRange = juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f);

    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"in_gain", 1}, "Input Gain", -24.0f, 24.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"out_gain", 1}, "Output Gain", -24.0f, 24.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"tuner_mute", 1}, "Tuner Mute", false));

    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"gate_on", 1}, "Gate On", true));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"gate_thresh", 1}, "Gate Threshold", -90.0f, -10.0f, -48.0f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"pitch_on", 1}, "Pitch On", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pitch_semi", 1}, "Pitch Semitones", -24.0f, 24.0f, 12.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pitch_mix", 1}, "Pitch Mix", pctRange, 0.35f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"od_on", 1}, "OD On", true));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"od_drive", 1}, "OD Drive", pctRange, 0.12f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"od_tone", 1}, "OD Tone", pctRange, 0.70f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"od_level", 1}, "OD Level", pctRange, 0.74f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"amp_ch", 1}, "Amp Channel", juce::StringArray{"Clean", "Crunch", "Lead"}, 2));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"amp_gain", 1}, "Gain", pctRange, 0.68f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"amp_bass", 1}, "Bass", pctRange, 0.50f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"amp_mid", 1}, "Mid", pctRange, 0.48f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"amp_treble", 1}, "Treble", pctRange, 0.64f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"amp_presence", 1}, "Presence", pctRange, 0.62f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"amp_depth", 1}, "Depth", pctRange, 0.56f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"amp_master", 1}, "Master", pctRange, 0.66f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"cab_on", 1}, "Cab On", true));
    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"ir_on", 1}, "Use Custom IR", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"cab_lowcut", 1}, "Low Cut Hz", 40.0f, 200.0f, 82.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"cab_highcut", 1}, "High Cut Hz", 3500.0f, 14000.0f, 8200.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"cab_mic", 1}, "Mic Blend", pctRange, 0.22f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"eq_on", 1}, "EQ On", true));
    const char* eqLabels[] = {"63 Hz", "125 Hz", "250 Hz", "500 Hz", "1 kHz", "2 kHz", "4 kHz", "8 kHz", "16 kHz"};
    const float eqDefaults[] = {0.5f, 0.0f, -2.0f, -0.5f, 1.0f, 1.8f, 1.0f, 0.0f, -1.5f};
    for (int i = 0; i < 9; ++i) {
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{"eq_" + juce::String(i), 1}, eqLabels[i], -12.0f, 12.0f, eqDefaults[i]));
    }

    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"chorus_on", 1}, "Chorus On", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"chorus_mix", 1}, "Chorus Mix", pctRange, 0.35f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"chorus_rate", 1}, "Chorus Rate", 0.1f, 5.0f, 1.0f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"delay_on", 1}, "Delay On", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"delay_time", 1}, "Delay Time ms", 40.0f, 1100.0f, 400.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"delay_fb", 1}, "Delay Feedback", 0.0f, 0.88f, 0.36f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"delay_mix", 1}, "Delay Mix", pctRange, 0.24f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"reverb_on", 1}, "Reverb On", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"reverb_decay", 1}, "Reverb Decay", 0.1f, 0.92f, 0.55f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"reverb_mix", 1}, "Reverb Mix", pctRange, 0.22f));

    return {params.begin(), params.end()};
}

void LeviathanXAudioProcessor::applyPreset(int index, bool notifyHost) {
    const auto& presets = getFactoryPresets();
    if (index < 0 || index >= static_cast<int>(presets.size())) return;
    currentPreset_ = index;
    const auto& p = presets[static_cast<size_t>(index)].params;

    setBoolParam(apvts_, "gate_on", p.gateEnabled, notifyHost);
    setFloatParam(apvts_, "gate_thresh", p.gateThreshDb, notifyHost);
    setBoolParam(apvts_, "pitch_on", p.pitchEnabled, notifyHost);
    setFloatParam(apvts_, "pitch_semi", p.pitchSemitones, notifyHost);
    setFloatParam(apvts_, "pitch_mix", p.pitchMix, notifyHost);
    setBoolParam(apvts_, "od_on", p.odEnabled, notifyHost);
    setFloatParam(apvts_, "od_drive", p.odDrive, notifyHost);
    setFloatParam(apvts_, "od_tone", p.odTone, notifyHost);
    setFloatParam(apvts_, "od_level", p.odLevel, notifyHost);

    if (auto* ch = apvts_.getParameter("amp_ch")) {
        const float norm = juce::jlimit(0.0f, 1.0f, ch->convertTo0to1(static_cast<float>(p.ampChannel)));
        if (notifyHost) ch->setValueNotifyingHost(norm);
        else ch->setValue(norm);
    }
    setFloatParam(apvts_, "amp_gain", p.ampGain, notifyHost);
    setFloatParam(apvts_, "amp_bass", p.ampBass, notifyHost);
    setFloatParam(apvts_, "amp_mid", p.ampMid, notifyHost);
    setFloatParam(apvts_, "amp_treble", p.ampTreble, notifyHost);
    setFloatParam(apvts_, "amp_presence", p.ampPresence, notifyHost);
    setFloatParam(apvts_, "amp_depth", p.ampDepth, notifyHost);
    setFloatParam(apvts_, "amp_master", p.ampMaster, notifyHost);

    setBoolParam(apvts_, "cab_on", p.cabEnabled, notifyHost);
    setFloatParam(apvts_, "cab_lowcut", p.cabLowCutHz, notifyHost);
    setFloatParam(apvts_, "cab_highcut", p.cabHighCutHz, notifyHost);
    setFloatParam(apvts_, "cab_mic", p.cabMicBlend, notifyHost);

    setBoolParam(apvts_, "eq_on", p.eqEnabled, notifyHost);
    for (size_t i = 0; i < 9; ++i) {
        setFloatParam(apvts_, ("eq_" + std::to_string(i)).c_str(), p.eqBands[i], notifyHost);
    }

    setBoolParam(apvts_, "chorus_on", p.chorusEnabled, notifyHost);
    setFloatParam(apvts_, "chorus_mix", p.chorusMix, notifyHost);
    setFloatParam(apvts_, "chorus_rate", p.chorusRate, notifyHost);

    setBoolParam(apvts_, "delay_on", p.delayEnabled, notifyHost);
    setFloatParam(apvts_, "delay_time", p.delayTimeMs, notifyHost);
    setFloatParam(apvts_, "delay_fb", p.delayFeedback, notifyHost);
    setFloatParam(apvts_, "delay_mix", p.delayMix, notifyHost);

    setBoolParam(apvts_, "reverb_on", p.reverbEnabled, notifyHost);
    setFloatParam(apvts_, "reverb_decay", p.reverbDecay, notifyHost);
    setFloatParam(apvts_, "reverb_mix", p.reverbMix, notifyHost);
}

void LeviathanXAudioProcessor::syncDspParameters() {
    leviathan::dsp::ChainParameters p;
    p.inputGainDb = getRawParam("in_gain", 0.0f);
    p.outputGainDb = getRawParam("out_gain", 0.0f);

    p.gateEnabled = getRawParam("gate_on", 1.0f) > 0.5f;
    p.gateThreshDb = getRawParam("gate_thresh", -48.0f);

    p.pitchEnabled = getRawParam("pitch_on", 0.0f) > 0.5f;
    p.pitchSemitones = getRawParam("pitch_semi", 12.0f);
    p.pitchMix = getRawParam("pitch_mix", 0.35f);

    p.odEnabled = getRawParam("od_on", 1.0f) > 0.5f;
    p.odDrive = getRawParam("od_drive", 0.12f);
    p.odTone = getRawParam("od_tone", 0.70f);
    p.odLevel = getRawParam("od_level", 0.74f);

    p.ampChannel = static_cast<int>(getRawParam("amp_ch", 2.0f) + 0.5f);
    p.ampGain = getRawParam("amp_gain", 0.68f);
    p.ampBass = getRawParam("amp_bass", 0.50f);
    p.ampMid = getRawParam("amp_mid", 0.48f);
    p.ampTreble = getRawParam("amp_treble", 0.64f);
    p.ampPresence = getRawParam("amp_presence", 0.62f);
    p.ampDepth = getRawParam("amp_depth", 0.56f);
    p.ampMaster = getRawParam("amp_master", 0.66f);

    const bool useIR = (getRawParam("ir_on", 0.0f) > 0.5f) && irLoaded_.load(std::memory_order_relaxed);
    // Bypass internal cab voicing when a custom WAV IR is active
    p.cabEnabled = (!useIR) && (getRawParam("cab_on", 1.0f) > 0.5f);
    p.cabLowCutHz = getRawParam("cab_lowcut", 82.0f);
    p.cabHighCutHz = getRawParam("cab_highcut", 8200.0f);
    p.cabMicBlend = getRawParam("cab_mic", 0.22f);

    p.eqEnabled = getRawParam("eq_on", 1.0f) > 0.5f;
    static const char* kEqIds[9] = {
        "eq_0", "eq_1", "eq_2", "eq_3", "eq_4", "eq_5", "eq_6", "eq_7", "eq_8"
    };
    for (size_t i = 0; i < 9; ++i) {
        p.eqBands[i] = getRawParam(kEqIds[i], 0.0f);
    }

    p.chorusEnabled = getRawParam("chorus_on", 0.0f) > 0.5f;
    p.chorusMix = getRawParam("chorus_mix", 0.35f);
    p.chorusRate = getRawParam("chorus_rate", 1.0f);

    p.delayEnabled = getRawParam("delay_on", 0.0f) > 0.5f;
    p.delayTimeMs = getRawParam("delay_time", 400.0f);
    p.delayFeedback = getRawParam("delay_fb", 0.36f);
    p.delayMix = getRawParam("delay_mix", 0.24f);

    p.reverbEnabled = getRawParam("reverb_on", 0.0f) > 0.5f;
    p.reverbDecay = getRawParam("reverb_decay", 0.55f);
    p.reverbMix = getRawParam("reverb_mix", 0.22f);

    signalChain_.applyParameters(p);
}

void LeviathanXAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    signalChain_.prepare(sampleRate);
    tuner_.prepare(sampleRate);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(std::max(1, samplesPerBlock));
    spec.numChannels = static_cast<juce::uint32>(std::max(1, getTotalNumOutputChannels()));
    irLoader_.prepare(spec);

    syncDspParameters();
}

void LeviathanXAudioProcessor::releaseResources() {
    signalChain_.reset();
    tuner_.reset();
    irLoader_.reset();
}

bool LeviathanXAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    const auto out = layouts.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void LeviathanXAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int totalInChannels = getTotalNumInputChannels();
    const int totalOutChannels = getTotalNumOutputChannels();
    if (numSamples <= 0 || totalOutChannels <= 0) return;

    syncDspParameters();

    for (int ch = totalInChannels; ch < totalOutChannels; ++ch) {
        buffer.clear(ch, 0, numSamples);
    }

    const bool tunerMute = getRawParam("tuner_mute", 0.0f) > 0.5f;
    const bool useIR = (getRawParam("ir_on", 0.0f) > 0.5f) && irLoaded_.load(std::memory_order_relaxed);

    float inPeak = 0.0f;
    float outPeak = 0.0f;

    float* leftData = buffer.getWritePointer(0);
    float* rightData = (totalOutChannels > 1) ? buffer.getWritePointer(1) : nullptr;

    for (int i = 0; i < numSamples; ++i) {
        float l = leftData[i];
        float r = rightData ? rightData[i] : l;
        const float diMono = 0.5f * (l + r);

        // Feed raw DI signal to guitar tuner before gate/distortion
        tuner_.pushSample(diMono);
        inPeak = std::max(inPeak, std::max(std::abs(l), std::abs(r)));

        if (tunerMute) {
            leftData[i] = 0.0f;
            if (rightData) rightData[i] = 0.0f;
            continue;
        }

        signalChain_.processStereoSample(l, r);

        leftData[i] = l;
        if (rightData) rightData[i] = r;
    }

    // Apply real .wav IR convolution if loaded and enabled
    if (!tunerMute && useIR) {
        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> context(block);
        irLoader_.process(context);
    }

    if (!tunerMute) {
        for (int i = 0; i < numSamples; ++i) {
            const float l = leftData[i];
            const float r = rightData ? rightData[i] : l;
            outPeak = std::max(outPeak, std::max(std::abs(l), std::abs(r)));
        }
    }

    inputLevel_.store(inPeak, std::memory_order_relaxed);
    outputLevel_.store(outPeak, std::memory_order_relaxed);
}

juce::AudioProcessorEditor* LeviathanXAudioProcessor::createEditor() {
    return new LeviathanXAudioProcessorEditor(*this);
}

int LeviathanXAudioProcessor::getNumPrograms() {
    return static_cast<int>(getFactoryPresets().size());
}

int LeviathanXAudioProcessor::getCurrentProgram() {
    return currentPreset_;
}

void LeviathanXAudioProcessor::setCurrentProgram(int index) {
    applyPreset(index, false);
}

const juce::String LeviathanXAudioProcessor::getProgramName(int index) {
    const auto& presets = getFactoryPresets();
    if (index >= 0 && index < static_cast<int>(presets.size()))
        return presets[static_cast<size_t>(index)].name;
    return {};
}

void LeviathanXAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto state = apvts_.copyState();
    {
        const juce::ScopedLock sl(irLock_);
        state.setProperty("irPath", irPath_, nullptr);
    }
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    if (xml != nullptr) {
        copyXmlToBinary(*xml, destData);
    }
}

void LeviathanXAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
    if (data == nullptr || sizeInBytes <= 0) return;
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(apvts_.state.getType())) {
        auto tree = juce::ValueTree::fromXml(*xml);
        const juce::String savedIR = tree.getProperty("irPath", "").toString();
        apvts_.replaceState(tree);
        if (savedIR.isNotEmpty()) {
            juce::File f(savedIR);
            if (f.existsAsFile()) {
                loadIRFile(f);
            }
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new LeviathanXAudioProcessor();
}
