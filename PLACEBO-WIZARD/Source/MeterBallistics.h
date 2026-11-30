#pragma once

#include <algorithm>
#include <cmath>

/**
 * Smooth visual ballistics for peak level meters (GUI thread only).
 * Converts linear peak amplitudes into smoothed dB-normalized [0..1] display values.
 */
class MeterBallistics
{
public:
    void setDecayRateDbPerSec(float dbPerSec) noexcept
    {
        decayDbPerSec = std::max(1.0f, dbPerSec);
    }

    void reset() noexcept
    {
        currentDb = minDb;
        peakHoldDb = minDb;
        peakHoldTimerSec = 0.0f;
    }

    /**
     * Advances the meter state by deltaSeconds given a raw linear peak [0..inf).
     * Returns a normalized [0..1] level for display.
     */
    float update(float linearPeak, float deltaSeconds) noexcept
    {
        const float clampedDelta = std::clamp(deltaSeconds, 0.001f, 0.1f);
        const float inputDb = (linearPeak > 1.0e-6f)
                                  ? std::clamp(20.0f * std::log10(linearPeak), minDb, maxDb)
                                  : minDb;

        if (inputDb >= currentDb)
        {
            // Fast attack for responsive peak display
            currentDb = inputDb;
        }
        else
        {
            // Smooth linear-in-dB release
            currentDb = std::max(inputDb, currentDb - decayDbPerSec * clampedDelta);
        }

        if (inputDb >= peakHoldDb)
        {
            peakHoldDb = inputDb;
            peakHoldTimerSec = peakHoldDurationSec;
        }
        else if (peakHoldTimerSec > 0.0f)
        {
            peakHoldTimerSec -= clampedDelta;
        }
        else
        {
            peakHoldDb = std::max(currentDb, peakHoldDb - (decayDbPerSec * 0.65f) * clampedDelta);
        }

        return dbToNormalized(currentDb);
    }

    float getNormalizedLevel() const noexcept { return dbToNormalized(currentDb); }
    float getNormalizedPeakHold() const noexcept { return dbToNormalized(peakHoldDb); }
    float getCurrentDb() const noexcept { return currentDb; }

    static float dbToNormalized(float db) noexcept
    {
        return std::clamp((db - minDb) / (maxDb - minDb), 0.0f, 1.0f);
    }

    static constexpr float minDb = -60.0f;
    static constexpr float maxDb = 6.0f;

private:
    float currentDb = minDb;
    float peakHoldDb = minDb;
    float peakHoldTimerSec = 0.0f;
    float decayDbPerSec = 26.0f;
    static constexpr float peakHoldDurationSec = 1.2f;
};
