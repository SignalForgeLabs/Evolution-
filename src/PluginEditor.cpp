#include "PluginEditor.h"
#include "BinaryData.h"
#include "dsp/FactoryPresets50.h"

namespace {

void populateComboFromParam(juce::ComboBox& box, juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId)
{
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter(paramId))) {
        box.clear(juce::dontSendNotification);
        for (int i = 0; i < p->choices.size(); ++i)
            box.addItem(p->choices[i], i + 1);
    }
}

void layoutKnob(juce::Component* c, juce::Rectangle<int> area)
{
    if (!c) return;
    c->setBounds(area);
}

} // namespace

// ============================================================================
// SequencerTab (4x16 step sliders + lane controls)
// ============================================================================
EvolutionPolyAudioProcessorEditor::SequencerTab::SequencerTab(juce::AudioProcessorValueTreeState& apvts)
{
    const std::array<juce::Colour, 4> colors {
        sfal::ui::Palette::CyanLED,
        sfal::ui::Palette::AmberLED,
        sfal::ui::Palette::EmeraldLED,
        sfal::ui::Palette::RedLED
    };

    divLabel.setText("DIV", juce::dontSendNotification);
    divLabel.setFont(juce::Font(juce::FontOptions(10.0f)));
    divLabel.setColour(juce::Label::textColourId, sfal::ui::Palette::DimText);
    divLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(divLabel);

    divSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    divSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 30, 16);
    divSlider.setColour(juce::Slider::rotarySliderFillColourId, sfal::ui::Palette::AmberLED);
    addAndMakeVisible(divSlider);
    divAtt = std::make_unique<SliderAttachment>(apvts, "seq_bpm_div", divSlider);

    for (int l = 0; l < kNumLanes; ++l) {
        auto& lane = lanes[static_cast<std::size_t>(l)];
        lane.colour = colors[static_cast<std::size_t>(l)];
        const juce::String p = "seq_lane" + juce::String(l + 1) + "_";

        lane.nameLabel.setText("L" + juce::String(l + 1), juce::dontSendNotification);
        lane.nameLabel.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::bold)));
        lane.nameLabel.setColour(juce::Label::textColourId, lane.colour);
        lane.nameLabel.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(lane.nameLabel);

        populateComboFromParam(lane.destBox, apvts, p + "dest");
        addAndMakeVisible(lane.destBox);
        lane.destAtt = std::make_unique<ComboAttachment>(apvts, p + "dest", lane.destBox);

        auto setupSmallKnob = [&](juce::Slider& s, const juce::String& pid, const juce::String& tooltip) {
            s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
            s.setColour(juce::Slider::rotarySliderFillColourId, lane.colour);
            s.setTooltip(tooltip);
            addAndMakeVisible(s);
            return std::make_unique<SliderAttachment>(apvts, pid, s);
        };
        lane.lenAtt   = setupSmallKnob(lane.lenSlider,   p + "len",   "Length (1-16)");
        lane.depthAtt = setupSmallKnob(lane.depthSlider, p + "depth", "Depth");
        lane.slewAtt  = setupSmallKnob(lane.slewSlider,  p + "slew",  "Slew");

        for (int s = 0; s < kNumSteps; ++s) {
            auto& sl = lane.stepSliders[static_cast<std::size_t>(s)];
            sl.setSliderStyle(juce::Slider::LinearBarVertical);
            sl.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
            sl.setColour(juce::Slider::trackColourId, lane.colour);
            addAndMakeVisible(sl);
            lane.stepAtts[static_cast<std::size_t>(s)] = std::make_unique<SliderAttachment>(
                apvts, p + "step" + juce::String(s), sl);

            auto& rb = lane.restButtons[static_cast<std::size_t>(s)];
            rb.setColour(juce::ToggleButton::tickColourId, lane.colour);
            rb.setTooltip("Rest / Hold Step " + juce::String(s + 1));
            addAndMakeVisible(rb);
            lane.restAtts[static_cast<std::size_t>(s)] = std::make_unique<ButtonAttachment>(
                apvts, p + "rest" + juce::String(s), rb);
        }
    }
}

void EvolutionPolyAudioProcessorEditor::SequencerTab::paint(juce::Graphics& g)
{
    g.fillAll(sfal::ui::Palette::PanelBg);

    g.setColour(sfal::ui::Palette::DimText);
    g.setFont(juce::Font(juce::FontOptions(9.5f)));
    g.drawText("LANE   DEST                  LEN   DEPTH   SLEW", 8, 2, 260, 14, juce::Justification::centredLeft);
    g.drawText("STEPS 1 - 16  (DOT = REST / HOLD)", 280, 2, 300, 14, juce::Justification::centredLeft);
}

void EvolutionPolyAudioProcessorEditor::SequencerTab::resized()
{
    auto area = getLocalBounds().reduced(6, 18);
    divLabel.setBounds(getWidth() - 125, 0, 32, 18);
    divSlider.setBounds(getWidth() - 90, 0, 82, 18);

    const int laneH = area.getHeight() / kNumLanes;
    for (int l = 0; l < kNumLanes; ++l) {
        auto row = area.removeFromTop(laneH).reduced(0, 2);
        auto& lane = lanes[static_cast<std::size_t>(l)];

        lane.nameLabel.setBounds(row.removeFromLeft(28));
        row.removeFromLeft(4);
        lane.destBox.setBounds(row.removeFromLeft(116).reduced(0, 8));
        row.removeFromLeft(6);
        lane.lenSlider.setBounds(row.removeFromLeft(36).reduced(2, 2));
        lane.depthSlider.setBounds(row.removeFromLeft(36).reduced(2, 2));
        lane.slewSlider.setBounds(row.removeFromLeft(36).reduced(2, 2));
        row.removeFromLeft(10);

        const int stepW = row.getWidth() / kNumSteps;
        for (int s = 0; s < kNumSteps; ++s) {
            auto col = row.removeFromLeft(stepW).reduced(2, 0);
            auto restArea = col.removeFromBottom(12);
            lane.stepSliders[static_cast<std::size_t>(s)].setBounds(col);
            lane.restButtons[static_cast<std::size_t>(s)].setBounds(
                restArea.getX() + (restArea.getWidth() - 13) / 2, restArea.getY(), 13, 12);
        }
    }
}

