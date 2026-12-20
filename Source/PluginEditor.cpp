#include "PluginEditor.h"
#include <cmath>

namespace {
const juce::Colour kBgDark      = juce::Colour(0xff0b0d11);
const juce::Colour kPanelDark   = juce::Colour(0xff141820);
const juce::Colour kPanelBorder = juce::Colour(0xff2a3240);
const juce::Colour kAccentAmber = juce::Colour(0xfff59e0b);
const juce::Colour kAccentRed   = juce::Colour(0xffef4444);
const juce::Colour kAccentCyan  = juce::Colour(0xff38bdf8);
const juce::Colour kAccentGreen = juce::Colour(0xff22c55e);
const juce::Colour kTextPrimary = juce::Colour(0xfff0f4f8);
const juce::Colour kTextMuted   = juce::Colour(0xff8b949e);

void drawScrew(juce::Graphics& g, float cx, float cy, float r = 5.0f) {
    g.setColour(juce::Colour(0xff080a0d));
    g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
    juce::ColourGradient sg(juce::Colour(0xff788396), cx - r * 0.6f, cy - r * 0.6f,
                            juce::Colour(0xff21262e), cx + r * 0.6f, cy + r * 0.6f, false);
    g.setGradientFill(sg);
    g.fillEllipse(cx - r + 1.0f, cy - r + 1.0f, (r - 1.0f) * 2.0f, (r - 1.0f) * 2.0f);
    g.setColour(juce::Colour(0xff0f1318));
    g.drawLine(cx - r * 0.45f, cy - r * 0.45f, cx + r * 0.45f, cy + r * 0.45f, 1.3f);
    g.drawLine(cx - r * 0.45f, cy + r * 0.45f, cx + r * 0.45f, cy - r * 0.45f, 1.0f);
}

void drawVacuumTube(juce::Graphics& g, float cx, float cy, float w, float h, float glow) {
    // Glass envelope
    const juce::Rectangle<float> glass(cx - w * 0.5f, cy - h * 0.5f, w, h);
    g.setColour(juce::Colour(0xff1b1d22).withAlpha(0.92f));
    g.fillRoundedRectangle(glass, w * 0.45f);
    g.setColour(juce::Colour(0xff525866).withAlpha(0.55f));
    g.drawRoundedRectangle(glass, w * 0.45f, 1.2f);

    // Warm filament glow
    const float alpha = juce::jlimit(0.28f, 0.95f, 0.35f + glow * 0.55f);
    g.setColour(juce::Colour(0xffff7a18).withAlpha(alpha * 0.38f));
    g.fillEllipse(cx - w * 0.85f, cy - h * 0.38f, w * 1.7f, h * 0.85f);
    g.setColour(juce::Colour(0xffffa84c).withAlpha(alpha * 0.72f));
    g.fillRoundedRectangle(cx - w * 0.16f, cy - h * 0.24f, w * 0.32f, h * 0.52f, 3.0f);
    g.setColour(juce::Colour(0xfffff0c8).withAlpha(alpha));
    g.fillRoundedRectangle(cx - 2.0f, cy - h * 0.16f, 4.0f, h * 0.34f, 1.5f);

    // Internal metal plates & mica disc
    g.setColour(juce::Colour(0xff3a3f4a));
    g.fillRect(cx - w * 0.30f, cy - h * 0.30f, w * 0.60f, 3.0f);
    g.fillRect(cx - w * 0.30f, cy + h * 0.24f, w * 0.60f, 3.0f);
    // Specular highlight on glass
    g.setColour(juce::Colours::white.withAlpha(0.18f));
    g.fillRoundedRectangle(cx - w * 0.32f, cy - h * 0.40f, 3.5f, h * 0.66f, 2.0f);
    // Base socket
    g.setColour(juce::Colour(0xff2c313b));
    g.fillRoundedRectangle(cx - w * 0.42f, glass.getBottom() - 8.0f, w * 0.84f, 12.0f, 2.0f);
}

void drawStompSwitch(juce::Graphics& g, float cx, float cy, bool on, juce::Colour ledCol) {
    // Glowing LED bezel above footswitch
    const float ledY = cy - 42.0f;
    if (on) {
        g.setColour(ledCol.withAlpha(0.40f));
        g.fillEllipse(cx - 13.0f, ledY - 13.0f, 26.0f, 26.0f);
    }
    g.setColour(juce::Colour(0xff22262e));
    g.fillEllipse(cx - 7.5f, ledY - 7.5f, 15.0f, 15.0f);
    g.setColour(on ? ledCol : juce::Colour(0xff353c47));
    g.fillEllipse(cx - 5.0f, ledY - 5.0f, 10.0f, 10.0f);
    if (on) {
        g.setColour(juce::Colours::white.withAlpha(0.75f));
        g.fillEllipse(cx - 2.0f, ledY - 2.5f, 3.5f, 3.5f);
    }

    // Drop shadow
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.fillEllipse(cx - 20.0f, cy - 17.0f, 40.0f, 40.0f);
    // Hex washer ring
    g.setColour(juce::Colour(0xff9aa3b2));
    g.fillEllipse(cx - 19.0f, cy - 19.0f, 38.0f, 38.0f);
    g.setColour(juce::Colour(0xff38404d));
    g.drawEllipse(cx - 19.0f, cy - 19.0f, 38.0f, 38.0f, 1.5f);
    // Chrome actuator button
    juce::ColourGradient cg(juce::Colour(0xffe2e8f0), cx - 10.0f, cy - 10.0f,
                            juce::Colour(0xff64748b), cx + 10.0f, cy + 10.0f, false);
    g.setGradientFill(cg);
    g.fillEllipse(cx - 12.0f, cy - 12.0f, 24.0f, 24.0f);
    g.setColour(juce::Colours::white.withAlpha(0.45f));
    g.drawEllipse(cx - 10.5f, cy - 10.5f, 21.0f, 21.0f, 1.0f);
}

void drawPatchCable(juce::Graphics& g, float x1, float y1, float x2, float y2) {
    // 1/4" jack plugs
    g.setColour(juce::Colour(0xff475569));
    g.fillRoundedRectangle(x1 - 2.0f, y1 - 8.0f, 14.0f, 16.0f, 3.0f);
    g.fillRoundedRectangle(x2 - 12.0f, y2 - 8.0f, 14.0f, 16.0f, 3.0f);
    g.setColour(juce::Colour(0xff94a3b8));
    g.fillRect(x1 + 10.0f, y1 - 5.0f, 5.0f, 10.0f);
    g.fillRect(x2 - 15.0f, y2 - 5.0f, 5.0f, 10.0f);

    // Braided dark curved patch cable
    juce::Path cable;
    cable.startNewSubPath(x1 + 14.0f, y1);
    const float midX = (x1 + x2) * 0.5f;
    cable.cubicTo(midX, y1 + 26.0f, midX, y2 + 26.0f, x2 - 14.0f, y2);
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.strokePath(cable, juce::PathStrokeType(9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(juce::Colour(0xff1e293b));
    g.strokePath(cable, juce::PathStrokeType(6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(juce::Colour(0xff475569).withAlpha(0.6f));
    g.strokePath(cable, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void drawSpeakerCone(juce::Graphics& g, float cx, float cy, float r) {
    g.setColour(juce::Colour(0xff1e242e));
    g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
    g.setColour(juce::Colour(0xff3a4354));
    g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 2.0f);
    juce::ColourGradient cg(juce::Colour(0xff0d1015), cx, cy,
                            juce::Colour(0xff232a35), cx + r * 0.88f, cy + r * 0.88f, true);
    g.setGradientFill(cg);
    g.fillEllipse(cx - r * 0.88f, cy - r * 0.88f, r * 1.76f, r * 1.76f);
    g.setColour(juce::Colour(0xff2c3442).withAlpha(0.55f));
    for (float f : {0.72f, 0.56f, 0.42f}) {
        g.drawEllipse(cx - r * f, cy - r * f, r * f * 2.0f, r * f * 2.0f, 1.0f);
    }
    juce::ColourGradient dc(juce::Colour(0xff3b4352), cx - r * 0.1f, cy - r * 0.1f,
                            juce::Colour(0xff0b0d11), cx + r * 0.25f, cy + r * 0.25f, true);
    g.setGradientFill(dc);
    g.fillEllipse(cx - r * 0.26f, cy - r * 0.26f, r * 0.52f, r * 0.52f);
}

} // namespace

LeviathanLookAndFeel::LeviathanLookAndFeel() {
    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff181d27));
    setColour(juce::ComboBox::textColourId, kTextPrimary);
    setColour(juce::ComboBox::outlineColourId, kPanelBorder);
    setColour(juce::PopupMenu::backgroundColourId, kPanelDark);
    setColour(juce::PopupMenu::textColourId, kTextPrimary);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, kAccentAmber.withAlpha(0.28f));
    setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1b212d));
    setColour(juce::TextButton::textColourOffId, kTextPrimary);
}

void LeviathanLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                            float pos, float startAngle, float endAngle, juce::Slider&) {
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height)).reduced(5.0f);
    const auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto cx = bounds.getCentreX();
    const auto cy = bounds.getCentreY();
    const auto angle = startAngle + pos * (endAngle - startAngle);

    // Classic analog silkscreened tick marks around knob
    const int numTicks = 11;
    for (int i = 0; i < numTicks; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
        const float ta = startAngle + t * (endAngle - startAngle);
        const float r1 = radius * 0.86f;
        const float r2 = radius * 0.99f;
        g.setColour(t <= pos ? kAccentAmber.withAlpha(0.9f) : juce::Colour(0xff64748b).withAlpha(0.55f));
        g.drawLine(cx + std::sin(ta) * r1, cy - std::cos(ta) * r1,
                   cx + std::sin(ta) * r2, cy - std::cos(ta) * r2, (i == 0 || i == 5 || i == 10) ? 2.0f : 1.2f);
    }

    // Shadow under physical knob
    const float bodyR = radius * 0.72f;
    g.setColour(juce::Colours::black.withAlpha(0.65f));
    g.fillEllipse(cx - bodyR, cy - bodyR + 4.0f, bodyR * 2.0f, bodyR * 2.0f);

    // Metallic fluted skirt ring
    juce::ColourGradient skirt(juce::Colour(0xff475161), cx - bodyR, cy - bodyR,
                               juce::Colour(0xff0f131a), cx + bodyR, cy + bodyR, false);
    g.setGradientFill(skirt);
    g.fillEllipse(cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f);
    g.setColour(juce::Colour(0xff6b778a));
    g.drawEllipse(cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.3f);

    // Satin aluminum top cap
    const float capR = bodyR * 0.74f;
    juce::ColourGradient capGrad(juce::Colour(0xffd0d6e0), cx - capR * 0.6f, cy - capR * 0.6f,
                                 juce::Colour(0xff262c38), cx + capR * 0.8f, cy + capR * 0.8f, false);
    g.setGradientFill(capGrad);
    g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

    // Recessed inner disc
    const float innerR = capR * 0.78f;
    g.setColour(juce::Colour(0xff141820));
    g.fillEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);

    // Crisp white/amber indicator notch
    juce::Path p;
    p.addRoundedRectangle(-2.0f, -bodyR * 0.90f, 4.0f, bodyR * 0.48f, 1.8f);
    p.applyTransform(juce::AffineTransform::rotation(angle).translated(cx, cy));
    g.setColour(kTextPrimary);
    g.fillPath(p);
}

void LeviathanLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& btn,
                                            bool highlighted, bool /*down*/) {
    const auto b = btn.getLocalBounds().toFloat().reduced(2.0f);
    const bool on = btn.getToggleState();

    g.setColour(on ? kAccentAmber.withAlpha(0.20f) : juce::Colour(0xff0f131a));
    g.fillRoundedRectangle(b, 6.0f);
    g.setColour(on ? kAccentAmber : (highlighted ? kTextMuted : kPanelBorder));
    g.drawRoundedRectangle(b, 6.0f, 1.5f);

    const float ledR = 4.5f;
    if (on) {
        g.setColour(kAccentAmber.withAlpha(0.38f));
        g.fillEllipse(b.getX() + 6.0f, b.getCentreY() - 8.5f, 17.0f, 17.0f);
    }
    g.setColour(on ? kAccentAmber : juce::Colour(0xff303846));
    g.fillEllipse(b.getX() + 10.0f, b.getCentreY() - ledR, ledR * 2.0f, ledR * 2.0f);

    g.setColour(on ? kTextPrimary : kTextMuted);
    g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
    g.drawText(btn.getButtonText(), b.withTrimmedLeft(26.0f), juce::Justification::centredLeft);
}

