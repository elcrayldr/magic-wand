#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "MeterBallistics.h"
#include <array>

/**
 * Stereo / Mono peak meter with smooth visual ballistics, peak hold, and dB scale.
 */
class LevelMeterComponent final : public juce::Component
{
public:
    explicit LevelMeterComponent(juce::String titleText);

    void pushLevels(float peakL, float peakR, int numChannels, float deltaSeconds) noexcept;
    void paint(juce::Graphics& g) override;

private:
    juce::String title;
    int activeChannels = 2;
    std::array<MeterBallistics, 2> ballistics;
};