// ============================================================================
// ModMatrixTab (8 Source -> Amount -> Destination slots)
// ============================================================================
EvolutionPolyAudioProcessorEditor::ModMatrixTab::ModMatrixTab(juce::AudioProcessorValueTreeState& apvts)
{
    for (int m = 0; m < kNumSlots; ++m) {
        auto& slot = slots[static_cast<std::size_t>(m)];
        const juce::String p = "mod" + juce::String(m + 1) + "_";

        slot.indexLabel.setText("SLOT " + juce::String(m + 1), juce::dontSendNotification);
        slot.indexLabel.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
        slot.indexLabel.setColour(juce::Label::textColourId, m < 4 ? sfal::ui::Palette::CyanLED : sfal::ui::Palette::AmberLED);
        addAndMakeVisible(slot.indexLabel);

        populateComboFromParam(slot.srcBox, apvts, p + "src");
        populateComboFromParam(slot.destBox, apvts, p + "dest");
        addAndMakeVisible(slot.srcBox);
        addAndMakeVisible(slot.destBox);

        slot.srcAtt  = std::make_unique<ComboAttachment>(apvts, p + "src", slot.srcBox);
        slot.destAtt = std::make_unique<ComboAttachment>(apvts, p + "dest", slot.destBox);

        slot.amtSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        slot.amtSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 44, 18);
        slot.amtSlider.setColour(juce::Slider::trackColourId, sfal::ui::Palette::CyanLED);
        addAndMakeVisible(slot.amtSlider);
        slot.amtAtt = std::make_unique<SliderAttachment>(apvts, p + "amt", slot.amtSlider);
    }
}

void EvolutionPolyAudioProcessorEditor::ModMatrixTab::paint(juce::Graphics& g)
{
    g.fillAll(sfal::ui::Palette::PanelBg);
    g.setColour(sfal::ui::Palette::PanelBorder.withAlpha(0.6f));
    g.drawVerticalLine(getWidth() / 2, 10.0f, static_cast<float>(getHeight() - 10));
}

void EvolutionPolyAudioProcessorEditor::ModMatrixTab::resized()
{
    auto area = getLocalBounds().reduced(16, 14);
    auto leftCol  = area.removeFromLeft(area.getWidth() / 2).reduced(0, 0);
    auto rightCol = area;
    leftCol.removeFromRight(18);
    rightCol.removeFromLeft(18);

    const int rowH = leftCol.getHeight() / 4;
    for (int m = 0; m < kNumSlots; ++m) {
        auto& col = (m < 4) ? leftCol : rightCol;
        auto row = col.removeFromTop(rowH).reduced(0, 6);
        auto& slot = slots[static_cast<std::size_t>(m)];

        slot.indexLabel.setBounds(row.removeFromLeft(56));
        slot.srcBox.setBounds(row.removeFromLeft(138).reduced(0, 4));
        row.removeFromLeft(10);
        slot.destBox.setBounds(row.removeFromLeft(138).reduced(0, 4));
        row.removeFromLeft(12);
        slot.amtSlider.setBounds(row.reduced(0, 4));
    }
}

// ============================================================================
// SplitLayerTab (99-Key Direct-Manipulation Keymap + 4-Part Controls)
// ============================================================================
EvolutionPolyAudioProcessorEditor::SplitLayerTab::SplitLayerTab(EvolutionPolyAudioProcessor& proc)
    : keyMap(proc.apvts)
{
    auto& apvts = proc.apvts;
    addAndMakeVisible(keyMap);

    const std::array<juce::Colour, 4> colours {
        sfal::ui::Palette::CyanLED,
        sfal::ui::Palette::AmberLED,
        sfal::ui::Palette::CyanLED.brighter(0.35f),
        sfal::ui::Palette::RedLED
    };
    const char* partNames[4] = { "PART A (V1-4)", "PART B (V5-8)", "PART C (V9-12)", "PART D (V13-16)" };
    const std::array<std::string_view, 6> kPresetCats { "Pad", "Keys", "Bass", "Lead", "Pluck", "Seq" };

    for (int i = 0; i < 4; ++i) {
        auto& r = rows[static_cast<std::size_t>(i)];
        r.colour = colours[static_cast<std::size_t>(i)];
        const juce::String p = "part" + juce::String(i + 1) + "_";

        r.nameLabel.setText(partNames[i], juce::dontSendNotification);
        r.nameLabel.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
        r.nameLabel.setColour(juce::Label::textColourId, r.colour);
        addAndMakeVisible(r.nameLabel);

        // Per-part Patch selector (grouped by category)
        if (auto* rootMenu = r.patchBox.getRootMenu()) {
            for (auto cat : kPresetCats) {
                juce::PopupMenu sub;
                for (std::size_t pi = 0; pi < sfal::presets::kFactoryPresets50.size(); ++pi) {
                    const auto& fp = sfal::presets::kFactoryPresets50[pi];
                    if (fp.category == cat)
                        sub.addItem(static_cast<int>(pi) + 1, juce::String(fp.name.data(), fp.name.size()));
                }
                if (sub.getNumItems() > 0)
                    rootMenu->addSubMenu(juce::String(cat.data(), cat.size()), sub);
            }
        }
        r.patchBox.setSelectedId(proc.getComboPartPreset(i) + 1, juce::dontSendNotification);
        r.patchBox.onChange = [&proc, i, &r] {
            const int prIdx = r.patchBox.getSelectedId() - 1;
            if (prIdx >= 0 && prIdx < proc.getNumPrograms())
                proc.setComboPartPreset(i, prIdx);
        };
        addAndMakeVisible(r.patchBox);

        r.enabledBtn.setButtonText("ON");
        r.enabledBtn.setColour(juce::ToggleButton::tickColourId, r.colour);
        addAndMakeVisible(r.enabledBtn);
        r.enabledAtt = std::make_unique<ButtonAttachment>(apvts, p + "enabled", r.enabledBtn);

        r.localBtn.setButtonText("LC");
        r.localBtn.setColour(juce::ToggleButton::tickColourId, sfal::ui::Palette::CyanLED);
        r.localBtn.setTooltip("Local Control (Off = external MIDI Out only)");
        addAndMakeVisible(r.localBtn);
        r.localAtt = std::make_unique<ButtonAttachment>(apvts, p + "local", r.localBtn);

        r.seqEnBtn.setButtonText("SQ");
        r.seqEnBtn.setColour(juce::ToggleButton::tickColourId, sfal::ui::Palette::AmberLED);
        addAndMakeVisible(r.seqEnBtn);
        r.seqEnAtt = std::make_unique<ButtonAttachment>(apvts, p + "seq_en", r.seqEnBtn);

        auto setupNumSlider = [&](juce::Slider& s, const juce::String& pid) {
            s.setSliderStyle(juce::Slider::LinearHorizontal);
            s.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 36, 18);
            s.setColour(juce::Slider::trackColourId, r.colour);
            addAndMakeVisible(s);
            return std::make_unique<SliderAttachment>(apvts, pid, s);
        };
        r.velLoAtt     = setupNumSlider(r.velLoSlider,     p + "vel_lo");
        r.velHiAtt     = setupNumSlider(r.velHiSlider,     p + "vel_hi");
        r.transposeAtt = setupNumSlider(r.transposeSlider, p + "transpose");

        auto setupKnob = [&](juce::Slider& s, const juce::String& pid) {
            s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
            s.setColour(juce::Slider::rotarySliderFillColourId, r.colour);
            addAndMakeVisible(s);
            return std::make_unique<SliderAttachment>(apvts, pid, s);
        };
        r.levelAtt = setupKnob(r.levelSlider, p + "level");
        r.panAtt   = setupKnob(r.panSlider,   p + "pan");

        populateComboFromParam(r.midiChBox, apvts, p + "midi_ch");
        addAndMakeVisible(r.midiChBox);
        r.midiChAtt = std::make_unique<ComboAttachment>(apvts, p + "midi_ch", r.midiChBox);

        populateComboFromParam(r.midiOutBox, apvts, p + "midi_out");
        addAndMakeVisible(r.midiOutBox);
        r.midiOutAtt = std::make_unique<ComboAttachment>(apvts, p + "midi_out", r.midiOutBox);
    }
}

