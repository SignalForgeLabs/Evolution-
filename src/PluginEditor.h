#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <memory>
#include <vector>

#include "PluginProcessor.h"
#include "ui/EvolverLookAndFeel.h"
#include "ui/LicenseOverlay.h"
#include "ui/SplitLayerKeyboard.h"
#include "ui/StandaloneSetupOverlay.h"
#include "ui/StereoScope.h"

class EvolutionPolyAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                                private juce::Timer
{
public:
    explicit EvolutionPolyAudioProcessorEditor(EvolutionPolyAudioProcessor&);
    ~EvolutionPolyAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    struct KnobControl {
        juce::Slider slider;
        juce::Label  label;
        std::unique_ptr<SliderAttachment> attachment;
    };

    struct ComboControl {
        juce::ComboBox box;
        juce::Label    label;
        std::unique_ptr<ComboAttachment> attachment;
    };

    struct ToggleControl {
        juce::ToggleButton button;
        std::unique_ptr<ButtonAttachment> attachment;
    };

    struct SequencerTab : public juce::Component {
        static constexpr int kNumLanes = 4;
        static constexpr int kNumSteps = 16;

        struct LaneUI {
            juce::Label nameLabel;
            juce::ComboBox destBox;
            juce::Slider lenSlider;
            juce::Slider depthSlider;
            juce::Slider slewSlider;
            std::array<juce::Slider, kNumSteps> stepSliders;
            std::array<juce::ToggleButton, kNumSteps> restButtons;

            std::unique_ptr<ComboAttachment> destAtt;
            std::unique_ptr<SliderAttachment> lenAtt;
            std::unique_ptr<SliderAttachment> depthAtt;
            std::unique_ptr<SliderAttachment> slewAtt;
            std::array<std::unique_ptr<SliderAttachment>, kNumSteps> stepAtts;
            std::array<std::unique_ptr<ButtonAttachment>, kNumSteps> restAtts;
            juce::Colour colour;
        };

        juce::Label divLabel;
        juce::Slider divSlider;
        std::unique_ptr<SliderAttachment> divAtt;
        std::array<LaneUI, kNumLanes> lanes;

        explicit SequencerTab(juce::AudioProcessorValueTreeState& apvts);
        void paint(juce::Graphics& g) override;
        void resized() override;
    };

    struct ModMatrixTab : public juce::Component {
        static constexpr int kNumSlots = 8;
        struct SlotUI {
            juce::Label indexLabel;
            juce::ComboBox srcBox;
            juce::ComboBox destBox;
            juce::Slider amtSlider;
            std::unique_ptr<ComboAttachment> srcAtt;
            std::unique_ptr<ComboAttachment> destAtt;
            std::unique_ptr<SliderAttachment> amtAtt;
        };
        std::array<SlotUI, kNumSlots> slots;

        explicit ModMatrixTab(juce::AudioProcessorValueTreeState& apvts);
        void paint(juce::Graphics& g) override;
        void resized() override;
    };

    struct SplitLayerTab : public juce::Component {
        struct PartRowUI {
            juce::Label nameLabel;
            juce::ComboBox patchBox;
            juce::ToggleButton enabledBtn, localBtn, seqEnBtn;
            juce::Slider velLoSlider, velHiSlider, transposeSlider;
            juce::Slider levelSlider, panSlider;
            juce::ComboBox midiChBox, midiOutBox;

            std::unique_ptr<ButtonAttachment> enabledAtt, localAtt, seqEnAtt;
            std::unique_ptr<SliderAttachment> velLoAtt, velHiAtt, transposeAtt;
            std::unique_ptr<SliderAttachment> levelAtt, panAtt;
            std::unique_ptr<ComboAttachment>  midiChAtt, midiOutAtt;
            juce::Colour colour;
        };

        sfal::ui::SplitLayerKeyboard keyMap;
        std::array<PartRowUI, 4> rows;

        explicit SplitLayerTab(EvolutionPolyAudioProcessor& proc);
        void paint(juce::Graphics& g) override;
        void resized() override;
    };

    void timerCallback() override;
    void populatePresetMenu();
    void stepPreset(int delta);
    void triggerSavePreset();
    void triggerLoadPreset();

