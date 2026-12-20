#include "PluginEditor.h"

namespace {
const juce::Colour kBgDark      = juce::Colour(0xff0e1116);
const juce::Colour kPanelDark   = juce::Colour(0xff171c24);
const juce::Colour kPanelBorder = juce::Colour(0xff2c3545);
const juce::Colour kAccentAmber = juce::Colour(0xfff59e0b);
const juce::Colour kAccentCyan  = juce::Colour(0xff38bdf8);
const juce::Colour kTextPrimary = juce::Colour(0xffe6edf3);
const juce::Colour kTextMuted   = juce::Colour(0xff8b949e);
} // namespace

LeviathanLookAndFeel::LeviathanLookAndFeel() {
    setColour(juce::ComboBox::backgroundColourId, kPanelDark);
    setColour(juce::ComboBox::textColourId, kTextPrimary);
    setColour(juce::ComboBox::outlineColourId, kPanelBorder);
    setColour(juce::PopupMenu::backgroundColourId, kPanelDark);
    setColour(juce::PopupMenu::textColourId, kTextPrimary);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, kAccentAmber.withAlpha(0.25f));
}

void LeviathanLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                            float pos, float startAngle, float endAngle, juce::Slider&) {
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height)).reduced(6.0f);
    const auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto cx = bounds.getCentreX();
    const auto cy = bounds.getCentreY();
    const auto angle = startAngle + pos * (endAngle - startAngle);

    // Outer track
    juce::Path bgArc;
    bgArc.addCentredArc(cx, cy, radius, radius, 0.0f, startAngle, endAngle, true);
    g.setColour(juce::Colour(0xff252d3a));
    g.strokePath(bgArc, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active amber arc
    juce::Path valArc;
    valArc.addCentredArc(cx, cy, radius, radius, 0.0f, startAngle, angle, true);
    g.setColour(kAccentAmber);
    g.strokePath(valArc, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Knob body
    const float bodyR = radius * 0.72f;
    juce::ColourGradient grad(juce::Colour(0xff2e3746), cx - bodyR, cy - bodyR,
                              juce::Colour(0xff10141a), cx + bodyR, cy + bodyR, false);
    g.setGradientFill(grad);
    g.fillEllipse(cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f);
    g.setColour(juce::Colour(0xff3c4658));
    g.drawEllipse(cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.5f);

    // Pointer indicator
    juce::Path p;
    p.addRoundedRectangle(-2.0f, -bodyR * 0.85f, 4.0f, bodyR * 0.42f, 2.0f);
    p.applyTransform(juce::AffineTransform::rotation(angle).translated(cx, cy));
    g.setColour(kTextPrimary);
    g.fillPath(p);
}

void LeviathanLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& btn,
                                            bool highlighted, bool /*down*/) {
    const auto b = btn.getLocalBounds().toFloat().reduced(2.0f);
    const bool on = btn.getToggleState();

    g.setColour(on ? kAccentAmber.withAlpha(0.18f) : kPanelDark);
    g.fillRoundedRectangle(b, 6.0f);
    g.setColour(on ? kAccentAmber : (highlighted ? kTextMuted : kPanelBorder));
    g.drawRoundedRectangle(b, 6.0f, 1.5f);

    // LED indicator dot
    const float ledR = 4.5f;
    g.setColour(on ? kAccentAmber : juce::Colour(0xff30363d));
    g.fillEllipse(b.getX() + 10.0f, b.getCentreY() - ledR, ledR * 2.0f, ledR * 2.0f);

    g.setColour(on ? kTextPrimary : kTextMuted);
    g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    g.drawText(btn.getButtonText(), b.withTrimmedLeft(24.0f), juce::Justification::centredLeft);
}

