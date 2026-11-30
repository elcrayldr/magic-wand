#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

/**
 * Custom LookAndFeel for CRAY LDR - PLACEBO WIZARD.
 * Renders dark enchanted studio faders with gilded caps and arcane buttons.
 */
class PlaceboLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    PlaceboLookAndFeel();
    ~PlaceboLookAndFeel() override = default;

    void drawLinearSlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          juce::Slider::SliderStyle style,
                          juce::Slider& slider) override;

    void drawButtonBackground(juce::Graphics& g,
                              juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawButtonText(juce::Graphics& g,
                        juce::TextButton& button,
                        bool shouldDrawButtonAsHighlighted,
                        bool shouldDrawButtonAsDown) override;

    static inline const juce::Identifier glowPropertyId { "faderGlow" };
    static inline const juce::Identifier accentColourId { "accentColour" };
};