LeviathanXAudioProcessorEditor::LeviathanXAudioProcessorEditor(LeviathanXAudioProcessor& p)
    : AudioProcessorEditor(&p), processor_(p) {
    setLookAndFeel(&lnf_);

    const auto& presets = LeviathanXAudioProcessor::getFactoryPresets();
    for (size_t i = 0; i < presets.size(); ++i) {
        presetBox_.addItem(presets[i].name, static_cast<int>(i + 1));
    }
    presetBox_.setSelectedId(processor_.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox_.onChange = [this] {
        const int idx = presetBox_.getSelectedId() - 1;
        if (idx >= 0) processor_.applyPreset(idx);
    };
    addAndMakeVisible(presetBox_);

    const char* tabNames[] = {"PEDALS", "AMP", "CAB / IR", "EQ", "FX", "TUNER"};
    for (int i = 0; i < 6; ++i) {
        tabButtons_[i].setButtonText(tabNames[i]);
        tabButtons_[i].setClickingTogglesState(false);
        tabButtons_[i].onClick = [this, i] { selectTab(static_cast<Tab>(i)); };
        addAndMakeVisible(tabButtons_[i]);
    }

    setupKnob(inGain_, "in_gain", "INPUT", " dB");
    setupKnob(outGain_, "out_gain", "OUTPUT", " dB");

    ampChannelBox_.addItem("CLEAN", 1);
    ampChannelBox_.addItem("CRUNCH", 2);
    ampChannelBox_.addItem("LEAD (5150)", 3);
    ampChannelBox_.onChange = [this] { repaint(); };
    addAndMakeVisible(ampChannelBox_);
    ampChAttach_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor_.getAPVTS(), "amp_ch", ampChannelBox_);

    // Pedals
    setupToggle(gateOn_, "gate_on", "IRON GATE");
    setupKnob(gateThresh_, "gate_thresh", "THRESHOLD", " dB");
    setupToggle(pitchOn_, "pitch_on", "WHAMMY WOW");
    setupKnob(pitchSemi_, "pitch_semi", "PITCH", " st");
    setupKnob(pitchMix_, "pitch_mix", "MIX");
    setupToggle(odOn_, "od_on", "SCREAM 808");
    setupKnob(odDrive_, "od_drive", "DRIVE");
    setupKnob(odTone_, "od_tone", "TONE");
    setupKnob(odLevel_, "od_level", "LEVEL");

    // Amp
    setupKnob(ampGain_, "amp_gain", "PRE GAIN");
    setupKnob(ampBass_, "amp_bass", "LOW");
    setupKnob(ampMid_, "amp_mid", "MID");
    setupKnob(ampTreble_, "amp_treble", "HIGH");
    setupKnob(ampPresence_, "amp_presence", "PRESENCE");
    setupKnob(ampDepth_, "amp_depth", "RESONANCE");
    setupKnob(ampMaster_, "amp_master", "POST GAIN");

    // Cab & IR
    setupToggle(cabOn_, "cab_on", "BUILT-IN CAB");
    setupToggle(irOn_, "ir_on", "USE WAV IR");
    setupKnob(cabLowCut_, "cab_lowcut", "LOW CUT", " Hz");
    setupKnob(cabHighCut_, "cab_highcut", "HIGH CUT", " Hz");
    setupKnob(cabMic_, "cab_mic", "SM57 / RIBBON");

    loadIrBtn_.setColour(juce::TextButton::buttonColourId, kAccentAmber.withAlpha(0.22f));
    loadIrBtn_.setColour(juce::TextButton::textColourOffId, kAccentAmber);
    loadIrBtn_.onClick = [this] { openIRChooser(); };
    addAndMakeVisible(loadIrBtn_);

    clearIrBtn_.onClick = [this] {
        processor_.clearIR();
        irNameLabel_.setText(processor_.getIRName(), juce::dontSendNotification);
        repaint();
    };
    addAndMakeVisible(clearIrBtn_);

    irNameLabel_.setText(processor_.getIRName(), juce::dontSendNotification);
    irNameLabel_.setJustificationType(juce::Justification::centredLeft);
    irNameLabel_.setFont(juce::FontOptions(12.5f));
    irNameLabel_.setColour(juce::Label::textColourId, kTextMuted);
    addAndMakeVisible(irNameLabel_);

    // 9-band EQ
    setupToggle(eqOn_, "eq_on", "9-BAND EQ");
    const char* eqFreqs[] = {"63", "125", "250", "500", "1k", "2k", "4k", "8k", "16k"};
    for (size_t i = 0; i < 9; ++i) {
        setupKnob(eqBands_[i], "eq_" + juce::String(static_cast<int>(i)), eqFreqs[i], " dB", true);
    }

    // FX
    setupToggle(chorusOn_, "chorus_on", "CHORUS");
    setupKnob(chorusMix_, "chorus_mix", "MIX");
    setupKnob(chorusRate_, "chorus_rate", "RATE", " Hz");
    setupToggle(delayOn_, "delay_on", "DELAY");
    setupKnob(delayTime_, "delay_time", "TIME", " ms");
    setupKnob(delayFb_, "delay_fb", "FEEDBACK");
    setupKnob(delayMix_, "delay_mix", "MIX");
    setupToggle(reverbOn_, "reverb_on", "REVERB");
    setupKnob(reverbDecay_, "reverb_decay", "DECAY");
    setupKnob(reverbMix_, "reverb_mix", "MIX");

    setupToggle(tunerMute_, "tuner_mute", "MUTE WHILE TUNING");

    selectTab(Tab::Amp);
    setSize(1080, 620);
    startTimerHz(30);
}

LeviathanXAudioProcessorEditor::~LeviathanXAudioProcessorEditor() {
    stopTimer();
    setLookAndFeel(nullptr);
}

void LeviathanXAudioProcessorEditor::openIRChooser() {
    fileChooser_ = std::make_unique<juce::FileChooser>(
        "Select Cabinet Impulse Response (.wav / .aiff)",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
        "*.wav;*.aiff;*.aif"
    );
    const auto flags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
    fileChooser_->launchAsync(flags, [this](const juce::FileChooser& fc) {
        const auto file = fc.getResult();
        if (file.existsAsFile()) {
            processor_.loadIRFile(file);
            irNameLabel_.setText(processor_.getIRName(), juce::dontSendNotification);
            repaint();
        }
    });
}