void EvolutionPolyAudioProcessorEditor::SplitLayerTab::paint(juce::Graphics& g)
{
    g.fillAll(sfal::ui::Palette::PanelBg);

    // Column legend aligned pixel-for-pixel with SplitLayerTab::resized()
    g.setColour(sfal::ui::Palette::DimText);
    g.setFont(juce::Font(juce::FontOptions(8.5f, juce::Font::bold)));
    auto hdr = juce::Rectangle<int>(8, 66, getWidth() - 16, 12);
    g.drawText("PART",     hdr.removeFromLeft(86),  juce::Justification::centredLeft);
    g.drawText("PATCH",    hdr.removeFromLeft(138), juce::Justification::centred);
    hdr.removeFromLeft(4);
    g.drawText("ON",       hdr.removeFromLeft(40),  juce::Justification::centred);
    g.drawText("LC",       hdr.removeFromLeft(40),  juce::Justification::centred);
    g.drawText("SQ",       hdr.removeFromLeft(40),  juce::Justification::centred);
    hdr.removeFromLeft(4);
    g.drawText("VEL LO",   hdr.removeFromLeft(90),  juce::Justification::centred);
    g.drawText("VEL HI",   hdr.removeFromLeft(90),  juce::Justification::centred);
    g.drawText("TRANS",    hdr.removeFromLeft(90),  juce::Justification::centred);
    hdr.removeFromLeft(6);
    g.drawText("LVL",      hdr.removeFromLeft(36),  juce::Justification::centred);
    g.drawText("PAN",      hdr.removeFromLeft(36),  juce::Justification::centred);
    hdr.removeFromLeft(6);
    g.drawText("MIDI IN",  hdr.removeFromLeft(74),  juce::Justification::centred);
    g.drawText("MIDI OUT", hdr.removeFromLeft(74),  juce::Justification::centred);
}

void EvolutionPolyAudioProcessorEditor::SplitLayerTab::resized()
{
    keyMap.setBounds(8, 2, getWidth() - 16, 62);

    auto area = getLocalBounds().reduced(8, 0);
    area.removeFromTop(79);
    const int rowH = area.getHeight() / 4;
    for (int i = 0; i < 4; ++i) {
        auto row = area.removeFromTop(rowH).reduced(0, 1);
        auto& r = rows[static_cast<std::size_t>(i)];

        r.nameLabel.setBounds(row.removeFromLeft(86));
        r.patchBox.setBounds(row.removeFromLeft(138).reduced(1, 2));
        row.removeFromLeft(4);
        r.enabledBtn.setBounds(row.removeFromLeft(40).reduced(1, 2));
        r.localBtn.setBounds(row.removeFromLeft(40).reduced(1, 2));
        r.seqEnBtn.setBounds(row.removeFromLeft(40).reduced(1, 2));
        row.removeFromLeft(4);
        r.velLoSlider.setBounds(row.removeFromLeft(90).reduced(1, 2));
        r.velHiSlider.setBounds(row.removeFromLeft(90).reduced(1, 2));
        r.transposeSlider.setBounds(row.removeFromLeft(90).reduced(1, 2));
        row.removeFromLeft(6);
        r.levelSlider.setBounds(row.removeFromLeft(36).reduced(1, 0));
        r.panSlider.setBounds(row.removeFromLeft(36).reduced(1, 0));
        row.removeFromLeft(6);
        r.midiChBox.setBounds(row.removeFromLeft(74).reduced(1, 2));
        r.midiOutBox.setBounds(row.removeFromLeft(74).reduced(1, 2));
    }
}

// ============================================================================
// Main Editor
// ============================================================================
EvolutionPolyAudioProcessorEditor::KnobControl*
EvolutionPolyAudioProcessorEditor::addKnob(const juce::String& paramId, const juce::String& name, juce::Colour accent)
{
    auto kc = std::make_unique<KnobControl>();
    kc->slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    kc->slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    kc->slider.setColour(juce::Slider::rotarySliderFillColourId, accent);
    kc->slider.setPopupDisplayEnabled(true, true, this);
    addAndMakeVisible(kc->slider);

    kc->label.setText(name, juce::dontSendNotification);
    kc->label.setFont(juce::Font(juce::FontOptions(9.5f)));
    kc->label.setColour(juce::Label::textColourId, sfal::ui::Palette::DimText);
    kc->label.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(kc->label);

    kc->attachment = std::make_unique<SliderAttachment>(processor.apvts, paramId, kc->slider);
    auto* ptr = kc.get();
    knobs.push_back(std::move(kc));
    return ptr;
}

EvolutionPolyAudioProcessorEditor::ComboControl*
EvolutionPolyAudioProcessorEditor::addCombo(const juce::String& paramId, const juce::String& name)
{
    auto cc = std::make_unique<ComboControl>();
    populateComboFromParam(cc->box, processor.apvts, paramId);
    addAndMakeVisible(cc->box);

    cc->label.setText(name, juce::dontSendNotification);
    cc->label.setFont(juce::Font(juce::FontOptions(9.0f)));
    cc->label.setColour(juce::Label::textColourId, sfal::ui::Palette::DimText);
    cc->label.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(cc->label);

    cc->attachment = std::make_unique<ComboAttachment>(processor.apvts, paramId, cc->box);
    auto* ptr = cc.get();
    combos.push_back(std::move(cc));
    return ptr;
}

EvolutionPolyAudioProcessorEditor::ToggleControl*
EvolutionPolyAudioProcessorEditor::addToggle(const juce::String& paramId, const juce::String& text, juce::Colour ledColor)
{
    auto tc = std::make_unique<ToggleControl>();
    tc->button.setButtonText(text);
    tc->button.setColour(juce::ToggleButton::tickColourId, ledColor);
    addAndMakeVisible(tc->button);

    tc->attachment = std::make_unique<ButtonAttachment>(processor.apvts, paramId, tc->button);
    auto* ptr = tc.get();
    toggles.push_back(std::move(tc));
    return ptr;
}