    KnobControl* addKnob(const juce::String& paramId, const juce::String& name, juce::Colour accent);
    ComboControl* addCombo(const juce::String& paramId, const juce::String& name);
    ToggleControl* addToggle(const juce::String& paramId, const juce::String& text, juce::Colour ledColor);

    void drawPanel(juce::Graphics& g, juce::Rectangle<int> bounds, const juce::String& title, juce::Colour accent) const;

    EvolutionPolyAudioProcessor& processor;
    sfal::ui::EvolverLookAndFeel lnf;

    // Header
    juce::TextButton prevPresetBtn { "<" };
    juce::ComboBox   presetBox;
    juce::TextButton nextPresetBtn { ">" };
    juce::TextButton savePresetBtn { "SAVE" };
    juce::TextButton loadPresetBtn { "LOAD" };
    juce::TextButton audioMidiBtn  { "I/O" };
    std::unique_ptr<juce::FileChooser> fileChooser;
    ComboControl* voiceModeCtrl = nullptr;
    std::array<juce::ToggleButton, 4> comboPartBtns;
    ToggleControl* comboMultiChCtrl = nullptr;
    KnobControl* masterGainCtrl = nullptr;
    KnobControl* glideCtrl      = nullptr;
    KnobControl* slopCtrl       = nullptr;
    sfal::ui::StereoScopeComponent stereoScope;
    float displayMeterL = 0.0f;
    float displayMeterR = 0.0f;

    // Owned controls
    std::vector<std::unique_ptr<KnobControl>>   knobs;
    std::vector<std::unique_ptr<ComboControl>>  combos;
    std::vector<std::unique_ptr<ToggleControl>> toggles;

    // Upper Deck References for clean layout
    // Osc 1-2 (Analog) & Osc 3-4 (Digital)
    std::array<ComboControl*, 2> oscWave{}, digTable{};
    std::array<std::array<KnobControl*, 4>, 2> oscKnobs{}; // semi, fine, pw, lvl
    std::array<std::array<KnobControl*, 5>, 2> digKnobs{}; // semi, fine, fm, ring, lvl

    // Filter & Tuned Feedback
    KnobControl *fltCut{}, *fltSplit{}, *fltRes{}, *fltEnv{}, *fltKey{}, *hpfCut{};
    ToggleControl* flt4Pole{};
    KnobControl *fbFreq{}, *fbAmt{}, *fbDrive{}, *fbDamp{};

    // Envelopes (3 x ADSR)
    std::array<std::array<KnobControl*, 4>, 3> envKnobs{};

    // LFOs (4)
    std::array<KnobControl*, 4>   lfoRate{}, lfoAmt{};
    std::array<ComboControl*, 4>  lfoShape{}, lfoDest{};
    std::array<ToggleControl*, 4> lfoSync{}, lfoKeySync{};

    // Delay & Dirt
    std::array<KnobControl*, 3> dlyTime{}, dlyLvl{};
    KnobControl *dlyFb{}, *dlyDamp{};
    ToggleControl *dlyPP{}, *dlyHardPP{};
    KnobControl *dirtDec{}, *dirtHack{}, *dirtDrive{};

    // Lower Tabbed Bay
    juce::TabbedComponent lowerTabs { juce::TabbedButtonBar::TabsAtTop };
    std::unique_ptr<SequencerTab>  seqTab;
    std::unique_ptr<ModMatrixTab>  modTab;
    std::unique_ptr<SplitLayerTab> splitTab;

    // Playable 88-key keyboard (A0 = 21 .. C8 = 108)
    juce::MidiKeyboardComponent midiKeyboard;

    // Trial Banner, License Activation & Standalone Audio/MIDI Setup Overlays
    std::unique_ptr<sfal::ui::TrialBannerComponent>     trialBanner;
    std::unique_ptr<sfal::ui::LicenseActivationOverlay> licenseOverlay;
    std::unique_ptr<sfal::ui::StandaloneSetupOverlay>   setupOverlay;

    // Cached faceplate image (2x Retina PNG from BinaryData)
    juce::Image faceplateImage;

    // Cached panel bounds for painting
    juce::Rectangle<int> osc12Rect, osc34Rect, filterRect, feedbackRect, envPanelBounds, delayRect, dirtRect;
    juce::Rectangle<int> meterBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EvolutionPolyAudioProcessorEditor)
};