LeviathanXAudioProcessorEditor::LeviathanXAudioProcessorEditor(LeviathanXAudioProcessor& p)
    : AudioProcessorEditor(&p), processor_(p) {
    setLookAndFeel(&lnf_);
    

    // Preset selector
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

    // Section tabs
    const char* tabNames[] = {"PEDALS", "AMP", "CAB", "EQ", "FX"};
    for (int i = 0; i < 5; ++i) {
        tabButtons_[i].setButtonText(tabNames[i]);
        tabButtons_[i].setClickingTogglesState(false);
        tabButtons_[i].onClick = [this, i] { selectTab(static_cast<Tab>(i)); };
        addAndMakeVisible(tabButtons_[i]);
    }

    // Input/Output gain knobs (always visible)
    setupKnob(inGain_, "in_gain", "INPUT", " dB");
    setupKnob(outGain_, "out_gain", "OUTPUT", " dB");

    // Amp channel selector
    ampChannelBox_.addItem("CLEAN", 1);
    ampChannelBox_.addItem("CRUNCH", 2);
    ampChannelBox_.addItem("LEAD (5150)", 3);
    addAndMakeVisible(ampChannelBox_);
    ampChAttach_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor_.getAPVTS(), "amp_ch", ampChannelBox_);

    // Pedals
    setupToggle(gateOn_, "gate_on", "NOISE GATE");
    setupKnob(gateThresh_, "gate_thresh", "THRESHOLD", " dB");
    setupToggle(pitchOn_, "pitch_on", "WOW PITCH");
    setupKnob(pitchSemi_, "pitch_semi", "SEMITONES", " st");
    setupKnob(pitchMix_, "pitch_mix", "MIX");
    setupToggle(odOn_, "od_on", "OVERDRIVE");
    setupKnob(odDrive_, "od_drive", "DRIVE");
    setupKnob(odTone_, "od_tone", "TONE");
    setupKnob(odLevel_, "od_level", "LEVEL");

    // Amp
    setupKnob(ampGain_, "amp_gain", "GAIN");
    setupKnob(ampBass_, "amp_bass", "BASS");
    setupKnob(ampMid_, "amp_mid", "MID");
    setupKnob(ampTreble_, "amp_treble", "TREBLE");
    setupKnob(ampPresence_, "amp_presence", "PRESENCE");
    setupKnob(ampDepth_, "amp_depth", "DEPTH");
    setupKnob(ampMaster_, "amp_master", "MASTER");

    // Cab
    setupToggle(cabOn_, "cab_on", "4x12 V30 CAB");
    setupKnob(cabLowCut_, "cab_lowcut", "LOW CUT", " Hz");
    setupKnob(cabHighCut_, "cab_highcut", "HIGH CUT", " Hz");
    setupKnob(cabMic_, "cab_mic", "SM57 / RIBBON");

    // 9-band EQ
    setupToggle(eqOn_, "eq_on", "9-BAND EQ");
    const char* eqFreqs[] = {"63", "125", "250", "500", "1k", "2k", "4k", "8k", "16k"};
    for (size_t i = 0; i < 9; ++i) {
        setupKnob(eqBands_[i], "eq_" + juce::String(static_cast<int>(i)), eqFreqs[i], " dB", true);
    }

    // Post FX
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

    selectTab(Tab::Amp);
        setSize(1020, 560);
    startTimerHz(30);
}

LeviathanXAudioProcessorEditor::~LeviathanXAudioProcessorEditor() {
    stopTimer();
    setLookAndFeel(nullptr);
}

void LeviathanXAudioProcessorEditor::setupKnob(KnobItem& item, const juce::String& paramId,
                                               const juce::String& text, const juce::String& suffix,
                                               bool verticalBar) {
    item.slider = std::make_unique<juce::Slider>();
    item.slider->setSliderStyle(verticalBar ? juce::Slider::LinearVertical : juce::Slider::RotaryHorizontalVerticalDrag);
    item.slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 18);
    item.slider->setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    item.slider->setColour(juce::Slider::textBoxTextColourId, kTextMuted);
    item.slider->setColour(juce::Slider::trackColourId, kAccentAmber);
    item.slider->setColour(juce::Slider::thumbColourId, kTextPrimary);
    if (suffix.isNotEmpty()) item.slider->setTextValueSuffix(suffix);
    addAndMakeVisible(*item.slider);

    item.label = std::make_unique<juce::Label>();
    item.label->setText(text, juce::dontSendNotification);
    item.label->setJustificationType(juce::Justification::centred);
    item.label->setFont(juce::FontOptions(12.0f, juce::Font::bold));
    item.label->setColour(juce::Label::textColourId, kTextPrimary);
    addAndMakeVisible(*item.label);

    item.attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor_.getAPVTS(), paramId, *item.slider);
}

