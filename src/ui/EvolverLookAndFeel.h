#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>
#include <cmath>

namespace sfal::ui {

namespace Palette {
    // Dave Smith Poly Evolver midnight-blue anodized aluminum palette
    inline const juce::Colour ChassisTop     { 0xFF162742 };
    inline const juce::Colour ChassisBottom  { 0xFF0A121F };
    inline const juce::Colour ChassisBg      { 0xFF0D1727 };
    inline const juce::Colour PanelFill      { 0x66070D17 }; // Translucent recessed bay
    inline const juce::Colour PanelBg        { 0xFF0D1624 };
    inline const juce::Colour PanelHeader    { 0xFF121F33 };
    inline const juce::Colour SilkscreenLine { 0xFF4A6B94 };
    inline const juce::Colour PanelBorder    { 0xFF334C6B };
    inline const juce::Colour SilkscreenText { 0xFFE2ECF8 };
    inline const juce::Colour DimText        { 0xFF8AA4C4 };
    inline const juce::Colour KnobBodyDark   { 0xFF131A26 };
    inline const juce::Colour KnobBodyLight  { 0xFF3A495F };
    inline const juce::Colour OledBg         { 0xFF04080E };
    inline const juce::Colour TrackBg        { 0xFF050A12 };

    inline const juce::Colour CyanLED        { 0xFF00E5FF };
    inline const juce::Colour AmberLED       { 0xFFFF9E00 };
    inline const juce::Colour EmeraldLED     { 0xFF3EE08E };
    inline const juce::Colour RedLED         { 0xFFFF3355 };
}

class EvolverLookAndFeel final : public juce::LookAndFeel_V4 {
public:
    EvolverLookAndFeel() {
        setColour(juce::ResizableWindow::backgroundColourId, Palette::ChassisBottom);
        setColour(juce::Label::textColourId,                 Palette::SilkscreenText);
        setColour(juce::Slider::rotarySliderFillColourId,    Palette::CyanLED);
        setColour(juce::Slider::trackColourId,               Palette::AmberLED);
        setColour(juce::Slider::textBoxTextColourId,         Palette::SilkscreenText);
        setColour(juce::Slider::textBoxBackgroundColourId,   Palette::OledBg);
        setColour(juce::Slider::textBoxOutlineColourId,      Palette::PanelBorder);
        setColour(juce::ComboBox::backgroundColourId,        Palette::OledBg);
        setColour(juce::ComboBox::textColourId,              Palette::CyanLED);
        setColour(juce::ComboBox::outlineColourId,           Palette::PanelBorder);
        setColour(juce::ComboBox::arrowColourId,             Palette::SilkscreenText);
        setColour(juce::PopupMenu::backgroundColourId,       Palette::PanelBg);
        setColour(juce::PopupMenu::textColourId,             Palette::SilkscreenText);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, Palette::CyanLED.withAlpha(0.22f));
        setColour(juce::PopupMenu::highlightedTextColourId,  Palette::CyanLED);
        setColour(juce::ToggleButton::textColourId,          Palette::SilkscreenText);
        setColour(juce::ToggleButton::tickColourId,          Palette::AmberLED);
        setColour(juce::TabbedButtonBar::tabOutlineColourId, Palette::SilkscreenLine.withAlpha(0.65f));
        setColour(juce::TabbedComponent::outlineColourId,    Palette::SilkscreenLine.withAlpha(0.65f));
        setColour(juce::TabbedComponent::backgroundColourId, Palette::PanelBg);
    }

