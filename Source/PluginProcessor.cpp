#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace {

inline void setBoolParam(juce::AudioProcessorValueTreeState& apvts, const char* id, bool val) {
    if (auto* p = apvts.getParameter(id)) {
        p->setValueNotifyingHost(val ? 1.0f : 0.0f);
    }
}

inline void setFloatParam(juce::AudioProcessorValueTreeState& apvts, const char* id, float val) {
    if (auto* p = apvts.getParameter(id)) {
        p->setValueNotifyingHost(p->convertTo0to1(val));
    }
}

} // namespace

LeviathanXAudioProcessor::LeviathanXAudioProcessor()
    : AudioProcessor(BusesProperties()
                     .withInput("Input", juce::AudioChannelSet::stereo(), true)
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts_(*this, nullptr, "PARAMETERS", createParameterLayout()) {
    applyPreset(0);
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
                p.chorusEnabled = false; p.delayEnabled = false; p.reverbEnabled = true;
                p.reverbDecay = 0.32f; p.reverbMix = 0.12f;
                return p;
            }()
        },
        {
            "Stranded Brutal",
            [] {
                leviathan::dsp::ChainParameters p;
                p.gateEnabled = true;  p.gateThreshDb = -44.0f;
                p.pitchEnabled = true; p.pitchSemitones = -2.0f; p.pitchMix = 0.0f;
                p.odEnabled = true;    p.odDrive = 0.08f; p.odTone = 0.75f; p.odLevel = 0.80f;
                p.ampChannel = 2;      p.ampGain = 0.80f; p.ampBass = 0.46f; p.ampMid = 0.38f;
                p.ampTreble = 0.68f;   p.ampPresence = 0.66f; p.ampDepth = 0.64f; p.ampMaster = 0.65f;
                p.cabEnabled = true;   p.cabLowCutHz = 88.0f; p.cabHighCutHz = 8000.0f; p.cabMicBlend = 0.16f;
                p.eqEnabled = true;    p.eqBands = {1.5f, 0.0f, -3.0f, -1.5f, 0.5f, 2.2f, 1.5f, 0.0f, -2.0f};
                p.chorusEnabled = false; p.delayEnabled = false; p.reverbEnabled = false;
                return p;
            }()
        }
    };
    return kPresets;
}

