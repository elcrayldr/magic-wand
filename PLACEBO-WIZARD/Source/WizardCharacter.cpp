#include "WizardCharacter.h"
#include <algorithm>
#include <cmath>

void WizardCharacter::setBounds(juce::Rectangle<float> newBounds) noexcept
{
    bounds = newBounds;
    recomputeWandTip();
}

void WizardCharacter::setTarget(juce::Point<float> targetPos, bool active) noexcept
{
    targetPoint = targetPos;
    hasTarget = active;
}

void WizardCharacter::recomputeWandTip() noexcept
{
    if (bounds.isEmpty())
    {
        wandTipPos = { 0.0f, 0.0f };
        return;
    }

    const float hoverY = std::sin(timeSec * 2.1f) * (bounds.getHeight() * 0.015f);
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY() + hoverY;
    const float scale = std::min(bounds.getWidth() / 220.0f, bounds.getHeight() / 260.0f);

    const juce::Point<float> shoulder { cx + 26.0f * scale, cy + 8.0f * scale };
    const float armLen = 36.0f * scale;
    const float wandLen = 58.0f * scale;
    const juce::Point<float> hand = shoulder + juce::Point<float>(std::cos(currentAimAngle) * armLen,
                                                                  std::sin(currentAimAngle) * armLen);
    const float wandAngle = currentAimAngle - 0.18f;
    wandTipPos = hand + juce::Point<float>(std::cos(wandAngle) * wandLen,
                                           std::sin(wandAngle) * wandLen);
}

void WizardCharacter::update(float deltaSeconds) noexcept
{
    const float dt = std::clamp(deltaSeconds, 0.001f, 0.05f);
    timeSec += dt;

    const float hoverY = std::sin(timeSec * 2.1f) * (bounds.getHeight() * 0.015f);
    const float scale = std::min(bounds.getWidth() / 220.0f, bounds.getHeight() / 260.0f);
    const juce::Point<float> shoulder { bounds.getCentreX() + 26.0f * scale,
                                        bounds.getCentreY() + hoverY + 8.0f * scale };

    float desiredAngle = -0.35f + std::sin(timeSec * 1.4f) * 0.05f;
    if (hasTarget)
    {
        const auto delta = targetPoint - shoulder;
        desiredAngle = std::atan2(delta.y, delta.x);
        desiredAngle = juce::jlimit(-1.35f, 0.95f, desiredAngle);
    }

    // Smoothly blend toward raised spell pose if active
    const float raisedAngle = -1.18f;
    desiredAngle = desiredAngle * (1.0f - currentRaise) + raisedAngle * currentRaise;

    const float aimSmoothing = 1.0f - std::exp(-11.0f * dt);
    currentAimAngle += (desiredAngle - currentAimAngle) * aimSmoothing;

    const float raiseSmoothing = 1.0f - std::exp(-8.5f * dt);
    currentRaise += (targetRaise - currentRaise) * raiseSmoothing;

    const float glowBase = hasTarget ? 0.85f : 0.2f;
    const float desiredGlow = std::max(targetGlow, glowBase);
    const float glowSmoothing = 1.0f - std::exp(-9.0f * dt);
    currentGlow += (desiredGlow - currentGlow) * glowSmoothing;

    recomputeWandTip();
}