void LeviathanXAudioProcessorEditor::setupToggle(ToggleItem& item, const juce::String& paramId,
                                                 const juce::String& text) {
    item.button = std::make_unique<juce::ToggleButton>(text);
    addAndMakeVisible(*item.button);
    item.attach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor_.getAPVTS(), paramId, *item.button);
}

void LeviathanXAudioProcessorEditor::selectTab(Tab tab) {
    activeTab_ = tab;
    for (int i = 0; i < 5; ++i) {
        const bool isActive = (static_cast<int>(tab) == i);
        tabButtons_[i].setColour(juce::TextButton::buttonColourId,
                                 isActive ? kAccentAmber : kPanelDark);
        tabButtons_[i].setColour(juce::TextButton::textColourOffId,
                                 isActive ? kBgDark : kTextMuted);
    }

    auto setVis = [](KnobItem& k, bool v) {
        k.slider->setVisible(v);
        k.label->setVisible(v);
    };
    auto setTog = [](ToggleItem& t, bool v) {
        t.button->setVisible(v);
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
    setTog(cabOn_, c); setVis(cabLowCut_, c); setVis(cabHighCut_, c); setVis(cabMic_, c);

    const bool e = (tab == Tab::Eq);
    setTog(eqOn_, e);
    for (auto& b : eqBands_) setVis(b, e);

    const bool f = (tab == Tab::Fx);
    setTog(chorusOn_, f); setVis(chorusMix_, f); setVis(chorusRate_, f);
    setTog(delayOn_, f); setVis(delayTime_, f); setVis(delayFb_, f); setVis(delayMix_, f);
    setTog(reverbOn_, f); setVis(reverbDecay_, f); setVis(reverbMix_, f);

    repaint();
}

void LeviathanXAudioProcessorEditor::timerCallback() {
    meterIn_ = meterIn_ * 0.85f + processor_.getInputLevel() * 0.15f;
    meterOut_ = meterOut_ * 0.85f + processor_.getOutputLevel() * 0.15f;
    repaint(0, 480, getWidth(), 80);
}

void LeviathanXAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(kBgDark);

    // Top bar
    g.setColour(kPanelDark);
    g.fillRect(0, 0, getWidth(), 68);
    g.setColour(kPanelBorder);
    g.drawLine(0.0f, 68.0f, static_cast<float>(getWidth()), 68.0f, 1.0f);

    // Title
    g.setColour(kTextPrimary);
    g.setFont(juce::FontOptions(24.0f, juce::Font::bold));
    g.drawText("LEVIATHAN X", 24, 14, 210, 28, juce::Justification::centredLeft);
    g.setColour(kAccentAmber);
    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    g.drawText("HIGH-GAIN METAL SUITE", 25, 40, 200, 16, juce::Justification::centredLeft);

    // Main center chassis panel
    const auto chassis = juce::Rectangle<float>(28.0f, 94.0f, static_cast<float>(getWidth() - 56), 368.0f);
    g.setColour(kPanelDark);
    g.fillRoundedRectangle(chassis, 12.0f);
    g.setColour(kPanelBorder);
    g.drawRoundedRectangle(chassis, 12.0f, 1.5f);

    // Bottom meter bar
    const auto footer = juce::Rectangle<float>(28.0f, 484.0f, static_cast<float>(getWidth() - 56), 54.0f);
    g.setColour(kPanelDark);
    g.fillRoundedRectangle(footer, 8.0f);
    g.setColour(kPanelBorder);
    g.drawRoundedRectangle(footer, 8.0f, 1.0f);

    // Meters
    auto drawMeter = [&](const juce::String& label, float level, float xPos) {
        g.setColour(kTextMuted);
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        g.drawText(label, static_cast<int>(xPos), 494, 42, 34, juce::Justification::centredLeft);
        const float barX = xPos + 46.0f;
        const float barW = 240.0f;
        g.setColour(juce::Colour(0xff0a0d12));
        g.fillRoundedRectangle(barX, 505.0f, barW, 12.0f, 4.0f);
        const float clamped = juce::jlimit(0.0f, 1.0f, level);
        g.setColour(clamped > 0.92f ? juce::Colours::orangered : kAccentCyan);
        g.fillRoundedRectangle(barX, 505.0f, barW * clamped, 12.0f, 4.0f);
    };
    drawMeter("IN", meterIn_, 230.0f);
    drawMeter("OUT", meterOut_, 540.0f);
}

