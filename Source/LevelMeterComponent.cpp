#include "LevelMeterComponent.h"

LevelMeterComponent::LevelMeterComponent(juce::String titleText)
    : title(std::move(titleText))
{
}

void LevelMeterComponent::pushLevels(float peakL, float peakR, int numChannels, float deltaSeconds) noexcept
{
    activeChannels = juce::jlimit(1, 2, numChannels);
    ballistics[0].update(peakL, deltaSeconds);
    ballistics[1].update(activeChannels > 1 ? peakR : peakL, deltaSeconds);
}

void LevelMeterComponent::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // Panel frame
    g.setColour(juce::Colour(0xBB0B0A1A));
    g.fillRoundedRectangle(bounds, 8.0f);
    g.setColour(juce::Colour(0xFFC99D46).withAlpha(0.45f));
    g.drawRoundedRectangle(bounds.reduced(0.5f), 8.0f, 1.0f);

    // Title
    g.setColour(juce::Colour(0xFFEAD295));
    g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    g.drawText(title, bounds.getX(), bounds.getY() + 6.0f, bounds.getWidth(), 16.0f,
               juce::Justification::centred);

    const auto meterArea = bounds.reduced(10.0f, 26.0f).withTrimmedBottom(14.0f);
    if (meterArea.getHeight() <= 10.0f)
        return;

    // Subtle dB reference lines
    constexpr std::array<float, 5> dbMarks { 0.0f, -6.0f, -12.0f, -24.0f, -48.0f };
    g.setFont(juce::Font(juce::FontOptions(9.0f)));
    for (float db : dbMarks)
    {
        const float norm = MeterBallistics::dbToNormalized(db);
        const float y = meterArea.getBottom() - norm * meterArea.getHeight();
        g.setColour(juce::Colour(0xFF3E356B).withAlpha(0.5f));
        g.drawLine(meterArea.getX(), y, meterArea.getRight(), y, 1.0f);
    }

    const int cols = activeChannels;
    const float gap = 5.0f;
    const float barW = (meterArea.getWidth() - gap * static_cast<float>(cols - 1)) / static_cast<float>(cols);

    for (int ch = 0; ch < cols; ++ch)
    {
        const float bx = meterArea.getX() + static_cast<float>(ch) * (barW + gap);
        const juce::Rectangle<float> barRect(bx, meterArea.getY(), barW, meterArea.getHeight());

        // Recessed channel background
        g.setColour(juce::Colour(0xFF05050D));
        g.fillRoundedRectangle(barRect, 3.0f);

        const float levelNorm = ballistics[static_cast<size_t>(ch)].getNormalizedLevel();
        const float peakNorm  = ballistics[static_cast<size_t>(ch)].getNormalizedPeakHold();

        if (levelNorm > 0.002f)
        {
            const float fillH = levelNorm * barRect.getHeight();
            const juce::Rectangle<float> fillRect(barRect.getX() + 1.0f,
                                                  barRect.getBottom() - fillH,
                                                  barRect.getWidth() - 2.0f,
                                                  fillH);

            juce::ColourGradient meterGrad(
                juce::Colour(0xFFFF5959), barRect.getX(), barRect.getY(),
                juce::Colour(0xFF38D9A9), barRect.getX(), barRect.getBottom(),
                false);
            meterGrad.addColour(0.18, juce::Colour(0xFFF6C453));
            meterGrad.addColour(0.55, juce::Colour(0xFF52C4FF));

            g.setGradientFill(meterGrad);
            g.fillRoundedRectangle(fillRect, 2.0f);
        }

        // Peak hold marker
        if (peakNorm > 0.01f)
        {
            const float py = barRect.getBottom() - peakNorm * barRect.getHeight();
            const bool hot = peakNorm > MeterBallistics::dbToNormalized(-0.5f);
            g.setColour(hot ? juce::Colour(0xFFFF6B6B) : juce::Colour(0xFFFFE599));
            g.fillRect(barRect.getX() + 1.0f, py - 1.5f, barRect.getWidth() - 2.0f, 2.5f);
        }
    }

    // Channel / dB footer
    const float peakDb = std::max(ballistics[0].getCurrentDb(),
                                  activeChannels > 1 ? ballistics[1].getCurrentDb() : ballistics[0].getCurrentDb());
    const juce::String dbText = (peakDb <= MeterBallistics::minDb + 0.5f)
                                    ? "-inf dB"
                                    : juce::String(peakDb, 1) + " dB";
    g.setColour(juce::Colour(0xFFB3A9D6));
    g.setFont(juce::Font(juce::FontOptions(10.0f)));
    g.drawText(dbText, bounds.getX(), bounds.getBottom() - 20.0f, bounds.getWidth(), 14.0f,
               juce::Justification::centred);
}
