#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "EvolverLookAndFeel.h"

#if defined(JucePlugin_Build_Standalone) && JucePlugin_Build_Standalone
    #include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#endif

namespace sfal::ui {

class StandaloneSetupOverlay final : public juce::Component
#if defined(JucePlugin_Build_Standalone) && JucePlugin_Build_Standalone
                                   , private juce::ChangeListener
#endif
{
public:
    StandaloneSetupOverlay() {
        setInterceptsMouseClicks(true, true);

        closeBtn.setButtonText("DONE");
        closeBtn.setColour(juce::TextButton::buttonColourId,   Palette::KnobBodyDark);
        closeBtn.setColour(juce::TextButton::buttonOnColourId, Palette::KnobBodyLight);
        closeBtn.setColour(juce::TextButton::textColourOffId,  Palette::CyanLED);
        closeBtn.onClick = [this]() {
#if defined(JucePlugin_Build_Standalone) && JucePlugin_Build_Standalone
            if (auto* holder = juce::StandalonePluginHolder::getInstance())
                holder->saveAudioDeviceState();
#endif
            setVisible(false);
        };
        addAndMakeVisible(closeBtn);

#if defined(JucePlugin_Build_Standalone) && JucePlugin_Build_Standalone
        if (auto* holder = juce::StandalonePluginHolder::getInstance()) {
            holder->deviceManager.addChangeListener(this);
            syncMidiOutput(holder);

            selector = std::make_unique<juce::AudioDeviceSelectorComponent>(
                holder->deviceManager,
                0, 0,   // min/max audio inputs (synth needs none)
                2, 2,   // min/max audio outputs (stereo)
                true,   // showMidiInputOptions
                true,   // showMidiOutputSelector
                true,   // showChannelsAsStereoPairs
                false   // hideAdvancedOptionsWithButton
            );
            addAndMakeVisible(*selector);
        }
#endif
    }

    ~StandaloneSetupOverlay() override {
#if defined(JucePlugin_Build_Standalone) && JucePlugin_Build_Standalone
        if (auto* holder = juce::StandalonePluginHolder::getInstance())
            holder->deviceManager.removeChangeListener(this);
#endif
    }

    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colours::black.withAlpha(0.76f));

        const auto card = getCardBounds().toFloat();
        g.setColour(Palette::PanelBg);
        g.fillRoundedRectangle(card, 8.0f);
        g.setColour(Palette::CyanLED.withAlpha(0.65f));
        g.drawRoundedRectangle(card, 8.0f, 1.5f);

        g.setColour(Palette::SilkscreenText);
        g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
        g.drawText("AUDIO & MIDI SETUP (STANDALONE)",
                   card.toNearestInt().removeFromTop(46),
                   juce::Justification::centred);
    }

    void resized() override {
        auto inner = getCardBounds().reduced(20, 14);
        inner.removeFromTop(38);
        closeBtn.setBounds(inner.removeFromBottom(32).withSizeKeepingCentre(120, 30));
        inner.removeFromBottom(8);

        if (selector)
            selector->setBounds(inner);
    }

private:
    juce::Rectangle<int> getCardBounds() const {
        return getLocalBounds().withSizeKeepingCentre(560, 480);
    }

#if defined(JucePlugin_Build_Standalone) && JucePlugin_Build_Standalone
    void changeListenerCallback(juce::ChangeBroadcaster*) override {
        if (auto* holder = juce::StandalonePluginHolder::getInstance())
            syncMidiOutput(holder);
    }

    // Critical: wire the selected default MIDI Output device to AudioProcessorPlayer
    static void syncMidiOutput(juce::StandalonePluginHolder* holder) {
        if (auto* midiOut = holder->deviceManager.getDefaultMidiOutput())
            holder->player.setMidiOutput(midiOut);
        else
            holder->player.setMidiOutput(nullptr);
    }
#endif

    std::unique_ptr<juce::AudioDeviceSelectorComponent> selector;
    juce::TextButton closeBtn;
};

} // namespace sfal::ui
