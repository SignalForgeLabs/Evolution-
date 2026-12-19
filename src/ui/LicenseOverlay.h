#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <memory>

#include "../licensing/SfalLicenseManager.h"
#include "EvolverLookAndFeel.h"

namespace sfal::ui {

// =============================================================================
// 1. Slim Trial Banner (Sits under Header Bar while TrialActive / TrialExpired)
// =============================================================================
class TrialBannerComponent final : public juce::Component {
public:
    TrialBannerComponent(sfal::licensing::SfalLicenseManager& mgr,
                         std::function<void()> onActivateClick)
        : licenseManager(mgr), onActivate(std::move(onActivateClick)) {
        activateBtn.setButtonText("ACTIVATE .SFALIC");
        activateBtn.setColour(juce::TextButton::buttonColourId,   Palette::KnobBodyDark);
        activateBtn.setColour(juce::TextButton::buttonOnColourId, Palette::KnobBodyLight);
        activateBtn.setColour(juce::TextButton::textColourOffId,  Palette::CyanLED);
        activateBtn.onClick = [this]() {
            if (onActivate) onActivate();
        };
        addAndMakeVisible(activateBtn);

        buyBtn.setButtonText("BUY LICENSE");
        buyBtn.setColour(juce::TextButton::buttonColourId,   Palette::KnobBodyDark);
        buyBtn.setColour(juce::TextButton::buttonOnColourId, Palette::KnobBodyLight);
        buyBtn.setColour(juce::TextButton::textColourOffId,  Palette::AmberLED);
        buyBtn.onClick = []() {
            juce::URL("https://sfalabs.digital").launchInDefaultBrowser();
        };
        addAndMakeVisible(buyBtn);

        refreshVisibility();
    }

    void refreshVisibility() {
        const auto st = licenseManager.getStatus();
        setVisible(st != sfal::licensing::LicenseStatus::Licensed);
        repaint();
    }

    void paint(juce::Graphics& g) override {
        const auto bounds = getLocalBounds();
        const bool expired = (licenseManager.getStatus() == sfal::licensing::LicenseStatus::TrialExpired);
        const juce::Colour accent = expired ? Palette::RedLED : Palette::AmberLED;

        g.setColour(Palette::TrackBg);
        g.fillRect(bounds);
        g.setColour(accent.withAlpha(0.45f));
        g.drawHorizontalLine(bounds.getBottom() - 1, 0.0f, static_cast<float>(bounds.getWidth()));

        // Glowing status dot
        g.setColour(accent);
        g.fillEllipse(12.0f, static_cast<float>(bounds.getCentreY()) - 3.5f, 7.0f, 7.0f);

        const int days = licenseManager.getTrialDaysRemaining();
        const juce::String msg = expired
            ? "TRIAL EXPIRED — DEMO SILENCE ACTIVE (LOAD .SFALIC TO UNLOCK)"
            : ("7-DAY TRIAL ACTIVE — " + juce::String(days) + (days == 1 ? " DAY REMAINING" : " DAYS REMAINING"));

        g.setColour(accent);
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        g.drawText(msg, 28, 0, bounds.getWidth() - 280, bounds.getHeight(),
                   juce::Justification::centredLeft);
    }

    void resized() override {
        auto r = getLocalBounds().reduced(8, 3);
        buyBtn.setBounds(r.removeFromRight(104).reduced(2, 0));
        activateBtn.setBounds(r.removeFromRight(130).reduced(2, 0));
    }

private:
    sfal::licensing::SfalLicenseManager& licenseManager;
    std::function<void()> onActivate;
    juce::TextButton activateBtn;
    juce::TextButton buyBtn;
};

// =============================================================================
// 2. License Activation Overlay (Modal Card over Dimmed Faceplate)
// =============================================================================
class LicenseActivationOverlay final : public juce::Component {
public:
    LicenseActivationOverlay(sfal::licensing::SfalLicenseManager& mgr,
                             std::function<void()> onLicenseChanged)
        : licenseManager(mgr), onChanged(std::move(onLicenseChanged)) {
        setInterceptsMouseClicks(true, true);

        loadBtn.setButtonText("LOAD .SFALIC LICENSE FILE");
        loadBtn.setColour(juce::TextButton::buttonColourId,   Palette::KnobBodyDark);
        loadBtn.setColour(juce::TextButton::buttonOnColourId, Palette::KnobBodyLight);
        loadBtn.setColour(juce::TextButton::textColourOffId,  Palette::CyanLED);
        loadBtn.onClick = [this]() { openLicenseChooser(); };
        addAndMakeVisible(loadBtn);

        buyBtn.setButtonText("GET LICENSE AT SFALABS.DIGITAL");
        buyBtn.setColour(juce::TextButton::buttonColourId,   Palette::KnobBodyDark);
        buyBtn.setColour(juce::TextButton::buttonOnColourId, Palette::KnobBodyLight);
        buyBtn.setColour(juce::TextButton::textColourOffId,  Palette::AmberLED);
        buyBtn.onClick = []() {
            juce::URL("https://sfalabs.digital").launchInDefaultBrowser();
        };
        addAndMakeVisible(buyBtn);

        closeBtn.setButtonText("CLOSE");
        closeBtn.setColour(juce::TextButton::buttonColourId,   Palette::TrackBg);
        closeBtn.setColour(juce::TextButton::buttonOnColourId, Palette::KnobBodyDark);
        closeBtn.setColour(juce::TextButton::textColourOffId,  Palette::DimText);
        closeBtn.onClick = [this]() { setVisible(false); };
        addAndMakeVisible(closeBtn);

        statusLabel.setJustificationType(juce::Justification::centred);
        statusLabel.setFont(juce::FontOptions(12.5f, juce::Font::bold));
        addAndMakeVisible(statusLabel);

        syncStatusText();
    }