void LeviathanXAudioProcessorEditor::setupKnob(KnobItem& item, const juce::String& paramId,
                                               const juce::String& text, const juce::String& suffix,
                                               bool verticalBar) {
    item.slider = std::make_unique<juce::Slider>();
    item.slider->setSliderStyle(verticalBar ? juce::Slider::LinearVertical : juce::Slider::RotaryHorizontalVerticalDrag);
    item.slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 17);
    item.slider->setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    item.slider->setColour(juce::Slider::textBoxTextColourId, kTextMuted);
    item.slider->setColour(juce::Slider::trackColourId, kAccentAmber);
    item.slider->setColour(juce::Slider::thumbColourId, kTextPrimary);
    if (suffix.isNotEmpty()) item.slider->setTextValueSuffix(suffix);
    addAndMakeVisible(*item.slider);

    item.label = std::make_unique<juce::Label>();
    item.label->setText(text, juce::dontSendNotification);
    item.label->setJustificationType(juce::Justification::centred);
    item.label->setFont(juce::FontOptions(11.0f, juce::Font::bold));
    item.label->setColour(juce::Label::textColourId, kTextPrimary);
    addAndMakeVisible(*item.label);

    item.attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor_.getAPVTS(), paramId, *item.slider);
}

void LeviathanXAudioProcessorEditor::setupToggle(ToggleItem& item, const juce::String& paramId,
                                                 const juce::String& text) {
    item.button = std::make_unique<juce::ToggleButton>(text);
    item.button->onClick = [this] { repaint(); };
    addAndMakeVisible(*item.button);
    item.attach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor_.getAPVTS(), paramId, *item.button);
}

void LeviathanXAudioProcessorEditor::selectTab(Tab tab) {
    activeTab_ = tab;
    for (int i = 0; i < 6; ++i) {
        const bool isActive = (static_cast<int>(tab) == i);
        const auto activeCol = (i == 5) ? kAccentCyan : kAccentAmber;
        tabButtons_[i].setColour(juce::TextButton::buttonColourId,
                                 isActive ? activeCol : juce::Colour(0xff161b24));
        tabButtons_[i].setColour(juce::TextButton::textColourOffId,
                                 isActive ? kBgDark : kTextMuted);
    }

    auto setVis = [](KnobItem& k, bool v) {
        if (k.slider) k.slider->setVisible(v);
        if (k.label)  k.label->setVisible(v);
    };
    auto setTog = [](ToggleItem& t, bool v) {
        if (t.button) t.button->setVisible(v);
    };

    const bool p = (tab == Tab::Pedals);
    setTog(gateOn_, p); setVis(gateThresh_, p);
    setTog(pitchOn_, p); setVis(pitchSemi_, p); setVis(pitchMix_, p);
    setTog(odOn_, p); setVis(odDrive_, p); setVis(odTone_, p); setVis(odLevel_, p);

    const bool a = (tab == Tab::Amp);
    ampChannelBox_.setVisible(a);
    setVis(ampGain_, a); setVis(ampBass_, a); setVis(ampMid_, a); setVis(ampTreble_, a);
    setVis(ampPresence_, a); setVis(ampDepth_, a); setVis(ampMaster_, a);

    const bool c = (tab == Tab::Cab);
    setTog(cabOn_, c); setTog(irOn_, c);
    setVis(cabLowCut_, c); setVis(cabHighCut_, c); setVis(cabMic_, c);
    loadIrBtn_.setVisible(c);
    clearIrBtn_.setVisible(c);
    irNameLabel_.setVisible(c);

    const bool e = (tab == Tab::Eq);
    setTog(eqOn_, e);
    for (auto& b : eqBands_) setVis(b, e);

    const bool f = (tab == Tab::Fx);
    setTog(chorusOn_, f); setVis(chorusMix_, f); setVis(chorusRate_, f);
    setTog(delayOn_, f); setVis(delayTime_, f); setVis(delayFb_, f); setVis(delayMix_, f);
    setTog(reverbOn_, f); setVis(reverbDecay_, f); setVis(reverbMix_, f);

    const bool t = (tab == Tab::Tuner);
    setTog(tunerMute_, t);

    repaint();
}

void LeviathanXAudioProcessorEditor::timerCallback() {
    meterIn_ = meterIn_ * 0.80f + processor_.getInputLevel() * 0.20f;
    meterOut_ = meterOut_ * 0.80f + processor_.getOutputLevel() * 0.20f;
    const float rawFreq = processor_.getDetectedFreqHz();
    if (rawFreq > 40.0f) {
        smoothedFreq_ = (smoothedFreq_ < 1.0f) ? rawFreq : (smoothedFreq_ * 0.72f + rawFreq * 0.28f);
    } else {
        smoothedFreq_ *= 0.85f;
        if (smoothedFreq_ < 20.0f) smoothedFreq_ = 0.0f;
    }

    if (activeTab_ == Tab::Tuner) {
        repaint(28, 92, getWidth() - 56, 440);
    } else if (activeTab_ == Tab::Amp) {
        // Subtle pulsing vacuum tubes
        repaint(60, 120, getWidth() - 120, 120);
    }
    repaint(0, 540, getWidth(), 80);
}