EvolutionPolyAudioProcessorEditor::EvolutionPolyAudioProcessorEditor(EvolutionPolyAudioProcessor& p)
    : AudioProcessorEditor(&p),
      processor(p),
      stereoScope(p.getScopeFifo()),
      midiKeyboard(p.getKeyboardState(), juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel(&lnf);
    addAndMakeVisible(stereoScope);

    // 88-key playable keyboard (A0 = MIDI 21 .. C8 = MIDI 108, 52 white keys)
    midiKeyboard.setAvailableRange(21, 108);
    midiKeyboard.setOctaveForMiddleC(4);
    midiKeyboard.setScrollButtonsVisible(false);
    midiKeyboard.setColour(juce::MidiKeyboardComponent::whiteNoteColourId,             sfal::ui::Palette::SilkscreenText.darker(0.12f));
    midiKeyboard.setColour(juce::MidiKeyboardComponent::blackNoteColourId,             sfal::ui::Palette::ChassisBg);
    midiKeyboard.setColour(juce::MidiKeyboardComponent::keySeparatorLineColourId,      sfal::ui::Palette::PanelBorder);
    midiKeyboard.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId,   sfal::ui::Palette::AmberLED.withAlpha(0.35f));
    midiKeyboard.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId,        sfal::ui::Palette::CyanLED.withAlpha(0.75f));
    midiKeyboard.setColour(juce::MidiKeyboardComponent::textLabelColourId,             sfal::ui::Palette::DimText);
    midiKeyboard.setColour(juce::MidiKeyboardComponent::shadowColourId,                juce::Colours::black.withAlpha(0.45f));
    addAndMakeVisible(midiKeyboard);

    // Header bar
    populatePresetMenu();
    presetBox.setSelectedId(processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] {
        // Use getSelectedId() rather than getSelectedItemIndex() when using PopupMenu submenus
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0 && idx < processor.getNumPrograms())
            processor.setCurrentProgram(idx);
    };
    addAndMakeVisible(presetBox);

    auto styleArrowBtn = [this](juce::TextButton& btn) {
        btn.setColour(juce::TextButton::buttonColourId,   sfal::ui::Palette::KnobBodyDark);
        btn.setColour(juce::TextButton::buttonOnColourId, sfal::ui::Palette::KnobBodyLight);
        btn.setColour(juce::TextButton::textColourOffId,  sfal::ui::Palette::CyanLED);
        btn.setColour(juce::TextButton::textColourOnId,   sfal::ui::Palette::CyanLED);
        addAndMakeVisible(btn);
    };
    styleArrowBtn(prevPresetBtn);
    styleArrowBtn(nextPresetBtn);
    prevPresetBtn.onClick = [this] { stepPreset(-1); };
    nextPresetBtn.onClick = [this] { stepPreset(+1); };

    auto styleHeaderBtn = [this](juce::TextButton& btn, juce::Colour textCol) {
        btn.setColour(juce::TextButton::buttonColourId,   sfal::ui::Palette::KnobBodyDark);
        btn.setColour(juce::TextButton::buttonOnColourId, sfal::ui::Palette::KnobBodyLight);
        btn.setColour(juce::TextButton::textColourOffId,  textCol);
        btn.setColour(juce::TextButton::textColourOnId,   textCol);
        addAndMakeVisible(btn);
    };
    styleHeaderBtn(savePresetBtn, sfal::ui::Palette::AmberLED);
    styleHeaderBtn(loadPresetBtn, sfal::ui::Palette::CyanLED);
    savePresetBtn.onClick = [this] { triggerSavePreset(); };
    loadPresetBtn.onClick = [this] { triggerLoadPreset(); };

    // Standalone Audio & MIDI Setup button + overlay
    if (processor.wrapperType == juce::AudioProcessor::wrapperType_Standalone) {
        setupOverlay = std::make_unique<sfal::ui::StandaloneSetupOverlay>();
        addChildComponent(*setupOverlay);

        styleHeaderBtn(audioMidiBtn, sfal::ui::Palette::EmeraldLED);
        audioMidiBtn.setTooltip("Audio & MIDI Setup (Standalone)");
        audioMidiBtn.onClick = [this] {
            setupOverlay->setVisible(true);
            setupOverlay->toFront(true);
        };
    }

    voiceModeCtrl    = addCombo("voice_mode", "VOICE");
    comboMultiChCtrl = addToggle("combo_multichannel", "M-CH", sfal::ui::Palette::CyanLED);

    const char* partLabels[4] = { "A", "B", "C", "D" };
    for (int i = 0; i < 4; ++i) {
        auto& btn = comboPartBtns[static_cast<std::size_t>(i)];
        btn.setButtonText(partLabels[i]);
        btn.setRadioGroupId(1001);
        btn.setColour(juce::ToggleButton::tickColourId, i % 2 == 0 ? sfal::ui::Palette::CyanLED : sfal::ui::Palette::AmberLED);
        btn.setToggleState(i == processor.getActiveComboPart(), juce::dontSendNotification);
        btn.onClick = [this, i] {
            processor.selectComboPart(i);
        };
        addAndMakeVisible(btn);
    }

    masterGainCtrl = addKnob("master_gain", "MASTER", sfal::ui::Palette::AmberLED);
    glideCtrl      = addKnob("glide_time",  "GLIDE",  sfal::ui::Palette::CyanLED);
    slopCtrl       = addKnob("analog_slop", "SLOP",   sfal::ui::Palette::AmberLED);

    // Analog Osc 1 & 2
    for (int i = 0; i < 2; ++i) {
        const juce::String id = "osc" + juce::String(i + 1) + "_";
        oscWave[static_cast<std::size_t>(i)]     = addCombo(id + "wave",  "WAVE");
        oscKnobs[static_cast<std::size_t>(i)][0] = addKnob(id + "semi",   "SEMI",  sfal::ui::Palette::AmberLED);
        oscKnobs[static_cast<std::size_t>(i)][1] = addKnob(id + "fine",   "FINE",  sfal::ui::Palette::AmberLED);
        oscKnobs[static_cast<std::size_t>(i)][2] = addKnob(id + "pw",     "PW",    sfal::ui::Palette::AmberLED);
        oscKnobs[static_cast<std::size_t>(i)][3] = addKnob(id + "level",  "LEVEL", sfal::ui::Palette::AmberLED);
    }

    // Digital 12-bit Osc 3 & 4
    for (int i = 0; i < 2; ++i) {
        const juce::String id = "osc" + juce::String(i + 3) + "_";
        digTable[static_cast<std::size_t>(i)]    = addCombo(id + "table", "TABLE");
        digKnobs[static_cast<std::size_t>(i)][0] = addKnob(id + "semi",   "SEMI",  sfal::ui::Palette::CyanLED);
        digKnobs[static_cast<std::size_t>(i)][1] = addKnob(id + "fine",   "FINE",  sfal::ui::Palette::CyanLED);
        digKnobs[static_cast<std::size_t>(i)][2] = addKnob(id + "fm",     "FM",    sfal::ui::Palette::CyanLED);
        digKnobs[static_cast<std::size_t>(i)][3] = addKnob(id + "ring",   "RING",  sfal::ui::Palette::CyanLED);
        digKnobs[static_cast<std::size_t>(i)][4] = addKnob(id + "level",  "LEVEL", sfal::ui::Palette::CyanLED);
    }

    // Stereo Curtis Filter + HPF + Tuned Feedback
    fltCut   = addKnob("flt_cutoff",   "CUTOFF",   sfal::ui::Palette::CyanLED);
    fltSplit = addKnob("flt_split",    "SPLIT",    sfal::ui::Palette::CyanLED);
    fltRes   = addKnob("flt_res",      "RES",      sfal::ui::Palette::CyanLED);
    flt4Pole = addToggle("flt_4pole",  "4-POLE",   sfal::ui::Palette::CyanLED);
    fltEnv   = addKnob("flt_env_amt",  "ENV AMT",  sfal::ui::Palette::CyanLED);
    fltKey   = addKnob("flt_keytrack", "KEYTRK",   sfal::ui::Palette::CyanLED);
    hpfCut   = addKnob("hpf_cutoff",   "HPF",      sfal::ui::Palette::CyanLED);

    fbFreq  = addKnob("fb_freq",    "FB FREQ", sfal::ui::Palette::AmberLED);
    fbAmt   = addKnob("fb_amt",     "FB AMT",  sfal::ui::Palette::AmberLED);
    fbDrive = addKnob("fb_drive",   "DRIVE",   sfal::ui::Palette::AmberLED);
    fbDamp  = addKnob("fb_damping", "DAMP",    sfal::ui::Palette::AmberLED);

    // 3 Envelopes
    for (int e = 0; e < 3; ++e) {
        const juce::String id = "env" + juce::String(e + 1) + "_";
        const auto col = (e == 0) ? sfal::ui::Palette::CyanLED
                       : (e == 1) ? sfal::ui::Palette::AmberLED
                                  : sfal::ui::Palette::EmeraldLED;
        envKnobs[static_cast<std::size_t>(e)][0] = addKnob(id + "a", "A", col);
        envKnobs[static_cast<std::size_t>(e)][1] = addKnob(id + "d", "D", col);
        envKnobs[static_cast<std::size_t>(e)][2] = addKnob(id + "s", "S", col);
        envKnobs[static_cast<std::size_t>(e)][3] = addKnob(id + "r", "R", col);
    }

    // 4 LFOs
    for (int l = 0; l < 4; ++l) {
        const juce::String id = "lfo" + juce::String(l + 1) + "_";
        lfoRate[static_cast<std::size_t>(l)]    = addKnob(id + "rate", "RATE", sfal::ui::Palette::CyanLED);
        lfoShape[static_cast<std::size_t>(l)]   = addCombo(id + "shape", "");
        lfoSync[static_cast<std::size_t>(l)]    = addToggle(id + "sync", "S", sfal::ui::Palette::AmberLED);
        lfoKeySync[static_cast<std::size_t>(l)] = addToggle(id + "keysync", "K", sfal::ui::Palette::CyanLED);
        lfoAmt[static_cast<std::size_t>(l)]     = addKnob(id + "amt", "AMT", sfal::ui::Palette::AmberLED);
        lfoDest[static_cast<std::size_t>(l)]    = addCombo(id + "dest", "");
    }

    // 3-Tap Stereo Delay & Output Dirt
    for (int t = 0; t < 3; ++t) {
        const juce::String id = "dly_t" + juce::String(t + 1) + "_";
        dlyTime[static_cast<std::size_t>(t)] = addKnob(id + "time", "T" + juce::String(t + 1) + " TIME", sfal::ui::Palette::CyanLED);
        dlyLvl[static_cast<std::size_t>(t)]  = addKnob(id + "lvl",  "T" + juce::String(t + 1) + " LVL",  sfal::ui::Palette::CyanLED);
    }
    dlyFb     = addKnob("dly_fb", "FB", sfal::ui::Palette::CyanLED);
    dlyDamp   = addKnob("dly_damp", "DAMP", sfal::ui::Palette::CyanLED);
    dlyPP     = addToggle("dly_pingpong", "PING-PONG", sfal::ui::Palette::CyanLED);
    dlyHardPP = addToggle("dly_hard_pp",  "HARD IN",   sfal::ui::Palette::AmberLED);

    dirtDec   = addKnob("dirt_decimate", "DECIMATE", sfal::ui::Palette::AmberLED);
    dirtHack  = addKnob("dirt_hack",     "HACK",     sfal::ui::Palette::RedLED);
    dirtDrive = addKnob("dirt_drive",    "DRIVE",    sfal::ui::Palette::AmberLED);

    // Lower Tabbed Bay
    seqTab   = std::make_unique<SequencerTab>(processor.apvts);
    modTab   = std::make_unique<ModMatrixTab>(processor.apvts);
    splitTab = std::make_unique<SplitLayerTab>(processor);
    lowerTabs.addTab("4x16 SEQUENCER",   sfal::ui::Palette::PanelHeader, seqTab.get(),   false);
    lowerTabs.addTab("LFO & MOD MATRIX", sfal::ui::Palette::PanelHeader, modTab.get(),   false);
    lowerTabs.addTab("SPLIT & LAYER",    sfal::ui::Palette::PanelHeader, splitTab.get(), false);
    lowerTabs.setTabBarDepth(22);
    addAndMakeVisible(lowerTabs);

    // Trial Banner & License Activation Overlay
    auto& licMgr = processor.getLicenseManager();
    trialBanner = std::make_unique<sfal::ui::TrialBannerComponent>(licMgr, [this]() {
        licenseOverlay->syncStatusText();
        licenseOverlay->setVisible(true);
        licenseOverlay->toFront(true);
    });
    addChildComponent(*trialBanner);
    trialBanner->refreshVisibility();

    licenseOverlay = std::make_unique<sfal::ui::LicenseActivationOverlay>(licMgr, [this]() {
        trialBanner->refreshVisibility();
        resized();
    });
    addChildComponent(*licenseOverlay);

    if (licMgr.getStatus() == sfal::licensing::LicenseStatus::TrialExpired) {
        licenseOverlay->setVisible(true);
        licenseOverlay->toFront(true);
    }

    faceplateImage = juce::ImageCache::getFromMemory(
        BinaryData::evolution_poly_faceplate_2x_png,
        BinaryData::evolution_poly_faceplate_2x_pngSize
    );

    setSize(1080, 640);
    // Use native window-border resizing (avoids stuck JUCE corner resize cursor on Linux)
    setResizable(true, false);
    setResizeLimits(960, 560, 1600, 960);
    setMouseCursor(juce::MouseCursor::NormalCursor);
    startTimerHz(30);
}