void LeviathanXAudioProcessorEditor::resized() {
    presetBox_.setBounds(740, 18, 250, 32);

    const int tabStartX = 250;
    for (int i = 0; i < 5; ++i) {
        tabButtons_[i].setBounds(tabStartX + i * 92, 18, 84, 32);
    }

    auto placeKnob = [](KnobItem& k, int x, int y, int w = 112, int h = 112) {
        k.label->setBounds(x, y, w, 18);
        k.slider->setBounds(x, y + 20, w, h);
    };

    // Always visible Input / Output in footer
    inGain_.label->setBounds(44, 490, 62, 16);
    inGain_.slider->setBounds(106, 486, 62, 50);
    outGain_.label->setBounds(856, 490, 68, 16);
    outGain_.slider->setBounds(922, 486, 62, 50);

    // Pedals tab
    gateOn_.button->setBounds(76, 130, 180, 32);
    placeKnob(gateThresh_, 106, 190, 120, 120);

    pitchOn_.button->setBounds(390, 130, 180, 32);
    placeKnob(pitchSemi_, 360, 190, 114, 114);
    placeKnob(pitchMix_, 490, 190, 114, 114);

    odOn_.button->setBounds(696, 130, 180, 32);
    placeKnob(odDrive_, 640, 190, 102, 108);
    placeKnob(odTone_, 750, 190, 102, 108);
    placeKnob(odLevel_, 860, 190, 102, 108);

    // Amp tab
    ampChannelBox_.setBounds(430, 122, 160, 32);
    const int ampY = 196;
    const int ampStartX = 76;
    const int ampStep = 124;
    placeKnob(ampGain_,     ampStartX + ampStep * 0, ampY, 112, 120);
    placeKnob(ampBass_,     ampStartX + ampStep * 1, ampY, 112, 120);
    placeKnob(ampMid_,      ampStartX + ampStep * 2, ampY, 112, 120);
    placeKnob(ampTreble_,   ampStartX + ampStep * 3, ampY, 112, 120);
    placeKnob(ampPresence_, ampStartX + ampStep * 4, ampY, 112, 120);
    placeKnob(ampDepth_,    ampStartX + ampStep * 5, ampY, 112, 120);
    placeKnob(ampMaster_,   ampStartX + ampStep * 6, ampY, 112, 120);

    // Cab tab
    cabOn_.button->setBounds(420, 130, 180, 34);
    placeKnob(cabLowCut_, 250, 200, 130, 130);
    placeKnob(cabMic_, 445, 200, 130, 130);
    placeKnob(cabHighCut_, 640, 200, 130, 130);

    // EQ tab
    eqOn_.button->setBounds(420, 120, 180, 30);
    const int eqStartX = 96;
    const int eqStep = 94;
    for (size_t i = 0; i < 9; ++i) {
        placeKnob(eqBands_[i], eqStartX + static_cast<int>(i) * eqStep, 174, 72, 236);
    }

    // FX tab
    chorusOn_.button->setBounds(80, 130, 170, 32);
    placeKnob(chorusMix_, 64, 192, 102, 110);
    placeKnob(chorusRate_, 176, 192, 102, 110);

    delayOn_.button->setBounds(415, 130, 170, 32);
    placeKnob(delayTime_, 330, 192, 102, 110);
    placeKnob(delayFb_, 442, 192, 102, 110);
    placeKnob(delayMix_, 554, 192, 102, 110);

    reverbOn_.button->setBounds(745, 130, 170, 32);
    placeKnob(reverbDecay_, 700, 192, 102, 110);
    placeKnob(reverbMix_, 814, 192, 102, 110);
}