void LeviathanXAudioProcessorEditor::drawAmpFaceplate(juce::Graphics& g, juce::Rectangle<float> area) {
    // Top carrying leather handle
    const float handleW = 240.0f;
    g.setColour(juce::Colour(0xff14171d));
    g.fillRoundedRectangle(area.getCentreX() - handleW * 0.5f, area.getY() - 10.0f, handleW, 14.0f, 7.0f);
    g.setColour(juce::Colour(0xff3c4452));
    g.fillRoundedRectangle(area.getCentreX() - handleW * 0.5f - 10.0f, area.getY() - 10.0f, 20.0f, 16.0f, 4.0f);
    g.fillRoundedRectangle(area.getCentreX() + handleW * 0.5f - 10.0f, area.getY() - 10.0f, 20.0f, 16.0f, 4.0f);

    // Outer Tolex leather head enclosure
    g.setColour(juce::Colour(0xff101318));
    g.fillRoundedRectangle(area, 16.0f);
    g.setColour(juce::Colour(0xff2c3340));
    g.drawRoundedRectangle(area, 16.0f, 2.5f);

    // Corner metal protectors
    g.setColour(juce::Colour(0xff1f242e));
    g.fillRoundedRectangle(area.getX(), area.getY(), 26.0f, 26.0f, 6.0f);
    g.fillRoundedRectangle(area.getRight() - 26.0f, area.getY(), 26.0f, 26.0f, 6.0f);
    g.fillRoundedRectangle(area.getX(), area.getBottom() - 26.0f, 26.0f, 26.0f, 6.0f);
    g.fillRoundedRectangle(area.getRight() - 26.0f, area.getBottom() - 26.0f, 26.0f, 26.0f, 6.0f);

    // Open-back style window with 4 glowing vacuum tubes behind metal mesh
    const auto grill = area.reduced(30.0f, 22.0f).withHeight(148.0f);
    juce::ColourGradient cav(juce::Colour(0xff090706), grill.getX(), grill.getY(),
                             juce::Colour(0xff1c120d), grill.getX(), grill.getBottom(), false);
    g.setGradientFill(cav);
    g.fillRoundedRectangle(grill, 10.0f);

    const float tubeGlow = juce::jlimit(0.0f, 1.0f, meterOut_ * 1.4f);
    for (int i = 0; i < 4; ++i) {
        const float tx = grill.getX() + 140.0f + static_cast<float>(i) * 86.0f;
        drawVacuumTube(g, tx, grill.getCentreY() + 8.0f, 34.0f, 92.0f, tubeGlow);
    }
    for (int i = 0; i < 4; ++i) {
        const float tx = grill.getRight() - 140.0f - static_cast<float>(i) * 86.0f;
        drawVacuumTube(g, tx, grill.getCentreY() + 8.0f, 34.0f, 92.0f, tubeGlow);
    }

    // Diagonal diamond metal grill mesh overlay
    g.setColour(juce::Colour(0xff1a1f28).withAlpha(0.70f));
    for (float x = grill.getX(); x < grill.getRight() + 80.0f; x += 24.0f) {
        g.drawLine(x, grill.getY(), x - 80.0f, grill.getBottom(), 2.0f);
    }
    for (float x = grill.getX() - 80.0f; x < grill.getRight(); x += 24.0f) {
        g.drawLine(x, grill.getY(), x + 80.0f, grill.getBottom(), 2.0f);
    }
    g.setColour(juce::Colour(0xff374151));
    g.drawRoundedRectangle(grill, 10.0f, 2.5f);

    // Classic chrome-bordered 5150-style emblem in the center of the grille
    const auto badge = grill.withSizeKeepingCentre(296.0f, 52.0f);
    g.setColour(juce::Colour(0xff0b0d12));
    g.fillRoundedRectangle(badge, 6.0f);
    g.setColour(juce::Colour(0xffcbd5e1));
    g.drawRoundedRectangle(badge, 6.0f, 2.0f);
    g.setColour(kTextPrimary);
    g.setFont(juce::FontOptions(25.0f, juce::Font::bold));
    g.drawText("LEVIATHAN 5150-X", badge, juce::Justification::centred);

    // Brushed aluminum control faceplate (lower half)
    const auto panel = area.reduced(30.0f, 0.0f).withTop(grill.getBottom() + 14.0f).withBottom(area.getBottom() - 24.0f);
    juce::ColourGradient metal(juce::Colour(0xff2e3542), panel.getX(), panel.getY(),
                               juce::Colour(0xff181c24), panel.getX(), panel.getBottom(), false);
    g.setGradientFill(metal);
    g.fillRoundedRectangle(panel, 10.0f);
    g.setColour(juce::Colour(0xff64748b));
    g.drawRoundedRectangle(panel, 10.0f, 1.8f);

    // Subtle horizontal brushed metal lines
    g.setColour(juce::Colours::white.withAlpha(0.03f));
    for (float y = panel.getY() + 6.0f; y < panel.getBottom() - 6.0f; y += 4.0f) {
        g.drawHorizontalLine(static_cast<int>(y), panel.getX() + 4.0f, panel.getRight() - 4.0f);
    }

    drawScrew(g, panel.getX() + 16.0f, panel.getY() + 16.0f);
    drawScrew(g, panel.getRight() - 16.0f, panel.getY() + 16.0f);
    drawScrew(g, panel.getX() + 16.0f, panel.getBottom() - 16.0f);
    drawScrew(g, panel.getRight() - 16.0f, panel.getBottom() - 16.0f);

    // Decorative Power / Standby rocker switches on left side of faceplate
    const float swX = panel.getX() + 54.0f;
    const float swY = panel.getY() + 26.0f;
    g.setColour(juce::Colour(0xff0b0d12));
    g.fillRoundedRectangle(swX, swY, 22.0f, 34.0f, 4.0f);
    g.fillRoundedRectangle(swX + 34.0f, swY, 22.0f, 34.0f, 4.0f);
    g.setColour(kAccentRed.darker(0.2f));
    g.fillRoundedRectangle(swX + 2.0f, swY + 2.0f, 18.0f, 16.0f, 3.0f);
    g.setColour(juce::Colour(0xff475569));
    g.fillRoundedRectangle(swX + 36.0f, swY + 2.0f, 18.0f, 16.0f, 3.0f);
    g.setColour(kTextMuted);
    g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
    g.drawText("PWR", juce::Rectangle<float>(swX - 6.0f, swY + 35.0f, 34.0f, 12.0f), juce::Justification::centred);
    g.drawText("STBY", juce::Rectangle<float>(swX + 28.0f, swY + 35.0f, 34.0f, 12.0f), juce::Justification::centred);

    // Faceted ruby/amber/cyan jewel pilot light on right side
    const int ch = ampChannelBox_.getSelectedId(); // 1=Clean, 2=Crunch, 3=Lead
    const auto jewelCol = (ch == 1) ? kAccentCyan : (ch == 2 ? kAccentAmber : kAccentRed);
    const float jx = panel.getRight() - 78.0f;
    const float jy = panel.getY() + 38.0f;
    g.setColour(jewelCol.withAlpha(0.32f));
    g.fillEllipse(jx - 26.0f, jy - 26.0f, 52.0f, 52.0f);
    g.setColour(juce::Colour(0xff94a3b8));
    g.fillEllipse(jx - 14.0f, jy - 14.0f, 28.0f, 28.0f);
    g.setColour(jewelCol);
    g.fillEllipse(jx - 11.0f, jy - 11.0f, 22.0f, 22.0f);
    g.setColour(juce::Colours::white.withAlpha(0.75f));
    g.fillEllipse(jx - 4.5f, jy - 5.5f, 7.0f, 7.0f);
    g.setColour(kTextPrimary);
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    g.drawText(ch == 1 ? "CLEAN" : (ch == 2 ? "CRUNCH" : "LEAD"),
               juce::Rectangle<float>(jx - 32.0f, jy + 16.0f, 64.0f, 14.0f), juce::Justification::centred);
}