    // =========================================================================
    // 0. Poly Evolver Brushed Midnight-Blue Faceplate + Walnut End-Cheeks
    // =========================================================================
    static void drawPolyEvolverFaceplate(juce::Graphics& g,
                                         juce::Rectangle<int> bounds,
                                         const juce::Image& optionalBgImage = {}) {
        const auto fBounds = bounds.toFloat();
        constexpr float cheekW = 24.0f;

        if (optionalBgImage.isValid()) {
            g.drawImage(optionalBgImage, fBounds, juce::RectanglePlacement::stretchToFit);
        } else {
            juce::ColourGradient metalGrad(Palette::ChassisTop, 0.0f, 0.0f,
                                           Palette::ChassisBottom, 0.0f, fBounds.getHeight(), false);
            g.setGradientFill(metalGrad);
            g.fillRect(fBounds);

            // Subtle horizontal brushed-metal micro-grain
            g.setColour(juce::Colours::white.withAlpha(0.018f));
            for (int y = 0; y < bounds.getHeight(); y += 3)
                g.drawHorizontalLine(y, cheekW, fBounds.getWidth() - cheekW);

            // Top & bottom metallic bevel edge
            g.setColour(juce::Colours::white.withAlpha(0.14f));
            g.drawHorizontalLine(0, cheekW, fBounds.getWidth() - cheekW);
            g.setColour(juce::Colours::black.withAlpha(0.65f));
            g.drawHorizontalLine(bounds.getHeight() - 1, cheekW, fBounds.getWidth() - cheekW);
        }

        // Walnut Hardwood End-Cheeks (Left & Right)
        auto drawWoodCheek = [&](juce::Rectangle<float> r, bool isLeft) {
            juce::ColourGradient wood(juce::Colour(0xFF5A371E), r.getX(), 0.0f,
                                      juce::Colour(0xFF2B170A), r.getRight(), 0.0f, false);
            g.setGradientFill(wood);
            g.fillRect(r);

            // Subtle vertical wood grain lines
            g.setColour(juce::Colour(0x24000000));
            for (float x = r.getX() + 3.0f; x < r.getRight(); x += 4.5f)
                g.drawVerticalLine(static_cast<int>(x), r.getY(), r.getBottom());

            // Subtle warm highlight along bevel edge
            g.setColour(juce::Colour(0x33D49B6A));
            g.drawVerticalLine(static_cast<int>(isLeft ? r.getRight() - 1.0f : r.getX()), r.getY(), r.getBottom());

            // Inner bevel shadow cast onto the metal faceplate
            const float edgeX = isLeft ? r.getRight() : r.getX() - 6.0f;
            juce::ColourGradient shadow(juce::Colours::black.withAlpha(isLeft ? 0.58f : 0.0f), edgeX, 0.0f,
                                        juce::Colours::black.withAlpha(isLeft ? 0.0f : 0.58f), edgeX + 6.0f, 0.0f, false);
            g.setGradientFill(shadow);
            g.fillRect(edgeX, r.getY(), 6.0f, r.getHeight());
        };

        drawWoodCheek({ 0.0f, 0.0f, cheekW, fBounds.getHeight() }, true);
        drawWoodCheek({ fBounds.getWidth() - cheekW, 0.0f, cheekW, fBounds.getHeight() }, false);

        // 4 Corner Recessed Hex Screws
        auto drawScrew = [&](float cx, float cy) {
            g.setColour(juce::Colours::black.withAlpha(0.6f));
            g.fillEllipse(cx - 5.5f, cy - 4.5f, 11.0f, 11.0f);
            juce::ColourGradient head(juce::Colour(0xFF4A5A70), cx - 3.0f, cy - 3.0f,
                                      juce::Colour(0xFF18202C), cx + 4.0f, cy + 4.0f, true);
            g.setGradientFill(head);
            g.fillEllipse(cx - 5.0f, cy - 5.0f, 10.0f, 10.0f);
            g.setColour(juce::Colours::black.withAlpha(0.75f));
            g.drawLine(cx - 3.0f, cy - 1.5f, cx + 3.0f, cy + 1.5f, 1.4f);
        };

        drawScrew(cheekW + 14.0f, 12.0f);
        drawScrew(fBounds.getWidth() - cheekW - 14.0f, 12.0f);
        drawScrew(cheekW + 14.0f, fBounds.getHeight() - 12.0f);
        drawScrew(fBounds.getWidth() - cheekW - 14.0f, fBounds.getHeight() - 12.0f);
    }