EvolutionPolyAudioProcessorEditor::~EvolutionPolyAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void EvolutionPolyAudioProcessorEditor::populatePresetMenu()
{
    presetBox.clear(juce::dontSendNotification);

    const std::array<std::string_view, 6> categories {
        "Pad", "Keys", "Bass", "Lead", "Pluck", "Seq"
    };

    auto* rootMenu = presetBox.getRootMenu();
    if (rootMenu == nullptr)
        return;

    for (auto cat : categories) {
        juce::PopupMenu subMenu;

        for (std::size_t i = 0; i < sfal::presets::kFactoryPresets50.size(); ++i) {
            const auto& preset = sfal::presets::kFactoryPresets50[i];
            if (preset.category == cat) {
                const juce::String name(preset.name.data(), preset.name.size());
                subMenu.addItem(static_cast<int>(i) + 1, name);
            }
        }

        if (subMenu.getNumItems() > 0)
            rootMenu->addSubMenu(juce::String(cat.data(), cat.size()), subMenu);
    }
}

void EvolutionPolyAudioProcessorEditor::stepPreset(int delta)
{
    const int total = processor.getNumPrograms();
    if (total <= 0)
        return;

    const int current = processor.getCurrentProgram();
    const int nextIdx = (current + delta + total) % total;

    processor.setCurrentProgram(nextIdx);
    presetBox.setSelectedId(nextIdx + 1, juce::dontSendNotification);
}