void LeviathanXAudioProcessorEditor::drawPedalBoards(juce::Graphics& g, juce::Rectangle<float> area) {
    // Dark wooden/metal pedalboard deck underneath
    g.setColour(juce::Colour(0xff0b0d11));
    g.fillRoundedRectangle(area, 12.0f);
    g.setColour(juce::Colour(0xff1e2430));
    for (float y = area.getY() + 26.0f; y < area.getBottom() - 20.0f; y += 64.0f) {
        g.fillRoundedRectangle(area.getX() + 14.0f, y, area.getWidth() - 28.0f, 22.0f, 4.0f);
    }

    // Patch cables linking Gate -> WOW Pitch -> Scream 808
    drawPatchCable(g, area.getX() + 286.0f, area.getCentreY() - 36.0f, area.getX() + 340.0f, area.getCentreY() - 36.0f);
    drawPatchCable(g, area.getX() + 648.0f, area.getCentreY() - 36.0f, area.getX() + 700.0f, area.getCentreY() - 36.0f);

    struct PedalSpec {
        const char* brand;
        const char* model;
        juce::Colour bodyTop;
        juce::Colour bodyBot;
        juce::Colour accent;
        float x;
        float w;
        bool on;
    };

    const PedalSpec pedals[3] = {
        {"LEVIATHAN", "IRON GATE", juce::Colour(0xff475569), juce::Colour(0xff1e293b), kAccentCyan,
         area.getX() + 48.0f, 238.0f, gateOn_.button && gateOn_.button->getToggleState()},
        {"LEVIATHAN", "WHAMMY WOW", juce::Colour(0xffb91c1c), juce::Colour(0xff5c0b0b), kAccentRed,
         area.getX() + 340.0f, 308.0f, pitchOn_.button && pitchOn_.button->getToggleState()},
        {"LEVIATHAN", "SCREAM 808", juce::Colour(0xff15803d), juce::Colour(0xff0b3d1e), kAccentGreen,
         area.getX() + 700.0f, 286.0f, odOn_.button && odOn_.button->getToggleState()}
    };

    for (int i = 0; i < 3; ++i) {
        const auto& pd = pedals[i];
        const juce::Rectangle<float> r(pd.x, area.getY() + 22.0f, pd.w, area.getHeight() - 44.0f);

        // Heavy pedal drop shadow on pedalboard
        g.setColour(juce::Colours::black.withAlpha(0.70f));
        g.fillRoundedRectangle(r.translated(5.0f, 9.0f), 14.0f);

        // Glossy die-cast aluminum enclosure
        juce::ColourGradient enc(pd.bodyTop, r.getX(), r.getY(), pd.bodyBot, r.getX(), r.getBottom(), false);
        g.setGradientFill(enc);
        g.fillRoundedRectangle(r, 14.0f);
        g.setColour(pd.bodyTop.brighter(0.35f));
        g.drawRoundedRectangle(r, 14.0f, 2.0f);

        // Top gloss bevel
        g.setColour(juce::Colours::white.withAlpha(0.10f));
        g.fillRoundedRectangle(r.reduced(6.0f).withHeight(18.0f), 8.0f);

        drawScrew(g, r.getX() + 14.0f, r.getY() + 14.0f, 4.5f);
        drawScrew(g, r.getRight() - 14.0f, r.getY() + 14.0f, 4.5f);
        drawScrew(g, r.getX() + 14.0f, r.getBottom() - 14.0f, 4.5f);
        drawScrew(g, r.getRight() - 14.0f, r.getBottom() - 14.0f, 4.5f);

        // Rubberized stomp pad around bottom footswitch
        const juce::Rectangle<float> pad(r.getX() + 20.0f, r.getBottom() - 122.0f, r.getWidth() - 40.0f, 98.0f);
        g.setColour(juce::Colour(0xff0b0d11).withAlpha(0.62f));
        g.fillRoundedRectangle(pad, 10.0f);
        g.setColour(juce::Colour(0xff2c3340));
        g.drawRoundedRectangle(pad, 10.0f, 1.2f);
        // Tread ridges on the rubber pad
        for (float ry = pad.getY() + 10.0f; ry < pad.getBottom() - 10.0f; ry += 12.0f) {
            g.setColour(juce::Colours::white.withAlpha(0.05f));
            g.drawHorizontalLine(static_cast<int>(ry), pad.getX() + 12.0f, pad.getRight() - 12.0f);
        }

        // Pedal branding & model name
        g.setColour(juce::Colours::white.withAlpha(0.75f));
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText(pd.brand, juce::Rectangle<float>(r.getX(), r.getY() + 24.0f, r.getWidth(), 14.0f), juce::Justification::centred);
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(18.0f, juce::Font::bold));
        g.drawText(pd.model, juce::Rectangle<float>(r.getX(), r.getBottom() - 44.0f, r.getWidth(), 24.0f), juce::Justification::centred);

        // Realistic chrome footswitch + LED jewel
        drawStompSwitch(g, r.getCentreX(), r.getBottom() - 68.0f, pd.on, pd.accent);
    }
}

void LeviathanXAudioProcessorEditor::drawCabVisual(juce::Graphics& g, juce::Rectangle<float> area) {
    g.setColour(kPanelDark);
    g.fillRoundedRectangle(area, 14.0f);
    g.setColour(kPanelBorder);
    g.drawRoundedRectangle(area, 14.0f, 1.5f);

    const juce::Rectangle<float> cabBox(area.getX() + 38.0f, area.getY() + 34.0f, 320.0f, area.getHeight() - 68.0f);
    g.setColour(juce::Colour(0xff0a0c10));
    g.fillRoundedRectangle(cabBox, 12.0f);
    g.setColour(juce::Colour(0xff2c3442));
    g.drawRoundedRectangle(cabBox, 12.0f, 2.0f);
    drawSpeakerCone(g, cabBox.getX() + 92.0f, cabBox.getY() + 100.0f, 64.0f);
    drawSpeakerCone(g, cabBox.getRight() - 92.0f, cabBox.getY() + 100.0f, 64.0f);
    drawSpeakerCone(g, cabBox.getX() + 92.0f, cabBox.getBottom() - 100.0f, 64.0f);
    drawSpeakerCone(g, cabBox.getRight() - 92.0f, cabBox.getBottom() - 100.0f, 64.0f);

    const juce::Rectangle<float> irBox(area.getX() + 392.0f, area.getY() + 34.0f, area.getWidth() - 428.0f, 126.0f);
    g.setColour(juce::Colour(0xff0f131a));
    g.fillRoundedRectangle(irBox, 10.0f);
    g.setColour(processor_.isIRLoaded() ? kAccentGreen.withAlpha(0.75f) : kPanelBorder);
    g.drawRoundedRectangle(irBox, 10.0f, 1.5f);
    g.setColour(kTextPrimary);
    g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    g.drawText("IMPULSE RESPONSE (.WAV / .AIFF)",
               juce::Rectangle<float>(irBox.getX() + 18.0f, irBox.getY() + 12.0f, 340.0f, 20.0f),
               juce::Justification::centredLeft);
}