juce::AudioProcessorValueTreeState::ParameterLayout LeviathanXAudioProcessor::createParameterLayout() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto pctRange = juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f);

    params.push_back(std::make_unique<juce::AudioParameterFloat>("in_gain", "Input Gain", -24.0f, 24.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("out_gain", "Output Gain", -24.0f, 24.0f, 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterBool>("gate_on", "Gate On", true));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("gate_thresh", "Gate Threshold", -90.0f, -10.0f, -48.0f));

    params.push_back(std::make_unique<juce::AudioParameterBool>("pitch_on", "Pitch On", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("pitch_semi", "Pitch Semitones", -24.0f, 24.0f, 12.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("pitch_mix", "Pitch Mix", pctRange, 0.35f));

    params.push_back(std::make_unique<juce::AudioParameterBool>("od_on", "OD On", true));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("od_drive", "OD Drive", pctRange, 0.12f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("od_tone", "OD Tone", pctRange, 0.70f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("od_level", "OD Level", pctRange, 0.74f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "amp_ch", "Amp Channel", juce::StringArray{"Clean", "Crunch", "Lead"}, 2));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("amp_gain", "Gain", pctRange, 0.68f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("amp_bass", "Bass", pctRange, 0.50f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("amp_mid", "Mid", pctRange, 0.48f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("amp_treble", "Treble", pctRange, 0.64f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("amp_presence", "Presence", pctRange, 0.62f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("amp_depth", "Depth", pctRange, 0.56f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("amp_master", "Master", pctRange, 0.66f));

    params.push_back(std::make_unique<juce::AudioParameterBool>("cab_on", "Cab On", true));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("cab_lowcut", "Low Cut Hz", 40.0f, 200.0f, 82.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("cab_highcut", "High Cut Hz", 3500.0f, 14000.0f, 8200.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("cab_mic", "Mic Blend", pctRange, 0.22f));

    params.push_back(std::make_unique<juce::AudioParameterBool>("eq_on", "EQ On", true));
    const char* eqLabels[] = {"63 Hz", "125 Hz", "250 Hz", "500 Hz", "1 kHz", "2 kHz", "4 kHz", "8 kHz", "16 kHz"};
    for (int i = 0; i < 9; ++i) {
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            "eq_" + juce::String(i), eqLabels[i], -12.0f, 12.0f, 0.0f));
    }

    params.push_back(std::make_unique<juce::AudioParameterBool>("chorus_on", "Chorus On", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("chorus_mix", "Chorus Mix", pctRange, 0.35f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("chorus_rate", "Chorus Rate", 0.1f, 5.0f, 1.0f));

    params.push_back(std::make_unique<juce::AudioParameterBool>("delay_on", "Delay On", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("delay_time", "Delay Time ms", 40.0f, 1100.0f, 400.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("delay_fb", "Delay Feedback", 0.0f, 0.88f, 0.36f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("delay_mix", "Delay Mix", pctRange, 0.24f));

    params.push_back(std::make_unique<juce::AudioParameterBool>("reverb_on", "Reverb On", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("reverb_decay", "Reverb Decay", 0.1f, 0.92f, 0.55f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("reverb_mix", "Reverb Mix", pctRange, 0.22f));

    return {params.begin(), params.end()};
}

void LeviathanXAudioProcessor::applyPreset(int index) {
    const auto& presets = getFactoryPresets();
    if (index < 0 || index >= static_cast<int>(presets.size())) return;
    currentPreset_ = index;
    const auto& p = presets[static_cast<size_t>(index)].params;

    setBoolParam(apvts_, "gate_on", p.gateEnabled);
    setFloatParam(apvts_, "gate_thresh", p.gateThreshDb);
    setBoolParam(apvts_, "pitch_on", p.pitchEnabled);
    setFloatParam(apvts_, "pitch_semi", p.pitchSemitones);
    setFloatParam(apvts_, "pitch_mix", p.pitchMix);
    setBoolParam(apvts_, "od_on", p.odEnabled);
    setFloatParam(apvts_, "od_drive", p.odDrive);
    setFloatParam(apvts_, "od_tone", p.odTone);
    setFloatParam(apvts_, "od_level", p.odLevel);

    if (auto* ch = apvts_.getParameter("amp_ch")) {
        ch->setValueNotifyingHost(ch->convertTo0to1(static_cast<float>(p.ampChannel)));
    }
    setFloatParam(apvts_, "amp_gain", p.ampGain);
    setFloatParam(apvts_, "amp_bass", p.ampBass);
    setFloatParam(apvts_, "amp_mid", p.ampMid);
    setFloatParam(apvts_, "amp_treble", p.ampTreble);
    setFloatParam(apvts_, "amp_presence", p.ampPresence);
    setFloatParam(apvts_, "amp_depth", p.ampDepth);
    setFloatParam(apvts_, "amp_master", p.ampMaster);

    setBoolParam(apvts_, "cab_on", p.cabEnabled);
    setFloatParam(apvts_, "cab_lowcut", p.cabLowCutHz);
    setFloatParam(apvts_, "cab_highcut", p.cabHighCutHz);
    setFloatParam(apvts_, "cab_mic", p.cabMicBlend);

    setBoolParam(apvts_, "eq_on", p.eqEnabled);
    for (size_t i = 0; i < 9; ++i) {
        setFloatParam(apvts_, ("eq_" + std::to_string(i)).c_str(), p.eqBands[i]);
    }

    setBoolParam(apvts_, "chorus_on", p.chorusEnabled);
    setFloatParam(apvts_, "chorus_mix", p.chorusMix);
    setFloatParam(apvts_, "chorus_rate", p.chorusRate);

    setBoolParam(apvts_, "delay_on", p.delayEnabled);
    setFloatParam(apvts_, "delay_time", p.delayTimeMs);
    setFloatParam(apvts_, "delay_fb", p.delayFeedback);
    setFloatParam(apvts_, "delay_mix", p.delayMix);

    setBoolParam(apvts_, "reverb_on", p.reverbEnabled);
    setFloatParam(apvts_, "reverb_decay", p.reverbDecay);
    setFloatParam(apvts_, "reverb_mix", p.reverbMix);
}

void LeviathanXAudioProcessor::syncDspParameters() {
    leviathan::dsp::ChainParameters p;
    p.inputGainDb = apvts_.getRawParameterValue("in_gain")->load();
    p.outputGainDb = apvts_.getRawParameterValue("out_gain")->load();

    p.gateEnabled = apvts_.getRawParameterValue("gate_on")->load() > 0.5f;
    p.gateThreshDb = apvts_.getRawParameterValue("gate_thresh")->load();

    p.pitchEnabled = apvts_.getRawParameterValue("pitch_on")->load() > 0.5f;
    p.pitchSemitones = apvts_.getRawParameterValue("pitch_semi")->load();
    p.pitchMix = apvts_.getRawParameterValue("pitch_mix")->load();

    p.odEnabled = apvts_.getRawParameterValue("od_on")->load() > 0.5f;
    p.odDrive = apvts_.getRawParameterValue("od_drive")->load();
    p.odTone = apvts_.getRawParameterValue("od_tone")->load();
    p.odLevel = apvts_.getRawParameterValue("od_level")->load();

    p.ampChannel = static_cast<int>(apvts_.getRawParameterValue("amp_ch")->load() + 0.5f);
    p.ampGain = apvts_.getRawParameterValue("amp_gain")->load();
    p.ampBass = apvts_.getRawParameterValue("amp_bass")->load();
    p.ampMid = apvts_.getRawParameterValue("amp_mid")->load();
    p.ampTreble = apvts_.getRawParameterValue("amp_treble")->load();
    p.ampPresence = apvts_.getRawParameterValue("amp_presence")->load();
    p.ampDepth = apvts_.getRawParameterValue("amp_depth")->load();
    p.ampMaster = apvts_.getRawParameterValue("amp_master")->load();

    p.cabEnabled = apvts_.getRawParameterValue("cab_on")->load() > 0.5f;
    p.cabLowCutHz = apvts_.getRawParameterValue("cab_lowcut")->load();
    p.cabHighCutHz = apvts_.getRawParameterValue("cab_highcut")->load();
    p.cabMicBlend = apvts_.getRawParameterValue("cab_mic")->load();

    p.eqEnabled = apvts_.getRawParameterValue("eq_on")->load() > 0.5f;
    for (size_t i = 0; i < 9; ++i) {
        p.eqBands[i] = apvts_.getRawParameterValue("eq_" + juce::String(static_cast<int>(i)))->load();
    }

    p.chorusEnabled = apvts_.getRawParameterValue("chorus_on")->load() > 0.5f;
    p.chorusMix = apvts_.getRawParameterValue("chorus_mix")->load();
    p.chorusRate = apvts_.getRawParameterValue("chorus_rate")->load();

    p.delayEnabled = apvts_.getRawParameterValue("delay_on")->load() > 0.5f;
    p.delayTimeMs = apvts_.getRawParameterValue("delay_time")->load();
    p.delayFeedback = apvts_.getRawParameterValue("delay_fb")->load();
    p.delayMix = apvts_.getRawParameterValue("delay_mix")->load();

    p.reverbEnabled = apvts_.getRawParameterValue("reverb_on")->load() > 0.5f;
    p.reverbDecay = apvts_.getRawParameterValue("reverb_decay")->load();
    p.reverbMix = apvts_.getRawParameterValue("reverb_mix")->load();

    signalChain_.applyParameters(p);
}

void LeviathanXAudioProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/) {
    signalChain_.prepare(sampleRate);
    syncDspParameters();
}

void LeviathanXAudioProcessor::releaseResources() {
    signalChain_.reset();
}

bool LeviathanXAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return true;
}

void LeviathanXAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    syncDspParameters();

    const int numSamples = buffer.getNumSamples();
    const int totalInChannels = getTotalNumInputChannels();
    const int totalOutChannels = getTotalNumOutputChannels();

    for (int ch = totalInChannels; ch < totalOutChannels; ++ch) {
        buffer.clear(ch, 0, numSamples);
    }

    float inPeak = 0.0f;
    float outPeak = 0.0f;

    float* leftData = buffer.getWritePointer(0);
    float* rightData = (totalOutChannels > 1) ? buffer.getWritePointer(1) : nullptr;

    for (int i = 0; i < numSamples; ++i) {
        float l = leftData[i];
        float r = rightData ? rightData[i] : l;
        inPeak = std::max(inPeak, std::max(std::abs(l), std::abs(r)));

        signalChain_.processStereoSample(l, r);

        outPeak = std::max(outPeak, std::max(std::abs(l), std::abs(r)));
        leftData[i] = l;
        if (rightData) rightData[i] = r;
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
    applyPreset(index);
}

const juce::String LeviathanXAudioProcessor::getProgramName(int index) {
    const auto& presets = getFactoryPresets();
    if (index >= 0 && index < static_cast<int>(presets.size()))
        return presets[static_cast<size_t>(index)].name;
    return {};
}

void LeviathanXAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto state = apvts_.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void LeviathanXAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts_.state.getType())) {
        apvts_.replaceState(juce::ValueTree::fromXml(*xml));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new LeviathanXAudioProcessor();
}