void EvolutionPolyAudioProcessorEditor::triggerSavePreset()
{
    auto defaultDir = EvolutionPolyAudioProcessor::getUserPresetsDirectory();

    fileChooser = std::make_unique<juce::FileChooser>(
        "Save EvoForge Preset",
        defaultDir.getChildFile("NewPreset.sfapreset"),
        "*.sfapreset");

    const auto chooserFlags = juce::FileBrowserComponent::saveMode
                            | juce::FileBrowserComponent::canSelectFiles
                            | juce::FileBrowserComponent::warnAboutOverwriting;

    juce::Component::SafePointer<EvolutionPolyAudioProcessorEditor> safeThis(this);
    fileChooser->launchAsync(chooserFlags, [safeThis](const juce::FileChooser& fc) {
        if (!safeThis) return;
        const auto file = fc.getResult();
        if (file != juce::File{} && safeThis->processor.saveUserPreset(file))
            safeThis->presetBox.setText(file.getFileNameWithoutExtension(), juce::dontSendNotification);
    });
}

void EvolutionPolyAudioProcessorEditor::triggerLoadPreset()
{
    auto defaultDir = EvolutionPolyAudioProcessor::getUserPresetsDirectory();

    fileChooser = std::make_unique<juce::FileChooser>(
        "Load EvoForge Preset",
        defaultDir,
        "*.sfapreset");

    const auto chooserFlags = juce::FileBrowserComponent::openMode
                            | juce::FileBrowserComponent::canSelectFiles;

    juce::Component::SafePointer<EvolutionPolyAudioProcessorEditor> safeThis(this);
    fileChooser->launchAsync(chooserFlags, [safeThis](const juce::FileChooser& fc) {
        if (!safeThis) return;
        const auto file = fc.getResult();
        if (file.existsAsFile() && safeThis->processor.loadUserPreset(file))
            safeThis->presetBox.setText(file.getFileNameWithoutExtension(), juce::dontSendNotification);
    });
}

void EvolutionPolyAudioProcessorEditor::timerCallback()
{
    const float targetL = processor.getMeterL();
    const float targetR = processor.getMeterR();
    displayMeterL = targetL > displayMeterL ? targetL : displayMeterL * 0.86f;
    displayMeterR = targetR > displayMeterR ? targetR : displayMeterR * 0.86f;

    const bool isCombo = (processor.getVoiceMode() == 2);
    for (int i = 0; i < 4; ++i)
        comboPartBtns[static_cast<std::size_t>(i)].setVisible(isCombo);
    if (comboMultiChCtrl)
        comboMultiChCtrl->button.setVisible(isCombo);

    repaint(meterBounds);
}

void EvolutionPolyAudioProcessorEditor::drawPanel(juce::Graphics& g, juce::Rectangle<int> bounds,
                                                  const juce::String& title, juce::Colour accent) const
{
    sfal::ui::EvolverLookAndFeel::drawSectionPanel(g, bounds, title, accent);
}