void LeviathanXAudioProcessorEditor::drawEqRack(juce::Graphics& g, juce::Rectangle<float> area) {
    g.setColour(kPanelDark);
    g.fillRoundedRectangle(area, 14.0f);
    g.setColour(kPanelBorder);
    g.drawRoundedRectangle(area, 14.0f, 1.5f);
    const float zeroY = area.getY() + 226.0f;
    g.setColour(kAccentAmber.withAlpha(0.28f));
    g.drawLine(area.getX() + 56.0f, zeroY, area.getRight() - 56.0f, zeroY, 1.5f);
}

void LeviathanXAudioProcessorEditor::drawFxRacks(juce::Graphics& g, juce::Rectangle<float> area) {
    const float xs[3] = {area.getX() + 28.0f, area.getX() + 332.0f, area.getX() + 706.0f};
    const float ws[3] = {276.0f, 348.0f, 288.0f};
    for (int i = 0; i < 3; ++i) {
        const juce::Rectangle<float> r(xs[i], area.getY() + 34.0f, ws[i], area.getHeight() - 68.0f);
        g.setColour(kPanelDark);
        g.fillRoundedRectangle(r, 12.0f);
        g.setColour(kPanelBorder);
        g.drawRoundedRectangle(r, 12.0f, 1.5f);
    }
}

void LeviathanXAudioProcessorEditor::drawTunerDisplay(juce::Graphics& g, juce::Rectangle<float> area) {
    g.setColour(juce::Colour(0xff0d1016));
    g.fillRoundedRectangle(area, 14.0f);
    g.setColour(kPanelBorder);
    g.drawRoundedRectangle(area, 14.0f, 1.5f);

    static const char* kNotes[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

    juce::String noteStr = "--";
    juce::String freqStr = "0.0 Hz";
    float cents = 0.0f;
    bool active = false;
    bool inTune = false;

    if (smoothedFreq_ > 45.0f && smoothedFreq_ < 1100.0f) {
        active = true;
        const float midi = 69.0f + 12.0f * std::log2(smoothedFreq_ / 440.0f);
        const int nearest = static_cast<int>(std::round(midi));
        cents = (midi - static_cast<float>(nearest)) * 100.0f;
        const int noteIdx = ((nearest % 12) + 12) % 12;
        const int octave = (nearest / 12) - 1;
        noteStr = juce::String(kNotes[noteIdx]) + juce::String(octave);
        freqStr = juce::String(smoothedFreq_, 1) + " Hz";
        inTune = std::abs(cents) <= 4.0f;
    }

    const auto mainCol = !active ? kTextMuted : (inTune ? kAccentGreen : (cents > 0.0f ? kAccentAmber : kAccentCyan));

    g.setColour(mainCol);
    g.setFont(juce::FontOptions(116.0f, juce::Font::bold));
    g.drawText(noteStr, juce::Rectangle<float>(area.getX(), area.getY() + 48.0f, area.getWidth(), 126.0f),
               juce::Justification::centred);

    g.setColour(kTextMuted);
    g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    g.drawText(freqStr, juce::Rectangle<float>(area.getX(), area.getY() + 178.0f, area.getWidth(), 28.0f),
               juce::Justification::centred);

    const float barW = 640.0f;
    const float barH = 22.0f;
    const float barX = area.getCentreX() - barW * 0.5f;
    const float barY = area.getY() + 240.0f;

    g.setColour(juce::Colour(0xff171d27));
    g.fillRoundedRectangle(barX, barY, barW, barH, 8.0f);
    g.setColour(kAccentGreen.withAlpha(0.28f));
    g.fillRect(area.getCentreX() - 24.0f, barY, 48.0f, barH);
    g.setColour(kAccentGreen);
    g.drawLine(area.getCentreX(), barY - 8.0f, area.getCentreX(), barY + barH + 8.0f, 2.5f);

    if (active) {
        const float norm = juce::jlimit(-1.0f, 1.0f, cents / 50.0f);
        const float needleX = area.getCentreX() + norm * (barW * 0.48f);
        g.setColour(mainCol.withAlpha(0.35f));
        g.fillRoundedRectangle(needleX - 10.0f, barY - 8.0f, 20.0f, barH + 16.0f, 6.0f);
        g.setColour(mainCol);
        g.fillRoundedRectangle(needleX - 4.0f, barY - 6.0f, 8.0f, barH + 12.0f, 4.0f);
    }

    g.setColour(kTextMuted);
    g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    g.drawText("-50", static_cast<int>(barX - 46), static_cast<int>(barY), 40, 22, juce::Justification::centredRight);
    g.drawText("+50", static_cast<int>(barX + barW + 6), static_cast<int>(barY), 40, 22, juce::Justification::centredLeft);

    if (active) {
        const juce::String status = inTune ? "IN TUNE" : (cents > 0 ? "SHARP (TUNE DOWN)" : "FLAT (TUNE UP)");
        g.setColour(mainCol);
        g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
        g.drawText(status + "  (" + juce::String(cents, 1) + " ct)",
                   juce::Rectangle<float>(area.getX(), barY + 42.0f, area.getWidth(), 24.0f),
                   juce::Justification::centred);
    }
}

void LeviathanXAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(kBgDark);

    juce::ColourGradient hdr(juce::Colour(0xff181d26), 0.0f, 0.0f,
                             juce::Colour(0xff10141b), 0.0f, 70.0f, false);
    g.setGradientFill(hdr);
    g.fillRect(0, 0, getWidth(), 70);
    g.setColour(kPanelBorder);
    g.drawLine(0.0f, 70.0f, static_cast<float>(getWidth()), 70.0f, 1.5f);

    g.setColour(kTextPrimary);
    g.setFont(juce::FontOptions(24.0f, juce::Font::bold));
    g.drawText("LEVIATHAN X", 24, 13, 210, 28, juce::Justification::centredLeft);
    g.setColour(kAccentAmber);
    g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    g.drawText("GOJIRA METAL SUITE  v3.0", 25, 41, 210, 14, juce::Justification::centredLeft);

    const juce::Rectangle<float> center(28.0f, 92.0f, static_cast<float>(getWidth() - 56), 432.0f);
    switch (activeTab_) {
        case Tab::Pedals: drawPedalBoards(g, center); break;
        case Tab::Amp:    drawAmpFaceplate(g, center); break;
        case Tab::Cab:    drawCabVisual(g, center); break;
        case Tab::Eq:     drawEqRack(g, center); break;
        case Tab::Fx:     drawFxRacks(g, center); break;
        case Tab::Tuner:  drawTunerDisplay(g, center); break;
    }

    const juce::Rectangle<float> footer(28.0f, 544.0f, static_cast<float>(getWidth() - 56), 56.0f);
    g.setColour(kPanelDark);
    g.fillRoundedRectangle(footer, 10.0f);
    g.setColour(kPanelBorder);
    g.drawRoundedRectangle(footer, 10.0f, 1.0f);

    auto drawMeter = [&](const juce::String& label, float level, float xPos) {
        g.setColour(kTextMuted);
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        g.drawText(label, static_cast<int>(xPos), 554, 42, 36, juce::Justification::centredLeft);
        const float barX = xPos + 44.0f;
        const float barW = 260.0f;
        g.setColour(juce::Colour(0xff090b0f));
        g.fillRoundedRectangle(barX, 566.0f, barW, 12.0f, 4.0f);
        const float clamped = juce::jlimit(0.0f, 1.0f, level);
        g.setColour(clamped > 0.92f ? kAccentRed : kAccentCyan);
        g.fillRoundedRectangle(barX, 566.0f, barW * clamped, 12.0f, 4.0f);
    };
    drawMeter("IN", meterIn_, 235.0f);
    drawMeter("OUT", meterOut_, 575.0f);
}

