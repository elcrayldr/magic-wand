#include "PlaceboLookAndFeel.h"
#include <algorithm>

PlaceboLookAndFeel::PlaceboLookAndFeel()
{
    setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xFFF3DFA6));
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0x66100E24));
}

void PlaceboLookAndFeel::drawLinearSlider(juce::Graphics& g,
                                          int x, int y, int width, int height,
                                          float sliderPos, float /*minSliderPos*/, float /*maxSliderPos*/,
                                          juce::Slider::SliderStyle style,
                                          juce::Slider& slider)
{
    if (style != juce::Slider::LinearVertical)
    {
        LookAndFeel_V4::drawLinearSlider(g, x, y, width, height, sliderPos, 0.0f, 0.0f, style, slider);
        return;
    }

    const float glow = static_cast<float>(slider.getProperties().getWithDefault(glowPropertyId, 0.0));
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height));
    const float cx = bounds.getCentreX();
    const float top = bounds.getY() + 10.0f;
    const float bottom = bounds.getBottom() - 10.0f;
    const float trackW = 8.0f;

    // Ambient glow behind active fader
    if (glow > 0.01f)
    {
        juce::ColourGradient halo(
            juce::Colour::fromFloatRGBA(1.0f, 0.80f, 0.30f, 0.28f * glow),
            cx, sliderPos,
            juce::Colours::transparentBlack,
            cx, sliderPos + 56.0f,
            true);
        g.setGradientFill(halo);
        g.fillRoundedRectangle(bounds.reduced(2.0f, 0.0f), 10.0f);
    }

    // Engraved scale ticks
    for (int i = 0; i <= 10; ++i)
    {
        const float ty = juce::jmap(static_cast<float>(i), 0.0f, 10.0f, bottom, top);
        const bool major = (i % 5 == 0);
        const float tickLen = major ? 12.0f : 7.0f;
        const float alpha = major ? (0.45f + 0.35f * glow) : (0.22f + 0.20f * glow);
        g.setColour(juce::Colour(0xFFE7BA59).withAlpha(alpha));
        g.drawLine(cx - trackW * 0.5f - 4.0f - tickLen, ty, cx - trackW * 0.5f - 4.0f, ty, 1.0f);
        g.drawLine(cx + trackW * 0.5f + 4.0f, ty, cx + trackW * 0.5f + 4.0f + tickLen, ty, 1.0f);
    }

    // Recessed fader slot
    const juce::Rectangle<float> trackRect(cx - trackW * 0.5f, top, trackW, bottom - top);
    g.setColour(juce::Colour(0xFF070713));
    g.fillRoundedRectangle(trackRect, trackW * 0.5f);
    g.setColour(juce::Colour(0xFF3E316D).withAlpha(0.7f));
    g.drawRoundedRectangle(trackRect, trackW * 0.5f, 1.0f);

    // Glowing arcane energy fill from bottom to thumb
    const float clampedThumbY = juce::jlimit(top, bottom, sliderPos);
    if (bottom - clampedThumbY > 1.0f)
    {
        const juce::Rectangle<float> fillRect(cx - (trackW - 2.0f) * 0.5f,
                                              clampedThumbY,
                                              trackW - 2.0f,
                                              bottom - clampedThumbY);
        juce::ColourGradient fillGrad(
            juce::Colour::fromFloatRGBA(1.0f, 0.85f, 0.38f, 0.85f + 0.15f * glow),
            cx, clampedThumbY,
            juce::Colour::fromFloatRGBA(0.35f, 0.65f, 1.0f, 0.70f),
            cx, bottom,
            false);
        g.setGradientFill(fillGrad);
        g.fillRoundedRectangle(fillRect, (trackW - 2.0f) * 0.5f);
    }

    // Gilded studio fader cap
    const float capW = std::min(34.0f, bounds.getWidth() - 6.0f);
    const float capH = 20.0f;
    const juce::Rectangle<float> capRect(cx - capW * 0.5f, clampedThumbY - capH * 0.5f, capW, capH);

    // Soft shadow
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.fillRoundedRectangle(capRect.translated(0.0f, 2.5f), 4.0f);

    // Metallic body
    juce::ColourGradient capGrad(
        juce::Colour(0xFF3C2D6D), capRect.getX(), capRect.getY(),
        juce::Colour(0xFF17122D), capRect.getX(), capRect.getBottom(),
        false);
    g.setGradientFill(capGrad);
    g.fillRoundedRectangle(capRect, 4.0f);

    // Gold border
    g.setColour(juce::Colour(0xFFE7BA59).brighter(glow * 0.45f));
    g.drawRoundedRectangle(capRect, 4.0f, 1.4f + 0.6f * glow);

    // Center crystal line
    g.setColour(juce::Colour::fromFloatRGBA(1.0f, 0.90f, 0.52f, 0.80f + 0.20f * glow));
    g.drawLine(capRect.getX() + 5.0f, clampedThumbY, capRect.getRight() - 5.0f, clampedThumbY, 2.2f);
}

