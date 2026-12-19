#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>
#include <array>
#include <cmath>
#include "EvolverLookAndFeel.h"

namespace sfal::ui {

class SplitLayerKeyboard final : public juce::Component,
                                 private juce::Timer {
public:
    // Full 99-key span: C0 (MIDI 12) through D8 (MIDI 110)
    static constexpr int kMinNote = 12;
    static constexpr int kMaxNote = 110;
    static constexpr int kNumKeys = (kMaxNote - kMinNote) + 1; // 99 keys

    explicit SplitLayerKeyboard(juce::AudioProcessorValueTreeState& state)
        : apvts(state) {
        for (std::size_t i = 0; i < 4; ++i) {
            const juce::String pre = "part" + juce::String(static_cast<int>(i) + 1) + "_";
            keyLoParams[i] = apvts.getParameter(pre + "key_lo");
            keyHiParams[i] = apvts.getParameter(pre + "key_hi");
            enParams[i]    = apvts.getParameter(pre + "enabled");
        }
        startTimerHz(24);
    }

    ~SplitLayerKeyboard() override {
        stopTimer();
    }

    void paint(juce::Graphics& g) override {
        const auto bounds = getLocalBounds().toFloat();
        g.setColour(Palette::TrackBg);
        g.fillRoundedRectangle(bounds, 4.0f);
        g.setColour(Palette::PanelBorder);
        g.drawRoundedRectangle(bounds.reduced(0.5f), 4.0f, 1.0f);

        const auto lanesArea = getLanesArea();
        const auto kbArea    = getKeyboardArea();

        // 1. Draw the 4 draggable Part stripes (A, B, C, D)
        const std::array<juce::Colour, 4> laneColours {
            Palette::CyanLED, Palette::AmberLED, Palette::CyanLED.brighter(0.35f), Palette::RedLED
        };
        const std::array<const char*, 4> laneNames { "A", "B", "C", "D" };

        const float laneH = lanesArea.getHeight() / 4.0f;

        for (std::size_t i = 0; i < 4; ++i) {
            const auto row = juce::Rectangle<float>(
                lanesArea.getX(), lanesArea.getY() + static_cast<float>(i) * laneH,
                lanesArea.getWidth(), laneH).reduced(0.0f, 1.0f);

            // Subtle lane track background
            g.setColour(Palette::PanelBg.withAlpha(0.45f));
            g.fillRect(row);

            const int lo = getNoteValue(keyLoParams[i], kMinNote);
            const int hi = std::max(lo, getNoteValue(keyHiParams[i], kMaxNote));
            const bool enabled = (enParams[i] == nullptr) || (enParams[i]->getValue() > 0.5f);

            const float x1 = noteToX(lo, lanesArea);
            const float x2 = noteToX(hi + 1, lanesArea);
            const auto bar = juce::Rectangle<float>(x1, row.getY() + 1.0f,
                                                    std::max(6.0f, x2 - x1), row.getHeight() - 2.0f);

            const juce::Colour col = enabled ? laneColours[i] : Palette::DimText.withAlpha(0.35f);

            // Filled zone stripe
            g.setColour(col.withAlpha(enabled ? 0.30f : 0.12f));
            g.fillRoundedRectangle(bar, 2.5f);
            g.setColour(col.withAlpha(enabled ? 0.90f : 0.35f));
            g.drawRoundedRectangle(bar, 2.5f, 1.2f);

            // Left & right draggable resize handles
            g.setColour(col);
            g.fillRect(bar.getX(), bar.getY(), 3.0f, bar.getHeight());
            g.fillRect(bar.getRight() - 3.0f, bar.getY(), 3.0f, bar.getHeight());

            // Label inside stripe if wide enough
            if (bar.getWidth() > 46.0f) {
                g.setColour(enabled ? Palette::SilkscreenText : Palette::DimText);
                g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
                const juce::String text = juce::String(laneNames[i]) + ": "
                    + juce::MidiMessage::getMidiNoteName(lo, true, true, 3) + "-"
                    + juce::MidiMessage::getMidiNoteName(hi, true, true, 3);
                g.drawFittedText(text, bar.reduced(5.0f, 0.0f).toNearestInt(),
                                 juce::Justification::centred, 1);
            }

            // Vertical guide lines dropping onto the 99-key keyboard while actively dragging
            if (dragLane == static_cast<int>(i) && dragMode != DragMode::None) {
                g.setColour(col.withAlpha(0.65f));
                g.drawVerticalLine(static_cast<int>(x1), row.getY(), kbArea.getBottom());
                g.drawVerticalLine(static_cast<int>(x2), row.getY(), kbArea.getBottom());
            }
        }

        // 2. Draw the 99-Key Keyboard (C0..D8) aligned 1:1 with the stripes above
        draw99KeyKeyboard(g, kbArea);
    }

    void mouseMove(const juce::MouseEvent& e) override {
        int lane = -1;
        auto mode = hitTestLane(e.position, lane);

        if (mode == DragMode::ResizeLow || mode == DragMode::ResizeHigh)
            setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
        else if (mode == DragMode::MoveSpan)
            setMouseCursor(juce::MouseCursor::DraggingHandCursor);
        else
            setMouseCursor(juce::MouseCursor::NormalCursor);
    }

    void mouseDown(const juce::MouseEvent& e) override {
        dragLane = -1;
        dragMode = hitTestLane(e.position, dragLane);
        if (dragLane < 0) return;

        const auto li = static_cast<std::size_t>(dragLane);
        dragAnchorNote = xToNote(e.position.x, getLanesArea());
        dragStartLo    = getNoteValue(keyLoParams[li], kMinNote);
        dragStartHi    = getNoteValue(keyHiParams[li], kMaxNote);

        if (dragMode == DragMode::DrawNew) {
            setNoteValue(keyLoParams[li], dragAnchorNote);
            setNoteValue(keyHiParams[li], dragAnchorNote);
        }
        repaint();
    }

    void mouseDrag(const juce::MouseEvent& e) override {
        if (dragLane < 0 || dragMode == DragMode::None) return;

        const auto li = static_cast<std::size_t>(dragLane);
        const int curNote = xToNote(e.position.x, getLanesArea());

        if (dragMode == DragMode::ResizeLow) {
            setNoteValue(keyLoParams[li], std::min(curNote, dragStartHi));
        } else if (dragMode == DragMode::ResizeHigh) {
            setNoteValue(keyHiParams[li], std::max(curNote, dragStartLo));
        } else if (dragMode == DragMode::MoveSpan) {
            const int span = dragStartHi - dragStartLo;
            const int delta = curNote - dragAnchorNote;
            const int newLo = std::clamp(dragStartLo + delta, kMinNote, kMaxNote - span);
            setNoteValue(keyLoParams[li], newLo);
            setNoteValue(keyHiParams[li], newLo + span);
        } else if (dragMode == DragMode::DrawNew) {
            setNoteValue(keyLoParams[li], std::min(dragAnchorNote, curNote));
            setNoteValue(keyHiParams[li], std::max(dragAnchorNote, curNote));
        }
        repaint();
    }

    void mouseUp(const juce::MouseEvent&) override {
        dragLane = -1;
        dragMode = DragMode::None;
        repaint();
    }

    void mouseDoubleClick(const juce::MouseEvent& e) override {
        const auto lanesArea = getLanesArea();
        if (!lanesArea.contains(e.position)) return;

        const int lane = std::clamp(static_cast<int>((e.position.y - lanesArea.getY()) / (lanesArea.getHeight() / 4.0f)), 0, 3);
        const auto li = static_cast<std::size_t>(lane);
        setNoteValue(keyLoParams[li], kMinNote);
        setNoteValue(keyHiParams[li], kMaxNote);
        repaint();
    }

private:
    enum class DragMode { None, ResizeLow, ResizeHigh, MoveSpan, DrawNew };

    void timerCallback() override {
        if (dragMode == DragMode::None)
            repaint();
    }

    juce::Rectangle<float> getLanesArea() const noexcept {
        auto r = getLocalBounds().toFloat().reduced(4.0f, 3.0f);
        return r.removeFromTop(r.getHeight() * 0.64f);
    }

    juce::Rectangle<float> getKeyboardArea() const noexcept {
        auto r = getLocalBounds().toFloat().reduced(4.0f, 3.0f);
        r.removeFromTop(r.getHeight() * 0.64f + 2.0f);
        return r;
    }

    static float noteToX(int note, juce::Rectangle<float> area) noexcept {
        const float norm = static_cast<float>(note - kMinNote) / static_cast<float>(kNumKeys);
        return area.getX() + norm * area.getWidth();
    }

    static int xToNote(float x, juce::Rectangle<float> area) noexcept {
        const float norm = (x - area.getX()) / std::max(1.0f, area.getWidth());
        return std::clamp(kMinNote + static_cast<int>(std::floor(norm * kNumKeys)), kMinNote, kMaxNote);
    }

    static bool isBlackKey(int midiNote) noexcept {
        const int n = midiNote % 12;
        return (n == 1 || n == 3 || n == 6 || n == 8 || n == 10);
    }

    void draw99KeyKeyboard(juce::Graphics& g, juce::Rectangle<float> area) const {
        const float keyW = area.getWidth() / static_cast<float>(kNumKeys);

        for (int n = kMinNote; n <= kMaxNote; ++n) {
            const float x = noteToX(n, area);
            const bool black = isBlackKey(n);

            if (!black) {
                g.setColour(juce::Colour(0xFFCFD6E0));
                g.fillRect(x, area.getY(), keyW - 0.5f, area.getHeight());
            } else {
                g.setColour(juce::Colour(0xFF9AA3B2));
                g.fillRect(x, area.getY(), keyW - 0.5f, area.getHeight());
                g.setColour(juce::Colour(0xFF161920));
                g.fillRect(x + 0.5f, area.getY(), std::max(1.0f, keyW - 1.0f), area.getHeight() * 0.64f);
            }

            if (n % 12 == 0) {
                g.setColour(Palette::ChassisBg);
                g.setFont(juce::FontOptions(8.0f, juce::Font::bold));
                const int oct = (n / 12) - 1;
                g.drawText("C" + juce::String(oct),
                           static_cast<int>(x), static_cast<int>(area.getBottom() - 10.0f),
                           16, 10, juce::Justification::centredLeft, false);
            }
        }
    }

    DragMode hitTestLane(juce::Point<float> pos, int& outLane) const noexcept {
        const auto lanesArea = getLanesArea();
        if (!lanesArea.contains(pos)) return DragMode::None;

        const float laneH = lanesArea.getHeight() / 4.0f;
        outLane = std::clamp(static_cast<int>((pos.y - lanesArea.getY()) / laneH), 0, 3);
        const auto li = static_cast<std::size_t>(outLane);

        const int lo = getNoteValue(keyLoParams[li], kMinNote);
        const int hi = std::max(lo, getNoteValue(keyHiParams[li], kMaxNote));

        const float x1 = noteToX(lo, lanesArea);
        const float x2 = noteToX(hi + 1, lanesArea);
        constexpr float kHandleTol = 7.0f;

        if (std::fabs(pos.x - x1) <= kHandleTol) return DragMode::ResizeLow;
        if (std::fabs(pos.x - x2) <= kHandleTol) return DragMode::ResizeHigh;
        if (pos.x > x1 && pos.x < x2)            return DragMode::MoveSpan;
        return DragMode::DrawNew;
    }

    static int getNoteValue(juce::RangedAudioParameter* param, int fallback) noexcept {
        if (param == nullptr) return fallback;
        return std::clamp(static_cast<int>(std::round(param->convertFrom0to1(param->getValue()))),
                          kMinNote, kMaxNote);
    }

    static void setNoteValue(juce::RangedAudioParameter* param, int note) {
        if (param == nullptr) return;
        const float norm = param->convertTo0to1(static_cast<float>(std::clamp(note, kMinNote, kMaxNote)));
        param->setValueNotifyingHost(norm);
    }

    juce::AudioProcessorValueTreeState& apvts;
    std::array<juce::RangedAudioParameter*, 4> keyLoParams{};
    std::array<juce::RangedAudioParameter*, 4> keyHiParams{};
    std::array<juce::RangedAudioParameter*, 4> enParams{};

    int      dragLane       = -1;
    DragMode dragMode       = DragMode::None;
    int      dragAnchorNote = 60;
    int      dragStartLo    = kMinNote;
    int      dragStartHi    = kMaxNote;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SplitLayerKeyboard)
};

} // namespace sfal::ui