void LeviathanXAudioProcessorEditor::resized() {
    presetBox_.setBounds(794, 19, 258, 32);

    const int tabStartX = 240;
    for (int i = 0; i < 6; ++i) {
        tabButtons_[i].setBounds(tabStartX + i * 90, 19, 82, 32);
    }

    auto placeKnob = [](KnobItem& k, int x, int y, int w = 112, int h = 114) {
        if (k.label)  k.label->setBounds(x, y, w, 17);
        if (k.slider) k.slider->setBounds(x, y + 18, w, h);
    };

    if (inGain_.label)   inGain_.label->setBounds(44, 550, 62, 16);
    if (inGain_.slider)  inGain_.slider->setBounds(106, 546, 62, 50);
    if (outGain_.label)  outGain_.label->setBounds(912, 550, 68, 16);
    if (outGain_.slider) outGain_.slider->setBounds(980, 546, 62, 50);

    // Pedals tab (aligned inside each analog stompbox chassis!)
    if (gateOn_.button) gateOn_.button->setBounds(112, 158, 166, 28);
    placeKnob(gateThresh_, 132, 208, 124, 128);

    if (pitchOn_.button) pitchOn_.button->setBounds(432, 158, 180, 28);
    placeKnob(pitchSemi_, 400, 212, 114, 118);
    placeKnob(pitchMix_, 530, 212, 114, 118);

    if (odOn_.button) odOn_.button->setBounds(782, 158, 178, 28);
    placeKnob(odDrive_, 738, 216, 86, 108);
    placeKnob(odTone_, 828, 216, 86, 108);
    placeKnob(odLevel_, 918, 216, 86, 108);

    // Amp tab (positioned cleanly inside the brushed metal faceplate)
    ampChannelBox_.setBounds(450, 294, 180, 30);
    const int ampY = 344;
    const int ampStartX = 96;
    const int ampStep = 130;
    placeKnob(ampGain_,     ampStartX + ampStep * 0, ampY, 108, 114);
    placeKnob(ampBass_,     ampStartX + ampStep * 1, ampY, 108, 114);
    placeKnob(ampMid_,      ampStartX + ampStep * 2, ampY, 108, 114);
    placeKnob(ampTreble_,   ampStartX + ampStep * 3, ampY, 108, 114);
    placeKnob(ampPresence_, ampStartX + ampStep * 4, ampY, 108, 114);
    placeKnob(ampDepth_,    ampStartX + ampStep * 5, ampY, 108, 114);
    placeKnob(ampMaster_,   ampStartX + ampStep * 6, ampY, 108, 114);

    // Cab & IR tab
    if (cabOn_.button) cabOn_.button->setBounds(438, 212, 166, 32);
    if (irOn_.button)  irOn_.button->setBounds(618, 212, 166, 32);
    loadIrBtn_.setBounds(438, 164, 158, 34);
    clearIrBtn_.setBounds(606, 164, 86, 34);
    irNameLabel_.setBounds(704, 164, 290, 34);
    placeKnob(cabLowCut_, 446, 300, 134, 134);
    placeKnob(cabMic_, 638, 300, 134, 134);
    placeKnob(cabHighCut_, 830, 300, 134, 134);

    // EQ tab
    if (eqOn_.button) eqOn_.button->setBounds(450, 118, 180, 32);
    const int eqStartX = 104;
    const int eqStep = 98;
    for (size_t i = 0; i < 9; ++i) {
        placeKnob(eqBands_[i], eqStartX + static_cast<int>(i) * eqStep, 174, 72, 290);
    }

    // FX tab
    if (chorusOn_.button) chorusOn_.button->setBounds(100, 154, 180, 32);
    placeKnob(chorusMix_, 74, 240, 108, 120);
    placeKnob(chorusRate_, 198, 240, 108, 120);

    if (delayOn_.button) delayOn_.button->setBounds(444, 154, 180, 32);
    placeKnob(delayTime_, 368, 240, 104, 120);
    placeKnob(delayFb_, 482, 240, 104, 120);
    placeKnob(delayMix_, 596, 240, 104, 120);

    if (reverbOn_.button) reverbOn_.button->setBounds(784, 154, 180, 32);
    placeKnob(reverbDecay_, 756, 240, 108, 120);
    placeKnob(reverbMix_, 882, 240, 108, 120);

    // Tuner tab
    if (tunerMute_.button) tunerMute_.button->setBounds(436, 444, 208, 36);
}