void EvolutionPolyAudioProcessorEditor::paint(juce::Graphics& g)
{
    // Poly Evolver baked 2x Retina faceplate PNG (falls back to procedural brushed aluminum)
    sfal::ui::EvolverLookAndFeel::drawPolyEvolverFaceplate(g, getLocalBounds(), faceplateImage);

    // Slim translucent Header Bar framed inside wood end-cheeks
    constexpr int cheekInset = 28;
    auto header = getLocalBounds().removeFromTop(46).withTrimmedLeft(cheekInset).withTrimmedRight(cheekInset);
    g.setColour(sfal::ui::Palette::PanelFill);
    g.fillRect(header);
    g.setColour(sfal::ui::Palette::SilkscreenLine.withAlpha(0.65f));
    g.drawHorizontalLine(header.getBottom() - 1, static_cast<float>(header.getX()), static_cast<float>(header.getRight()));

    // Logo
    g.setColour(sfal::ui::Palette::SilkscreenText);
    g.setFont(juce::Font(juce::FontOptions(15.5f, juce::Font::bold)));
    g.drawText("EVOLUTION POLY", cheekInset + 16, 4, 150, 22, juce::Justification::centredLeft);
    g.setColour(sfal::ui::Palette::CyanLED);
    g.setFont(juce::Font(juce::FontOptions(7.5f, juce::Font::bold)));
    g.drawText("ANALOG / 12-BIT HYBRID", cheekInset + 16, 26, 150, 12, juce::Justification::centredLeft);

    // Upper Deck Module Panels (split Analog/Digital, Filter/Feedback, Delay/Dirt)
    drawPanel(g, osc12Rect,      "ANALOG OSC 1 & 2",          sfal::ui::Palette::AmberLED);
    drawPanel(g, osc34Rect,      "12-BIT DIGITAL OSC 3 & 4",  sfal::ui::Palette::CyanLED);
    drawPanel(g, filterRect,     "STEREO CURTIS FILTER",      sfal::ui::Palette::CyanLED);
    drawPanel(g, feedbackRect,   "TUNED FEEDBACK LOOP",       sfal::ui::Palette::AmberLED);
    drawPanel(g, envPanelBounds, "ENVELOPES (ADSR) & LFOs",   sfal::ui::Palette::EmeraldLED);
    drawPanel(g, delayRect,      "3-TAP PING-PONG DELAY",     sfal::ui::Palette::CyanLED);
    drawPanel(g, dirtRect,       "OUTPUT DIRT",               sfal::ui::Palette::RedLED);

    // Compact envelope labels inside Column 3
    g.setColour(sfal::ui::Palette::DimText);
    g.setFont(juce::Font(juce::FontOptions(8.0f, juce::Font::bold)));
    g.drawText("ENV 1 (FLT)", envPanelBounds.getX() + 8, envPanelBounds.getY() + 21, 70, 11, juce::Justification::centredLeft);
    g.drawText("ENV 2 (VCA)", envPanelBounds.getX() + 8, envPanelBounds.getY() + 70, 70, 11, juce::Justification::centredLeft);
    g.drawText("ENV 3 (AUX)", envPanelBounds.getX() + 8, envPanelBounds.getY() + 119, 70, 11, juce::Justification::centredLeft);

    // Recessed Glass Stereo LED Output Meter
    const auto m = meterBounds.toFloat();
    g.setColour(sfal::ui::Palette::OledBg);
    g.fillRoundedRectangle(m, 3.0f);
    g.setColour(sfal::ui::Palette::SilkscreenLine.withAlpha(0.65f));
    g.drawRoundedRectangle(m, 3.0f, 1.0f);

    const float barW = m.getWidth() - 8.0f;
    const float barH = 6.0f;
    const float lFill = barW * juce::jlimit(0.0f, 1.0f, displayMeterL);
    const float rFill = barW * juce::jlimit(0.0f, 1.0f, displayMeterR);
    g.setColour(displayMeterL > 0.88f ? sfal::ui::Palette::RedLED : sfal::ui::Palette::CyanLED);
    g.fillRect(m.getX() + 4.0f, m.getY() + 5.0f, lFill, barH);
    g.setColour(displayMeterR > 0.88f ? sfal::ui::Palette::RedLED : sfal::ui::Palette::AmberLED);
    g.fillRect(m.getX() + 4.0f, m.getY() + 14.0f, rFill, barH);

    // BPM / Voices badge
    g.setColour(sfal::ui::Palette::DimText);
    g.setFont(juce::Font(juce::FontOptions(8.5f, juce::Font::bold)));
    const juce::String status = juce::String(static_cast<int>(processor.getCurrentBpm())) + " BPM | V:" +
                                juce::String(processor.getActiveVoiceCount());
    g.drawText(status, meterBounds.getX() - 78, 13, 74, 18, juce::Justification::centredRight);
}

