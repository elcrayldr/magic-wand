#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

/**
 * Original vector-drawn, real-time animated wizard character.
 * Smoothly aims its wand toward active faders or raises it during spell animations.
 */
class WizardCharacter
{
public:
    WizardCharacter() = default;

    void setBounds(juce::Rectangle<float> newBounds) noexcept;

    /**
     * Sets the target point in editor coordinates for the wizard's wand.
     * When active is false, the wand smoothly returns to its resting pose.
     */
    void setTarget(juce::Point<float> targetPos, bool active) noexcept;

    /**
     * Raises the wand toward the sky/center for spell casts (0..1).
     */
    void setSpellRaiseAmount(float amount) noexcept { targetRaise = juce::jlimit(0.0f, 1.0f, amount); }

    /**
     * Sets the wand tip charge/glow intensity (0..1).
     */
    void setGlowIntensity(float intensity) noexcept { targetGlow = juce::jlimit(0.0f, 1.0f, intensity); }

    void update(float deltaSeconds) noexcept;
    void paint(juce::Graphics& g) const;

    juce::Point<float> getWandTipPosition() const noexcept { return wandTipPos; }
    float getCurrentGlow() const noexcept { return currentGlow; }

private:
    juce::Rectangle<float> bounds;
    juce::Point<float> targetPoint { 0.0f, 0.0f };
    bool hasTarget = false;

    float timeSec = 0.0f;
    float currentAimAngle = -0.35f;
    float targetRaise = 0.0f;
    float currentRaise = 0.0f;
    float targetGlow = 0.15f;
    float currentGlow = 0.15f;

    juce::Point<float> wandTipPos { 0.0f, 0.0f };

    void recomputeWandTip() noexcept;
};