void WizardCharacter::paint(juce::Graphics& g) const
{
    if (bounds.isEmpty())
        return;

    const float scale = std::min(bounds.getWidth() / 220.0f, bounds.getHeight() / 260.0f);
    const float hoverY = std::sin(timeSec * 2.1f) * (bounds.getHeight() * 0.015f);
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY() + hoverY;

    // Arcane aura behind the wizard
    {
        const float auraRadius = 92.0f * scale * (1.0f + 0.08f * currentGlow);
        juce::ColourGradient auraGrad(
            juce::Colour::fromFloatRGBA(0.45f, 0.25f, 0.92f, 0.24f + 0.22f * currentGlow),
            cx, cy - 10.0f * scale,
            juce::Colours::transparentBlack,
            cx, cy + auraRadius,
            true);
        g.setGradientFill(auraGrad);
        g.fillEllipse(cx - auraRadius, cy - auraRadius, auraRadius * 2.0f, auraRadius * 2.0f);
    }

    // Rotating subtle rune ring behind wizard
    {
        const float ringR = 76.0f * scale;
        g.setColour(juce::Colour::fromFloatRGBA(0.95f, 0.78f, 0.30f, 0.14f + 0.18f * currentGlow));
        g.drawEllipse(cx - ringR, cy - ringR - 8.0f * scale, ringR * 2.0f, ringR * 2.0f, 1.2f * scale);

        for (int i = 0; i < 8; ++i)
        {
            const float a = timeSec * 0.35f + i * (juce::MathConstants<float>::twoPi / 8.0f);
            const float rx = cx + std::cos(a) * ringR;
            const float ry = (cy - 8.0f * scale) + std::sin(a) * ringR;
            g.fillEllipse(rx - 2.0f * scale, ry - 2.0f * scale, 4.0f * scale, 4.0f * scale);
        }
    }

    // Flowing dark enchanted robe
    juce::Path robe;
    const float sway = std::sin(timeSec * 1.8f) * 3.5f * scale;
    robe.startNewSubPath(cx - 24.0f * scale, cy - 12.0f * scale);
    robe.lineTo(cx + 24.0f * scale, cy - 12.0f * scale);
    robe.quadraticTo(cx + 46.0f * scale + sway, cy + 52.0f * scale,
                     cx + 54.0f * scale + sway, cy + 106.0f * scale);
    robe.quadraticTo(cx, cy + 114.0f * scale,
                     cx - 56.0f * scale + sway, cy + 106.0f * scale);
    robe.quadraticTo(cx - 44.0f * scale + sway, cy + 52.0f * scale,
                     cx - 24.0f * scale, cy - 12.0f * scale);
    robe.closeSubPath();

    juce::ColourGradient robeGrad(
        juce::Colour(0xFF1F1646), cx, cy - 12.0f * scale,
        juce::Colour(0xFF0A091B), cx, cy + 112.0f * scale,
        false);
    g.setGradientFill(robeGrad);
    g.fillPath(robe);

    // Golden robe trim & arcane sash
    g.setColour(juce::Colour(0xFFD6A84A).withAlpha(0.75f));
    g.strokePath(robe, juce::PathStrokeType(1.8f * scale));

    juce::Path sash;
    sash.startNewSubPath(cx - 12.0f * scale, cy - 4.0f * scale);
    sash.lineTo(cx + 12.0f * scale, cy - 4.0f * scale);
    sash.lineTo(cx + 18.0f * scale + sway * 0.5f, cy + 96.0f * scale);
    sash.lineTo(cx - 18.0f * scale + sway * 0.5f, cy + 96.0f * scale);
    sash.closeSubPath();
    g.setColour(juce::Colour(0xFF2E1E63));
    g.fillPath(sash);
    g.setColour(juce::Colour(0xFFE7BA59).withAlpha(0.65f));
    g.strokePath(sash, juce::PathStrokeType(1.2f * scale));

    // Mantle / shoulders
    juce::Path mantle;
    mantle.startNewSubPath(cx - 38.0f * scale, cy + 10.0f * scale);
    mantle.quadraticTo(cx, cy - 20.0f * scale, cx + 38.0f * scale, cy + 10.0f * scale);
    mantle.quadraticTo(cx, cy + 28.0f * scale, cx - 38.0f * scale, cy + 10.0f * scale);
    mantle.closeSubPath();
    g.setColour(juce::Colour(0xFF281B57));
    g.fillPath(mantle);
    g.setColour(juce::Colour(0xFFE5B95C));
    g.strokePath(mantle, juce::PathStrokeType(1.6f * scale));

    // Silver beard
    juce::Path beard;
    beard.startNewSubPath(cx - 14.0f * scale, cy - 24.0f * scale);
    beard.quadraticTo(cx - 18.0f * scale, cy + 10.0f * scale, cx, cy + 32.0f * scale);
    beard.quadraticTo(cx + 18.0f * scale, cy + 10.0f * scale, cx + 14.0f * scale, cy - 24.0f * scale);
    beard.closeSubPath();
    juce::ColourGradient beardGrad(
        juce::Colour(0xFFE8ECF7), cx, cy - 24.0f * scale,
        juce::Colour(0xFF9AA7C8), cx, cy + 32.0f * scale,
        false);
    g.setGradientFill(beardGrad);
    g.fillPath(beard);

    // Shadowed face under hood
    g.setColour(juce::Colour(0xFF100C24));
    g.fillEllipse(cx - 16.0f * scale, cy - 52.0f * scale, 32.0f * scale, 34.0f * scale);

    // Glowing arcane eyes
    const float eyeGlow = 0.65f + 0.35f * currentGlow;
    g.setColour(juce::Colour::fromFloatRGBA(0.45f, 0.85f, 1.0f, eyeGlow * 0.45f));
    g.fillEllipse(cx - 10.5f * scale, cy - 41.0f * scale, 8.0f * scale, 6.0f * scale);
    g.fillEllipse(cx + 2.5f * scale, cy - 41.0f * scale, 8.0f * scale, 6.0f * scale);
    g.setColour(juce::Colour::fromFloatRGBA(0.75f, 0.96f, 1.0f, eyeGlow));
    g.fillEllipse(cx - 8.5f * scale, cy - 39.5f * scale, 4.0f * scale, 3.0f * scale);
    g.fillEllipse(cx + 4.5f * scale, cy - 39.5f * scale, 4.0f * scale, 3.0f * scale);

    // Original pointed wizard hood / hat (no copyrighted motifs)
    juce::Path hat;
    hat.startNewSubPath(cx - 34.0f * scale, cy - 44.0f * scale);
    hat.quadraticTo(cx, cy - 54.0f * scale, cx + 34.0f * scale, cy - 44.0f * scale);
    hat.quadraticTo(cx + 18.0f * scale, cy - 50.0f * scale, cx + 14.0f * scale, cy - 68.0f * scale);
    hat.quadraticTo(cx + 4.0f * scale, cy - 96.0f * scale, cx - 12.0f * scale, cy - 106.0f * scale);
    hat.quadraticTo(cx - 10.0f * scale, cy - 76.0f * scale, cx - 18.0f * scale, cy - 52.0f * scale);
    hat.closeSubPath();

    juce::ColourGradient hatGrad(
        juce::Colour(0xFF2D1E64), cx, cy - 106.0f * scale,
        juce::Colour(0xFF140E33), cx, cy - 44.0f * scale,
        false);
    g.setGradientFill(hatGrad);
    g.fillPath(hat);
    g.setColour(juce::Colour(0xFFE5B95C));
    g.strokePath(hat, juce::PathStrokeType(1.6f * scale));

    // Wand-casting arm and wand
    const juce::Point<float> shoulder { cx + 26.0f * scale, cy + 8.0f * scale };
    const float armLen = 36.0f * scale;
    const juce::Point<float> hand = shoulder + juce::Point<float>(std::cos(currentAimAngle) * armLen,
                                                                  std::sin(currentAimAngle) * armLen);

    // Sleeve
    g.setColour(juce::Colour(0xFF22174D));
    g.drawLine(shoulder.x, shoulder.y, hand.x, hand.y, 12.0f * scale);
    g.setColour(juce::Colour(0xFFE5B95C).withAlpha(0.75f));
    g.drawLine(shoulder.x, shoulder.y, hand.x, hand.y, 1.4f * scale);

    // Hand
    g.setColour(juce::Colour(0xFFD6B99B));
    g.fillEllipse(hand.x - 4.5f * scale, hand.y - 4.5f * scale, 9.0f * scale, 9.0f * scale);

    // Carved dark-wood & gold wand
    g.setColour(juce::Colour(0xFF3E2618));
    g.drawLine(hand.x, hand.y, wandTipPos.x, wandTipPos.y, 3.8f * scale);
    g.setColour(juce::Colour(0xFFF2C864));
    g.drawLine(hand.x, hand.y,
               hand.x + (wandTipPos.x - hand.x) * 0.24f,
               hand.y + (wandTipPos.y - hand.y) * 0.24f,
               4.8f * scale);

    // Wand tip crystal glow
    const float tipHalo = (10.0f + 18.0f * currentGlow) * scale;
    juce::ColourGradient tipGrad(
        juce::Colour::fromFloatRGBA(1.0f, 0.88f, 0.45f, 0.55f + 0.40f * currentGlow),
        wandTipPos.x, wandTipPos.y,
        juce::Colours::transparentBlack,
        wandTipPos.x + tipHalo, wandTipPos.y,
        true);
    g.setGradientFill(tipGrad);
    g.fillEllipse(wandTipPos.x - tipHalo, wandTipPos.y - tipHalo, tipHalo * 2.0f, tipHalo * 2.0f);

    g.setColour(juce::Colours::white.withAlpha(0.85f + 0.15f * currentGlow));
    g.fillEllipse(wandTipPos.x - 3.0f * scale, wandTipPos.y - 3.0f * scale, 6.0f * scale, 6.0f * scale);
}