void EvolutionPolyAudioProcessorEditor::resized()
{
    constexpr int cheekInset = 28;
    auto bounds = getLocalBounds().withTrimmedLeft(cheekInset).withTrimmedRight(cheekInset);
    auto header = bounds.removeFromTop(46);
    const int hx = header.getX();

    // Header widgets (tight 46px strip framed inside walnut end-cheeks)
    prevPresetBtn.setBounds(hx + 162, 11, 20, 22);
    presetBox.setBounds    (hx + 184, 10, 124, 24);
    nextPresetBtn.setBounds(hx + 310, 11, 20, 22);
    savePresetBtn.setBounds(hx + 334, 11, 36, 22);
    loadPresetBtn.setBounds(hx + 372, 11, 36, 22);
    if (processor.wrapperType == juce::AudioProcessor::wrapperType_Standalone)
        audioMidiBtn.setBounds(hx + 410, 11, 28, 22);
    if (voiceModeCtrl) {
        voiceModeCtrl->box.setBounds  (hx + 442, 10, 96, 24);
        voiceModeCtrl->label.setBounds(hx + 442, 1,  96, 9);
    }

    // 4-Voice Combo Mode Part A-D selector buttons + Multi-Channel toggle
    for (int i = 0; i < 4; ++i)
        comboPartBtns[static_cast<std::size_t>(i)].setBounds(hx + 542 + i * 28, 11, 26, 22);
    if (comboMultiChCtrl)
        comboMultiChCtrl->button.setBounds(hx + 656, 11, 48, 22);

    auto placeHeaderKnob = [](KnobControl* k, int x) {
        if (!k) return;
        k->slider.setBounds(x, 3, 30, 30);
        k->label.setBounds(x - 6, 33, 42, 11);
    };
    placeHeaderKnob(masterGainCtrl, hx + 714);
    placeHeaderKnob(glideCtrl,      hx + 756);
    placeHeaderKnob(slopCtrl,       hx + 798);

    // Recessed OLED Stereo Oscilloscope / Lissajous Phase Meter
    const int meterW = 86;
    meterBounds = { header.getRight() - meterW - 14, 10, meterW, 25 };
    const int scopeX = hx + 840;
    const int scopeW = juce::jmax(60, meterBounds.getX() - 80 - scopeX - 6);
    stereoScope.setBounds(scopeX, 6, scopeW, 33);

    // Slim Trial Banner right beneath Header Bar when trial is active/expired
    if (trialBanner && trialBanner->isVisible())
        trialBanner->setBounds(bounds.removeFromTop(26));

    if (licenseOverlay)
        licenseOverlay->setBounds(getLocalBounds());
    if (setupOverlay)
        setupOverlay->setBounds(getLocalBounds());

    // 49-Key Playable Keyboard docked neatly at bottom (58px)
    auto kbArea = bounds.removeFromBottom(58).reduced(4, 3);
    midiKeyboard.setBounds(kbArea);
    midiKeyboard.setKeyWidth(static_cast<float>(kbArea.getWidth()) / 52.0f);

    // Lower 3-Tab Bay (205px compact height)
    auto lowerArea = bounds.removeFromBottom(205).reduced(4, 3);
    lowerTabs.setBounds(lowerArea);

    // Upper Deck (4 tight columns, split sub-panels)
    auto upper = bounds.reduced(4, 4);
    const int gap = 5;
    const int colW = (upper.getWidth() - gap * 3) / 4;

    auto col1 = upper.removeFromLeft(colW); upper.removeFromLeft(gap);
    auto col2 = upper.removeFromLeft(colW); upper.removeFromLeft(gap);
    envPanelBounds = upper.removeFromLeft(colW); upper.removeFromLeft(gap);
    auto col4 = upper;

    osc12Rect    = col1.removeFromTop(col1.getHeight() / 2);
    osc34Rect    = col1;
    filterRect   = col2.removeFromTop(static_cast<int>(col2.getHeight() * 0.64f));
    feedbackRect = col2;
    delayRect    = col4.removeFromTop(static_cast<int>(col4.getHeight() * 0.66f));
    dirtRect     = col4;

    auto placeKnobCell = [](KnobControl* k, juce::Rectangle<int> cell) {
        if (!k) return;
        auto lbl = cell.removeFromBottom(11);
        const int sz = juce::jmin(cell.getWidth(), cell.getHeight());
        k->slider.setBounds(cell.withSizeKeepingCentre(sz, sz));
        k->label.setBounds(lbl);
    };

    // --- Column 1: Analog Osc 1 & 2 (top) + 12-Bit Digital Osc 3 & 4 (bottom) ---
    {
        auto inner = osc12Rect.reduced(6, 20);
        const int halfH = inner.getHeight() / 2;
        for (int i = 0; i < 2; ++i) {
            auto r = inner.removeFromTop(halfH);
            auto waveArea = r.removeFromTop(18).reduced(2, 1);
            oscWave[static_cast<std::size_t>(i)]->box.setBounds(waveArea);
            oscWave[static_cast<std::size_t>(i)]->label.setBounds({});
            const int kw = r.getWidth() / 4;
            for (int k = 0; k < 4; ++k)
                placeKnobCell(oscKnobs[static_cast<std::size_t>(i)][static_cast<std::size_t>(k)], r.removeFromLeft(kw));
        }
    }
    {
        auto inner = osc34Rect.reduced(6, 20);
        const int halfH = inner.getHeight() / 2;
        for (int i = 0; i < 2; ++i) {
            auto r = inner.removeFromTop(halfH);
            auto tblArea = r.removeFromTop(18).reduced(2, 1);
            digTable[static_cast<std::size_t>(i)]->box.setBounds(tblArea);
            digTable[static_cast<std::size_t>(i)]->label.setBounds({});
            const int kw = r.getWidth() / 5;
            for (int k = 0; k < 5; ++k)
                placeKnobCell(digKnobs[static_cast<std::size_t>(i)][static_cast<std::size_t>(k)], r.removeFromLeft(kw));
        }
    }

    // --- Column 2: Stereo Curtis Filter (top) & Tuned Feedback (bottom) ---
    {
        auto fArea = filterRect.reduced(6, 20);
        flt4Pole->button.setBounds(fArea.removeFromTop(20).removeFromRight(80).reduced(1));
        fArea.removeFromTop(2);
        auto row1 = fArea.removeFromTop(fArea.getHeight() / 2);
        auto row2 = fArea;
        const int kw3 = row1.getWidth() / 3;
        placeKnobCell(fltCut,   row1.removeFromLeft(kw3));
        placeKnobCell(fltSplit, row1.removeFromLeft(kw3));
        placeKnobCell(fltRes,   row1.removeFromLeft(kw3));
        placeKnobCell(fltEnv,   row2.removeFromLeft(kw3));
        placeKnobCell(fltKey,   row2.removeFromLeft(kw3));
        placeKnobCell(hpfCut,   row2.removeFromLeft(kw3));
    }
    {
        auto fbRow = feedbackRect.reduced(6, 22);
        const int kw4 = fbRow.getWidth() / 4;
        placeKnobCell(fbFreq,  fbRow.removeFromLeft(kw4));
        placeKnobCell(fbAmt,   fbRow.removeFromLeft(kw4));
        placeKnobCell(fbDrive, fbRow.removeFromLeft(kw4));
        placeKnobCell(fbDamp,  fbRow.removeFromLeft(kw4));
    }

    // --- Column 3: Envelopes (3) & LFOs (4) ---
    {
        for (int e = 0; e < 3; ++e) {
            const int y = envPanelBounds.getY() + 31 + e * 49;
            auto row = juce::Rectangle<int>(envPanelBounds.getX() + 6, y, envPanelBounds.getWidth() - 12, 38);
            const int kw = row.getWidth() / 4;
            for (int k = 0; k < 4; ++k)
                placeKnobCell(envKnobs[static_cast<std::size_t>(e)][static_cast<std::size_t>(k)], row.removeFromLeft(kw));
        }

        const int lfoStartY = envPanelBounds.getY() + 178;
        const int lfoH = juce::jmax(28, (envPanelBounds.getHeight() - 184) / 4);
        for (int l = 0; l < 4; ++l) {
            auto row = juce::Rectangle<int>(envPanelBounds.getX() + 6, lfoStartY + l * lfoH, envPanelBounds.getWidth() - 12, lfoH - 2);
            placeKnobCell(lfoRate[static_cast<std::size_t>(l)], row.removeFromLeft(30));
            lfoShape[static_cast<std::size_t>(l)]->box.setBounds(row.removeFromLeft(50).reduced(1, 5));
            lfoSync[static_cast<std::size_t>(l)]->button.setBounds(row.removeFromLeft(26).reduced(0, 6));
            lfoKeySync[static_cast<std::size_t>(l)]->button.setBounds(row.removeFromLeft(26).reduced(0, 6));
            placeKnobCell(lfoAmt[static_cast<std::size_t>(l)], row.removeFromLeft(30));
            lfoDest[static_cast<std::size_t>(l)]->box.setBounds(row.reduced(1, 5));
        }
    }

    // --- Column 4: 3-Tap Ping-Pong Delay (top) & Output Dirt (bottom) ---
    {
        auto dArea = delayRect.reduced(6, 20);
        auto toggleRow = dArea.removeFromTop(20);
        dlyPP->button.setBounds(toggleRow.removeFromLeft(toggleRow.getWidth() / 2).reduced(2, 0));
        dlyHardPP->button.setBounds(toggleRow.reduced(2, 0));
        dArea.removeFromTop(2);

        auto row1 = dArea.removeFromTop(dArea.getHeight() / 2);
        auto row2 = dArea;
        const int kw4 = row1.getWidth() / 4;
        placeKnobCell(dlyTime[0], row1.removeFromLeft(kw4));
        placeKnobCell(dlyLvl[0],  row1.removeFromLeft(kw4));
        placeKnobCell(dlyTime[1], row1.removeFromLeft(kw4));
        placeKnobCell(dlyLvl[1],  row1.removeFromLeft(kw4));
        placeKnobCell(dlyTime[2], row2.removeFromLeft(kw4));
        placeKnobCell(dlyLvl[2],  row2.removeFromLeft(kw4));
        placeKnobCell(dlyFb,      row2.removeFromLeft(kw4));
        placeKnobCell(dlyDamp,    row2.removeFromLeft(kw4));
    }
    {
        auto dirtRow = dirtRect.reduced(6, 22);
        const int kwD = dirtRow.getWidth() / 3;
        placeKnobCell(dirtDec,   dirtRow.removeFromLeft(kwD));
        placeKnobCell(dirtHack,  dirtRow.removeFromLeft(kwD));
        placeKnobCell(dirtDrive, dirtRow.removeFromLeft(kwD));
    }

    // Ensure unused layout warning stays zero
    layoutKnob(nullptr, {});
}