    void syncStatusText() {
        const auto st = licenseManager.getStatus();
        if (st == sfal::licensing::LicenseStatus::Licensed) {
            statusLabel.setColour(juce::Label::textColourId, Palette::CyanLED);
            statusLabel.setText("ACTIVATED — Licensed to " + licenseManager.getLicensedOwner(),
                                juce::dontSendNotification);
            closeBtn.setButtonText("CLOSE");
        } else if (st == sfal::licensing::LicenseStatus::TrialActive) {
            const int days = licenseManager.getTrialDaysRemaining();
            statusLabel.setColour(juce::Label::textColourId, Palette::AmberLED);
            statusLabel.setText("Trial Active: " + juce::String(days) +
                                (days == 1 ? " day remaining" : " days remaining"),
                                juce::dontSendNotification);
            closeBtn.setButtonText("CONTINUE TRIAL");
        } else {
            statusLabel.setColour(juce::Label::textColourId, Palette::RedLED);
            statusLabel.setText("7-Day Trial Expired — Load your .sfalic file to unlock full audio.",
                                juce::dontSendNotification);
            closeBtn.setButtonText("CONTINUE IN DEMO MODE");
        }
    }

    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colours::black.withAlpha(0.76f));

        const auto card = getCardBounds().toFloat();
        g.setColour(Palette::PanelBg);
        g.fillRoundedRectangle(card, 8.0f);
        g.setColour(Palette::CyanLED.withAlpha(0.65f));
        g.drawRoundedRectangle(card, 8.0f, 1.5f);

        g.setColour(Palette::SilkscreenText);
        g.setFont(juce::FontOptions(18.0f, juce::Font::bold));
        g.drawText("EVOLUTION POLY — LICENSE ACTIVATION",
                   card.toNearestInt().removeFromTop(52),
                   juce::Justification::centred);

        g.setColour(Palette::DimText);
        g.setFont(juce::FontOptions(12.0f));
        g.drawText("Select your offline Ed25519 .sfalic license file. No dongles or background services.",
                   card.toNearestInt().withTrimmedTop(44).removeFromTop(28),
                   juce::Justification::centred);
    }

    void resized() override {
        auto inner = getCardBounds().reduced(28, 20);
        inner.removeFromTop(68);

        statusLabel.setBounds(inner.removeFromTop(30));
        inner.removeFromTop(14);

        loadBtn.setBounds(inner.removeFromTop(38));
        inner.removeFromTop(10);
        buyBtn.setBounds(inner.removeFromTop(34));
        inner.removeFromTop(14);
        closeBtn.setBounds(inner.removeFromTop(30));
    }

private:
    juce::Rectangle<int> getCardBounds() const {
        return getLocalBounds().withSizeKeepingCentre(480, 270);
    }

    void openLicenseChooser() {
        fileChooser = std::make_unique<juce::FileChooser>(
            "Select Evolution Poly License (.sfalic)",
            juce::File::getSpecialLocation(juce::File::userHomeDirectory),
            "*.sfalic");

        const auto chooserFlags = juce::FileBrowserComponent::openMode
                                | juce::FileBrowserComponent::canSelectFiles;

        juce::Component::SafePointer<LicenseActivationOverlay> safeThis(this);
        fileChooser->launchAsync(chooserFlags, [safeThis](const juce::FileChooser& fc) {
            if (!safeThis) return;
            const auto file = fc.getResult();
            if (!file.existsAsFile())
                return;

            if (safeThis->licenseManager.installLicenseFile(file)) {
                safeThis->syncStatusText();
                if (safeThis->onChanged) safeThis->onChanged();
            } else {
                safeThis->statusLabel.setColour(juce::Label::textColourId, Palette::RedLED);
                safeThis->statusLabel.setText("Invalid or mismatched .sfalic license file.",
                                              juce::dontSendNotification);
            }
        });
    }

    sfal::licensing::SfalLicenseManager& licenseManager;
    std::function<void()> onChanged;

    juce::Label      statusLabel;
    juce::TextButton loadBtn;
    juce::TextButton buyBtn;
    juce::TextButton closeBtn;
    std::unique_ptr<juce::FileChooser> fileChooser;
};

} // namespace sfal::ui