void PlaceboLookAndFeel::drawButtonBackground(juce::Graphics& g,
                                            juce::Button& button,
                                            const juce::Colour& /*backgroundColour*/,
                                            bool shouldDrawButtonAsHighlighted,
                                            bool shouldDrawButtonAsDown)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(1.5f);
    const bool isMaster = button.getButtonText().containsIgnoreCase("MASTER MAGIC");

    const float pressOffset = shouldDrawButtonAsDown ? 1.0f : 0.0f;
    const auto drawRect = bounds.translated(0.0f, pressOffset);

    if (shouldDrawButtonAsHighlighted || isMaster)
    {
        const float auraAlpha = shouldDrawButtonAsHighlighted ? 0.28f : 0.14f;
        g.setColour(juce::Colour(0xFFE7BA59).withAlpha(auraAlpha));
        g.drawRoundedRectangle(drawRect.expanded(1.5f), 7.0f, 2.0f);
    }

    juce::Colour topCol = isMaster ? juce::Colour(0xFF442878) : juce::Colour(0xFF231B4A);
    juce::Colour botCol = isMaster ? juce::Colour(0xFF1E1340) : juce::Colour(0xFF110E26);

    if (shouldDrawButtonAsHighlighted)
    {
        topCol = topCol.brighter(0.18f);
        botCol = botCol.brighter(0.12f);
    }
    if (shouldDrawButtonAsDown)
    {
        topCol = topCol.darker(0.2f);
    }

    juce::ColourGradient bg(topCol, drawRect.getX(), drawRect.getY(),
                            botCol, drawRect.getX(), drawRect.getBottom(), false);
    g.setGradientFill(bg);
    g.fillRoundedRectangle(drawRect, 6.0f);

    // Gilded border
    const juce::Colour borderCol = isMaster ? juce::Colour(0xFFF6CE6D) : juce::Colour(0xFFC99D46);
    g.setColour(borderCol.withAlpha(shouldDrawButtonAsHighlighted ? 0.95f : 0.72f));
    g.drawRoundedRectangle(drawRect, 6.0f, 1.4f);
}

void PlaceboLookAndFeel::drawButtonText(juce::Graphics& g,
                                      juce::TextButton& button,
                                      bool shouldDrawButtonAsHighlighted,
                                      bool shouldDrawButtonAsDown)
{
    const auto bounds = button.getLocalBounds().toFloat();
    const float yOff = shouldDrawButtonAsDown ? 1.0f : 0.0f;

    g.setColour(shouldDrawButtonAsHighlighted ? juce::Colour(0xFFFFF0C2) : juce::Colour(0xFFEBD292));
    g.setFont(juce::Font(juce::FontOptions(12.5f, juce::Font::bold)));
    g.drawFittedText(button.getButtonText(),
                     bounds.translated(0.0f, yOff).reduced(8, 2).toNearestInt(),
                     juce::Justification::centred, 2);
}
