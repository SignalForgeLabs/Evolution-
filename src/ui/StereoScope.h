#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include "EvolverLookAndFeel.h"

namespace sfal::ui {

// Wait-free SPSC ring buffer: audio thread writes, UI thread snapshots latest N samples
class LockFreeStereoScopeFifo {
public:
    static constexpr size_t kCapacity = 2048; // Power of 2
    static constexpr size_t kMask     = kCapacity - 1;

    // Call from processBlock() — strictly wait-free, zero allocations
    inline void pushBlock(const float* left, const float* right, int numSamples) noexcept {
        size_t w = writeIndex.load(std::memory_order_relaxed);
        for (int i = 0; i < numSamples; ++i) {
            bufferL[w & kMask] = left[i];
            bufferR[w & kMask] = right[i];
            ++w;
        }
        writeIndex.store(w, std::memory_order_release);
    }

    // Call from UI thread (Timer) to grab the most recent N samples in chronological order
    void copyLatest(float* destL, float* destR, size_t count) const noexcept {
        const size_t w = writeIndex.load(std::memory_order_acquire);
        const size_t start = w - count;
        for (size_t i = 0; i < count; ++i) {
            const size_t idx = (start + i) & kMask;
            destL[i] = bufferL[idx];
            destR[i] = bufferR[idx];
        }
    }

private:
    std::array<float, kCapacity> bufferL{};
    std::array<float, kCapacity> bufferR{};
    std::atomic<size_t> writeIndex { 0 };
};

class StereoScopeComponent final : public juce::Component,
                                   public juce::SettableTooltipClient,
                                   private juce::Timer {
public:
    enum class Mode { Oscilloscope, Lissajous };

    explicit StereoScopeComponent(LockFreeStereoScopeFifo& sourceFifo)
        : fifo(sourceFifo) {
        setTooltip("Click to toggle Stereo Scope / Lissajous Phase Meter");
        startTimerHz(45);
    }

    ~StereoScopeComponent() override {
        stopTimer();
    }

    void mouseUp(const juce::MouseEvent&) override {
        mode = (mode == Mode::Oscilloscope) ? Mode::Lissajous : Mode::Oscilloscope;
        repaint();
    }

    void paint(juce::Graphics& g) override {
        const auto bounds = getLocalBounds().toFloat().reduced(0.5f);

        // Recessed OLED screen background
        g.setColour(Palette::TrackBg);
        g.fillRoundedRectangle(bounds, 4.0f);
        g.setColour(Palette::PanelBorder);
        g.drawRoundedRectangle(bounds, 4.0f, 1.0f);

        const auto plot = bounds.reduced(3.0f);
        g.saveState();
        g.reduceClipRegion(plot.toNearestInt());

        if (mode == Mode::Oscilloscope)
            drawOscilloscope(g, plot);
        else
            drawLissajous(g, plot);

        g.restoreState();

        // Tiny mode badge in top-right corner
        g.setColour(Palette::DimText.withAlpha(0.75f));
        g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
        g.drawText(mode == Mode::Oscilloscope ? "L/R" : "XY",
                   bounds.reduced(4.0f, 2.0f).toNearestInt(),
                   juce::Justification::topRight);
    }

private:
    static constexpr size_t kSnapshotSize = 512;

    void timerCallback() override {
        fifo.copyLatest(snapL.data(), snapR.data(), kSnapshotSize);
        repaint();
    }

    void drawOscilloscope(juce::Graphics& g, juce::Rectangle<float> area) const {
        const float midY = area.getCentreY();
        const float halfH = area.getHeight() * 0.44f;

        // Subtle center zero-line
        g.setColour(Palette::PanelBorder.withAlpha(0.55f));
        g.drawHorizontalLine(static_cast<int>(midY), area.getX(), area.getRight());

        // Simple rising zero-crossing trigger on L channel to stabilize waveform
        size_t triggerIdx = 0;
        constexpr size_t kDrawSamples = 256;
        for (size_t i = 1; i < kSnapshotSize - kDrawSamples; ++i) {
            if (snapL[i - 1] <= 0.0f && snapL[i] > 0.0f) {
                triggerIdx = i;
                break;
            }
        }

        juce::Path pathL, pathR;
        const float xStep = area.getWidth() / static_cast<float>(kDrawSamples - 1);

        for (size_t i = 0; i < kDrawSamples; ++i) {
            const float x = area.getX() + static_cast<float>(i) * xStep;
            const float yL = midY - std::clamp(snapL[triggerIdx + i], -1.0f, 1.0f) * halfH;
            const float yR = midY - std::clamp(snapR[triggerIdx + i], -1.0f, 1.0f) * halfH;

            if (i == 0) {
                pathL.startNewSubPath(x, yL);
                pathR.startNewSubPath(x, yR);
            } else {
                pathL.lineTo(x, yL);
                pathR.lineTo(x, yR);
            }
        }

        // Draw Right (Amber) behind Left (Cyan)
        g.setColour(Palette::AmberLED.withAlpha(0.80f));
        g.strokePath(pathR, juce::PathStrokeType(1.3f));

        g.setColour(Palette::CyanLED.withAlpha(0.95f));
        g.strokePath(pathL, juce::PathStrokeType(1.4f));
    }

    void drawLissajous(juce::Graphics& g, juce::Rectangle<float> area) const {
        const float cx = area.getCentreX();
        const float cy = area.getCentreY();
        const float scale = std::min(area.getWidth(), area.getHeight()) * 0.45f;

        // M/S crosshairs (Vertical = Mono/Mid, Horizontal = Stereo/Side)
        g.setColour(Palette::PanelBorder.withAlpha(0.5f));
        g.drawVerticalLine(static_cast<int>(cx), area.getY(), area.getBottom());
        g.drawHorizontalLine(static_cast<int>(cy), area.getX(), area.getRight());

        juce::Path xyPath;
        constexpr float kInvSqrt2 = 0.70710678f;

        for (size_t i = 0; i < kSnapshotSize; ++i) {
            const float L = snapL[i];
            const float R = snapR[i];

            // Rotate 45 deg: X = Side (L - R), Y = Mid (L + R)
            const float x = cx + (L - R) * kInvSqrt2 * scale;
            const float y = cy - (L + R) * kInvSqrt2 * scale;

            if (i == 0) xyPath.startNewSubPath(x, y);
            else        xyPath.lineTo(x, y);
        }

        // Soft phosphor glow + crisp core
        g.setColour(Palette::CyanLED.withAlpha(0.22f));
        g.strokePath(xyPath, juce::PathStrokeType(3.0f));
        g.setColour(Palette::CyanLED.withAlpha(0.90f));
        g.strokePath(xyPath, juce::PathStrokeType(1.1f));
    }

    LockFreeStereoScopeFifo& fifo;
    Mode mode { Mode::Oscilloscope };
    std::array<float, kSnapshotSize> snapL{};
    std::array<float, kSnapshotSize> snapR{};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StereoScopeComponent)
};

} // namespace sfal::ui