    // =========================================================================
    // 1. 3D Hardware Rotary Knob (cast shadow, knurled skirt, chamfered cap, LED arc)
    // =========================================================================
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float startAngle, float endAngle,
                          juce::Slider& slider) override {
        const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                   static_cast<float>(width), static_cast<float>(height)).reduced(2.5f);
        const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.44f;
        const float cx = bounds.getCentreX();
        const float cy = bounds.getCentreY();
        const float angle = startAngle + sliderPos * (endAngle - startAngle);
        const auto ledCol = slider.findColour(juce::Slider::rotarySliderFillColourId);

        // Background Track & Glowing LED Value Arc
        const float arcR = radius + 3.0f;
        juce::Path bgArc;
        bgArc.addCentredArc(cx, cy, arcR, arcR, 0.0f, startAngle, endAngle, true);
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.strokePath(bgArc, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        if (sliderPos > 0.001f) {
            juce::Path valArc;
            valArc.addCentredArc(cx, cy, arcR, arcR, 0.0f, startAngle, angle, true);
            g.setColour(ledCol.withAlpha(0.28f));
            g.strokePath(valArc, juce::PathStrokeType(4.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(ledCol);
            g.strokePath(valArc, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Soft Offset Drop Shadow (3D lift off the aluminum faceplate)
        g.setColour(juce::Colours::black.withAlpha(0.68f));
        g.fillEllipse(cx - radius + 1.5f, cy - radius + 3.2f, radius * 2.0f, radius * 2.0f);

        // Outer Knurled Skirt
        juce::ColourGradient skirtGrad(juce::Colour(0xFF343D4B), cx - radius, cy - radius,
                                       juce::Colour(0xFF0C1016), cx + radius, cy + radius, false);
        g.setGradientFill(skirtGrad);
        g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

        // Inner Chamfered Top Cap with top-left specular highlight
        const float capR = radius * 0.76f;
        juce::ColourGradient capGrad(juce::Colour(0xFF475366), cx - capR * 0.5f, cy - capR * 0.6f,
                                     juce::Colour(0xFF151A22), cx + capR * 0.6f, cy + capR * 0.7f, true);
        g.setGradientFill(capGrad);
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

        g.setColour(juce::Colours::white.withAlpha(0.22f));
        g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 0.9f);

        // Crisp Pointer Indicator
        juce::Path pointer;
        pointer.addRoundedRectangle(-1.2f, -capR + 1.2f, 2.4f, capR * 0.52f, 1.0f);
        pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(cx, cy));
        g.setColour(ledCol.interpolatedWith(juce::Colours::white, 0.55f));
        g.fillPath(pointer);
    }

    // =========================================================================
    // 2. Vertical LED Bar Slider (4x16 Step Sequencer)
    // =========================================================================
    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float /*minSliderPos*/, float /*maxSliderPos*/,
                          const juce::Slider::SliderStyle style, juce::Slider& slider) override {
        if (style != juce::Slider::LinearBarVertical && style != juce::Slider::LinearVertical) {
            LookAndFeel_V4::drawLinearSlider(g, x, y, width, height, sliderPos, 0.0f, 0.0f, style, slider);
            return;
        }

        const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                   static_cast<float>(width), static_cast<float>(height)).reduced(1.5f);
        const juce::Colour accent = slider.findColour(juce::Slider::trackColourId);

        g.setColour(Palette::OledBg);
        g.fillRoundedRectangle(bounds, 2.5f);
        g.setColour(Palette::PanelBorder);
        g.drawRoundedRectangle(bounds, 2.5f, 1.0f);

        const float clampedY = std::clamp(sliderPos, bounds.getY(), bounds.getBottom());
        const float barH     = bounds.getBottom() - clampedY;
        if (barH > 1.0f) {
            const auto fillRect = juce::Rectangle<float>(bounds.getX() + 1.5f, clampedY,
                                                         bounds.getWidth() - 3.0f, barH - 1.5f);
            g.setColour(accent.withAlpha(0.32f));
            g.fillRoundedRectangle(fillRect, 1.5f);
            g.setColour(accent);
            g.fillRect(fillRect.getX(), fillRect.getY(), fillRect.getWidth(), std::min(2.5f, barH));
        }
    }

    // =========================================================================
    // 3. Hardware Tactile Push Button (with soft LED bloom on hover/down)
    // =========================================================================
    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override {
        const auto r = button.getLocalBounds().toFloat().reduced(0.8f);
        const auto base = backgroundColour.darker(shouldDrawButtonAsDown ? 0.25f : 0.0f);

        juce::ColourGradient grad(base.brighter(shouldDrawButtonAsHighlighted ? 0.28f : 0.14f),
                                  r.getX(), r.getY(),
                                  base.darker(0.35f),
                                  r.getX(), r.getBottom(), false);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(r, 3.0f);

        const auto textCol = button.findColour(juce::TextButton::textColourOffId);
        if (shouldDrawButtonAsHighlighted || shouldDrawButtonAsDown) {
            g.setColour(textCol.withAlpha(0.38f));
            g.drawRoundedRectangle(r.expanded(0.4f), 3.2f, 1.4f);
        }

        g.setColour(shouldDrawButtonAsHighlighted ? textCol.withAlpha(0.75f) : Palette::SilkscreenLine.withAlpha(0.65f));
        g.drawRoundedRectangle(r, 3.0f, 1.0f);

        // Subtle top bevel highlight
        g.setColour(juce::Colours::white.withAlpha(0.14f));
        g.drawHorizontalLine(static_cast<int>(r.getY()) + 1, r.getX() + 3.0f, r.getRight() - 3.0f);
    }

    // =========================================================================
    // 4. Hardware Backlit LED Toggle Switch (compact LED dot when text is empty)
    // =========================================================================
    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted, bool /*shouldDrawButtonAsDown*/) override {
        const auto bounds = button.getLocalBounds().toFloat().reduced(0.8f);
        const bool isOn   = button.getToggleState();
        const juce::Colour led = button.findColour(juce::ToggleButton::tickColourId);

        if (button.getButtonText().isEmpty()) {
            const float dotSize = std::min({ 7.5f, bounds.getWidth(), bounds.getHeight() });
            const auto dotRect = juce::Rectangle<float>(bounds.getCentreX() - dotSize * 0.5f,
                                                        bounds.getCentreY() - dotSize * 0.5f,
                                                        dotSize, dotSize);
            if (isOn) {
                g.setColour(led.withAlpha(0.35f));
                g.fillEllipse(dotRect.expanded(2.2f));
                g.setColour(led);
                g.fillEllipse(dotRect);
            } else {
                g.setColour(Palette::OledBg);
                g.fillEllipse(dotRect);
            }
            g.setColour(shouldDrawButtonAsHighlighted ? Palette::SilkscreenText : Palette::PanelBorder);
            g.drawEllipse(dotRect, 0.9f);
            return;
        }

        juce::ColourGradient grad(shouldDrawButtonAsHighlighted ? Palette::KnobBodyLight : Palette::KnobBodyDark.brighter(0.12f),
                                  bounds.getX(), bounds.getY(),
                                  Palette::KnobBodyDark.darker(0.3f),
                                  bounds.getX(), bounds.getBottom(), false);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(bounds, 3.5f);
        g.setColour(isOn ? led.withAlpha(0.80f) : Palette::SilkscreenLine.withAlpha(0.6f));
        g.drawRoundedRectangle(bounds, 3.5f, 1.0f);

        const float ledSize = 6.5f;
        const auto ledRect = juce::Rectangle<float>(bounds.getX() + 5.5f,
                                                    bounds.getCentreY() - ledSize * 0.5f,
                                                    ledSize, ledSize);
        if (isOn) {
            g.setColour(led.withAlpha(0.36f));
            g.fillEllipse(ledRect.expanded(2.8f));
            g.setColour(led);
            g.fillEllipse(ledRect);
        } else {
            g.setColour(Palette::OledBg);
            g.fillEllipse(ledRect);
        }

        g.setColour(isOn ? Palette::SilkscreenText : Palette::DimText);
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawFittedText(button.getButtonText(),
                         bounds.withLeft(ledRect.getRight() + 4.0f).toNearestInt(),
                         juce::Justification::centredLeft, 1);
    }

    // =========================================================================
    // 5. Sunken Glass OLED ComboBox (inner top shadow + 1px bottom bevel highlight)
    // =========================================================================
    void drawComboBox(juce::Graphics& g, int width, int height, bool /*isButtonDown*/,
                      int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                      juce::ComboBox& box) override {
        const auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f);

        g.setColour(Palette::OledBg);
        g.fillRoundedRectangle(bounds, 3.0f);

        // Inner top shadow for recessed glass depth
        juce::ColourGradient innerShadow(juce::Colours::black.withAlpha(0.7f), bounds.getX(), bounds.getY(),
                                         juce::Colours::transparentBlack, bounds.getX(), bounds.getY() + 6.0f, false);
        g.setGradientFill(innerShadow);
        g.fillRoundedRectangle(bounds, 3.0f);

        // Crisp border + subtle bottom bevel highlight
        g.setColour(box.hasKeyboardFocus(false) ? Palette::CyanLED : Palette::SilkscreenLine.withAlpha(0.65f));
        g.drawRoundedRectangle(bounds, 3.0f, 1.0f);
        g.setColour(juce::Colours::white.withAlpha(0.10f));
        g.drawHorizontalLine(static_cast<int>(bounds.getBottom()), bounds.getX() + 3.0f, bounds.getRight() - 3.0f);

        // Minimal chevron
        juce::Path arrow;
        const float ax = static_cast<float>(width) - 12.0f;
        const float ay = static_cast<float>(height) * 0.5f - 2.0f;
        arrow.startNewSubPath(ax, ay);
        arrow.lineTo(ax + 3.5f, ay + 4.0f);
        arrow.lineTo(ax + 7.0f, ay);
        g.setColour(Palette::DimText);
        g.strokePath(arrow, juce::PathStrokeType(1.4f));
    }

    juce::Font getComboBoxFont(juce::ComboBox&) override {
        return juce::Font(juce::FontOptions(9.5f, juce::Font::bold));
    }

    // =========================================================================
    // 6. Translucent Recessed Faceplate Section Bay
    // =========================================================================
    static void drawSectionPanel(juce::Graphics& g, juce::Rectangle<int> area,
                                 const juce::String& title, juce::Colour accent = Palette::CyanLED) {
        const auto r = area.toFloat().reduced(1.5f);

        // Translucent recessed bay
        g.setColour(Palette::PanelFill);
        g.fillRoundedRectangle(r, 5.0f);

        // Subtle inner top shadow
        juce::ColourGradient topShadow(juce::Colours::black.withAlpha(0.38f), r.getX(), r.getY(),
                                       juce::Colours::transparentBlack, r.getX(), r.getY() + 10.0f, false);
        g.setGradientFill(topShadow);
        g.fillRoundedRectangle(r, 5.0f);

        // Crisp silkscreen border
        g.setColour(Palette::SilkscreenLine.withAlpha(0.70f));
        g.drawRoundedRectangle(r, 5.0f, 1.0f);

        // Glowing accent tick + bold uppercase silkscreen title
        g.setColour(accent.withAlpha(0.9f));
        g.fillRoundedRectangle(r.getX() + 8.0f, r.getY() + 6.0f, 3.0f, 11.0f, 1.5f);

        g.setColour(Palette::SilkscreenText);
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText(title.toUpperCase(),
                   static_cast<int>(r.getX() + 15.0f), static_cast<int>(r.getY() + 4.0f),
                   static_cast<int>(r.getWidth() - 20.0f), 15,
                   juce::Justification::centredLeft);
    }
};

} // namespace sfal::ui
