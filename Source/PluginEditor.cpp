#include "PluginEditor.h"
#include "ParameterIds.h"

#include <algorithm>
#include <cmath>

PlaceboWizardAudioProcessorEditor::PlaceboWizardAudioProcessorEditor(PlaceboWizardAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p)
{
    setLookAndFeel(&lookAndFeel);

    setupFader(0, PlaceboParams::brightness, "BRIGHTNESS");
    setupFader(1, PlaceboParams::punch,      "PUNCH");
    setupFader(2, PlaceboParams::warmth,     "WARMTH");
    setupFader(3, PlaceboParams::presence,   "PRESENCE");
    setupFader(4, PlaceboParams::air,        "AIR");

    setupActionButton(repairMixButton, "REPAIR MIX");
    repairMixButton.onClick = [this] { triggerRandomFaderPreset(); triggerRepairMixAnimation(); };

    setupActionButton(moreProfessionalButton, "MORE PROFESSIONAL");
    moreProfessionalButton.onClick = [this] { triggerRandomFaderPreset(); triggerMoreProfessionalAnimation(); };

    setupActionButton(masterMagicButton, "MASTER MAGIC");
    masterMagicButton.onClick = [this] { triggerRandomFaderPreset(); triggerMasterMagicAnimation(); };

    setupActionButton(clientSatisfactionButton, "CLIENT SATISFACTION");
    clientSatisfactionButton.onClick = [this] { triggerRandomFaderPreset(); triggerClientSatisfiedAnimation(); };

    addAndMakeVisible(inputMeter);
    addAndMakeVisible(outputMeter);

    setResizable(true, true);
    setResizeLimits(800, 500, 2200, 1400);
    setSize(1100, 700);

    lastFrameTimeMs = juce::Time::getMillisecondCounterHiRes();
    startTimerHz(60);
}

PlaceboWizardAudioProcessorEditor::~PlaceboWizardAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void PlaceboWizardAudioProcessorEditor::setupFader(size_t index, const char* paramId, const juce::String& title)
{
    auto& f = faders[index];
    f.paramId = paramId;
    f.title = title;

    f.slider.setSliderStyle(juce::Slider::LinearVertical);
    f.slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    f.slider.setDoubleClickReturnValue(true, 50.0);
    f.slider.getProperties().set(PlaceboLookAndFeel::glowPropertyId, 0.0);

    f.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getAPVTS(), paramId, f.slider);

    f.slider.onDragStart = [this, index]
    {
        faders[index].isDragging = true;
        activeFaderIndex = static_cast<int>(index);
    };

    f.slider.onDragEnd = [this, index]
    {
        faders[index].isDragging = false;
        if (activeFaderIndex == static_cast<int>(index))
            activeFaderIndex = -1;
    };

    f.slider.onValueChange = [this, index]
    {
        const double val = faders[index].slider.getValue();
        faders[index].valueLabel.setText(juce::String(val, 1) + "%", juce::dontSendNotification);
    };

    addAndMakeVisible(f.slider);

    f.titleLabel.setText(title, juce::dontSendNotification);
    f.titleLabel.setJustificationType(juce::Justification::centred);
    f.titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xFFEAD295));
    f.titleLabel.setFont(juce::Font(juce::FontOptions(12.5f, juce::Font::bold)));
    addAndMakeVisible(f.titleLabel);

    f.valueLabel.setText(juce::String(f.slider.getValue(), 1) + "%", juce::dontSendNotification);
    f.valueLabel.setJustificationType(juce::Justification::centred);
    f.valueLabel.setColour(juce::Label::textColourId, juce::Colour(0xFFB7AED9));
    f.valueLabel.setFont(juce::Font(juce::FontOptions(11.5f)));
    addAndMakeVisible(f.valueLabel);
}

void PlaceboWizardAudioProcessorEditor::setupActionButton(juce::TextButton& button, const juce::String& text)
{
    button.setButtonText(text);
    addAndMakeVisible(button);
}

juce::Point<float> PlaceboWizardAudioProcessorEditor::getFaderThumbPositionInEditor(size_t index) const
{
    const auto& slider = faders[index].slider;
    const auto sliderBounds = slider.getBounds().toFloat();
    const double minVal = slider.getMinimum();
    const double maxVal = slider.getMaximum();
    const double norm = (maxVal > minVal)
                            ? (slider.getValue() - minVal) / (maxVal - minVal)
                            : 0.5;

    const float top = sliderBounds.getY() + 10.0f;
    const float bottom = sliderBounds.getBottom() - 10.0f;
    const float thumbY = juce::jmap(static_cast<float>(norm), 0.0f, 1.0f, bottom, top);

    return { sliderBounds.getCentreX(), thumbY };
}

void PlaceboWizardAudioProcessorEditor::triggerRandomFaderPreset()
{
    // Every lower action button generates a fresh five-control "preset".
    // These controls are cosmetic only; the audio callback remains untouched.
    for (size_t i = 0; i < faders.size(); ++i)
    {
        presetStartValues[i] = faders[i].slider.getValue();

        // Keep the random settings in a convincing middle range rather than
        // pinning controls at their extremes.
        double nextValue = 18.0 + presetRandom.nextDouble() * 76.0;

        // Avoid a visually static control when a new random preset is selected.
        if (std::abs(nextValue - presetStartValues[i]) < 12.0)
            nextValue = (nextValue < 56.0) ? nextValue + 18.0 : nextValue - 18.0;

        presetTargetValues[i] = juce::jlimit(8.0, 96.0, nextValue);
    }

    presetAnimationElapsedSec = presetAnimationDurationSec;
    particles.spawnBurst(faderBankArea.getCentre(), 44, 55.0f, 210.0f,
                         MagicalParticleSystem::Style::GoldSparkle);
}

void PlaceboWizardAudioProcessorEditor::triggerRepairMixAnimation()
{
    lastSpellTarget = repairMixButton.getBounds().toFloat().getCentre();
    repairMixAnimSec = repairMixDurationSec;
    particles.spawnBurst(wizard.getWandTipPosition(), 26, 45.0f, 160.0f,
                         MagicalParticleSystem::Style::GoldSparkle);
}

void PlaceboWizardAudioProcessorEditor::triggerMoreProfessionalAnimation()
{
    lastSpellTarget = moreProfessionalButton.getBounds().toFloat().getCentre();
    moreProAnimSec = moreProDurationSec;
    const auto center = faderBankArea.getCentre();
    particles.spawnBurst(center, 28, 35.0f, 150.0f,
                         MagicalParticleSystem::Style::GoldSparkle);
}

void PlaceboWizardAudioProcessorEditor::triggerMasterMagicAnimation()
{
    lastSpellTarget = masterMagicButton.getBounds().toFloat().getCentre();
    masterMagicAnimSec = masterMagicDurationSec;
    particles.spawnBurst(wizard.getWandTipPosition(), 36, 55.0f, 220.0f,
                         MagicalParticleSystem::Style::VioletEmber);
}

void PlaceboWizardAudioProcessorEditor::triggerClientSatisfiedAnimation()
{
    lastSpellTarget = clientSatisfactionButton.getBounds().toFloat().getCentre();
    clientSatisfiedAnimSec = clientSatisfiedDurationSec;
    const juce::Point<float> bannerCenter(getWidth() * 0.5f, getHeight() * 0.24f);
    particles.spawnBurst(bannerCenter, 40, 60.0f, 230.0f,
                         MagicalParticleSystem::Style::GoldSparkle);
    particles.spawnBurst(bannerCenter, 18, 40.0f, 180.0f,
                         MagicalParticleSystem::Style::ArcaneBlue);
}

void PlaceboWizardAudioProcessorEditor::timerCallback()
{
    const juce::int64 nowMs = juce::Time::getMillisecondCounterHiRes();
    const float dt = std::clamp(static_cast<float>(nowMs - lastFrameTimeMs) * 0.001f, 0.001f, 0.05f);
    lastFrameTimeMs = nowMs;
    ambientTimeSec += dt;

    // Animate the five faders into their newly generated random preset.
    if (presetAnimationElapsedSec > 0.0f)
    {
        presetAnimationElapsedSec = std::max(0.0f, presetAnimationElapsedSec - dt);
        const float progress = 1.0f - (presetAnimationElapsedSec / presetAnimationDurationSec);
        const float eased = progress * progress * (3.0f - 2.0f * progress);

        for (size_t i = 0; i < faders.size(); ++i)
        {
            if (faders[i].isDragging)
                continue;

            const double value = presetStartValues[i]
                               + (presetTargetValues[i] - presetStartValues[i]) * static_cast<double>(eased);
            faders[i].slider.setValue(value, juce::sendNotificationSync);
        }
    }

    // 1. Update audio meters with lock-free peak readings from processor
    const int channels = audioProcessor.getActiveChannelCount();
    const float inL = audioProcessor.consumeInputPeak(0);
    const float inR = audioProcessor.consumeInputPeak(1);
    const float outL = audioProcessor.consumeOutputPeak(0);
    const float outR = audioProcessor.consumeOutputPeak(1);
    inputMeter.pushLevels(inL, inR, channels, dt);
    outputMeter.pushLevels(outL, outR, channels, dt);

    // 2. Ambient dust motes
    ambientMoteAccumSec += dt;
    if (ambientMoteAccumSec >= 0.16f)
    {
        ambientMoteAccumSec = 0.0f;
        particles.spawnAmbientMote(getLocalBounds().toFloat());
    }

    // 3. Advance timed spell animations
    repairMixAnimSec       = std::max(0.0f, repairMixAnimSec - dt);
    moreProAnimSec         = std::max(0.0f, moreProAnimSec - dt);
    masterMagicAnimSec     = std::max(0.0f, masterMagicAnimSec - dt);
    clientSatisfiedAnimSec = std::max(0.0f, clientSatisfiedAnimSec - dt);

    // 4. Wizard aiming: fader interaction takes priority; spell buttons become targets too.
    const bool faderActive = (activeFaderIndex >= 0 && activeFaderIndex < static_cast<int>(faders.size()));
    const bool spellActive = repairMixAnimSec > 0.0f || moreProAnimSec > 0.0f
                          || masterMagicAnimSec > 0.0f || clientSatisfiedAnimSec > 0.0f;

    if (faderActive)
        lastBeamTarget = getFaderThumbPositionInEditor(static_cast<size_t>(activeFaderIndex));
    else if (spellActive)
        lastBeamTarget = lastSpellTarget;

    wizard.setTarget(lastBeamTarget, faderActive || spellActive);

    float spellRaise = 0.0f;
    float spellGlow = 0.15f;

    if (moreProAnimSec > 0.0f)
    {
        const float p = 1.0f - (moreProAnimSec / moreProDurationSec);
        spellRaise = std::max(spellRaise, std::sin(p * juce::MathConstants<float>::pi) * 0.55f);
        spellGlow = std::max(spellGlow, 0.85f);
    }

    if (clientSatisfiedAnimSec > 0.0f)
    {
        const float p = 1.0f - (clientSatisfiedAnimSec / clientSatisfiedDurationSec);
        spellRaise = std::max(spellRaise, std::sin(p * juce::MathConstants<float>::pi) * 0.65f);
        spellGlow = std::max(spellGlow, 0.95f);
    }

    if (repairMixAnimSec > 0.0f)
    {
        const float p = 1.0f - (repairMixAnimSec / repairMixDurationSec);
        spellRaise = std::max(spellRaise, std::sin(p * juce::MathConstants<float>::pi) * 0.8f);
        spellGlow = std::max(spellGlow, 0.9f);
    }

    if (masterMagicAnimSec > 0.0f)
    {
        const float p = 1.0f - (masterMagicAnimSec / masterMagicDurationSec);
        spellRaise = std::max(spellRaise, std::sin(std::min(1.0f, p * 1.15f) * juce::MathConstants<float>::pi));
        spellGlow = 1.0f;

        // Burst particles across the interface during Master Magic peak
        if (p > 0.25f && p < 0.72f)
        {
            const juce::Point<float> waveOrigin(
                getWidth() * juce::jmap(p, 0.25f, 0.72f, 0.2f, 0.85f),
                getHeight() * 0.48f);
            particles.spawnTrailParticle(waveOrigin, { 80.0f, -20.0f },
                                         MagicalParticleSystem::Style::GoldSparkle);
        }
    }

    wizard.setSpellRaiseAmount(spellRaise);
    wizard.setGlowIntensity(spellGlow);
    wizard.update(dt);

    // 5. Wand beam follows either the active fader or the button currently casting a spell.
    const float targetBeam = (faderActive || spellActive) ? 1.0f : 0.0f;
    beamAlpha += (targetBeam - beamAlpha) * (1.0f - std::exp(-12.0f * dt));

    if (faderActive)
    {
        trailParticleAccumSec += dt;
        if (trailParticleAccumSec >= 0.032f)
        {
            trailParticleAccumSec = 0.0f;
            const auto tip = wizard.getWandTipPosition();
            const auto mid = (tip + lastBeamTarget) * 0.5f + juce::Point<float>(0.0f, -24.0f);
            particles.spawnTrailParticle(mid, (lastBeamTarget - tip) * 0.25f,
                                         MagicalParticleSystem::Style::ArcaneBlue);
            particles.spawnTrailParticle(lastBeamTarget, { 0.0f, -35.0f },
                                         MagicalParticleSystem::Style::GoldSparkle);
        }
    }

    float masterFaderGlow = 0.0f;
    if (masterMagicAnimSec > 0.0f)
    {
        const float p = 1.0f - (masterMagicAnimSec / masterMagicDurationSec);
        if (p > 0.24f && p < 0.88f)
            masterFaderGlow = std::sin(((p - 0.24f) / 0.64f) * juce::MathConstants<float>::pi);
    }

    for (size_t i = 0; i < faders.size(); ++i)
    {
        const bool isTarget = (static_cast<int>(i) == activeFaderIndex);
        const float desiredGlow = std::max(isTarget ? 1.0f : 0.0f, masterFaderGlow);
        faders[i].glow += (desiredGlow - faders[i].glow) * (1.0f - std::exp(-10.0f * dt));
        faders[i].slider.getProperties().set(PlaceboLookAndFeel::glowPropertyId,
                                             static_cast<double>(faders[i].glow));
    }

    particles.update(dt, getLocalBounds().toFloat());
    repaint();
}

void PlaceboWizardAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds();
    const float w = static_cast<float>(bounds.getWidth());
    const float h = static_cast<float>(bounds.getHeight());

    const int margin = juce::roundToInt(w * 0.022f);
    const int headerH = juce::jlimit(64, 92, juce::roundToInt(h * 0.13f));
    const int footerH = juce::jlimit(58, 82, juce::roundToInt(h * 0.12f));

    auto body = bounds.reduced(margin, 0);
    body.removeFromTop(headerH + 8);
    auto footer = body.removeFromBottom(footerH);
    body.removeFromBottom(10);

    // Input & Output meters on left and right edges
    const int meterW = juce::jlimit(62, 86, juce::roundToInt(w * 0.072f));
    inputMeter.setBounds(body.removeFromLeft(meterW));
    body.removeFromLeft(12);
    outputMeter.setBounds(body.removeFromRight(meterW));
    body.removeFromRight(12);

    // Wizard stage on the left-center (~30% of remaining width)
    const int wizardW = juce::roundToInt(body.getWidth() * 0.30f);
    auto wizRect = body.removeFromLeft(wizardW);
    wizardArea = wizRect.toFloat();
    wizard.setBounds(wizardArea.reduced(6.0f, 10.0f));

    body.removeFromLeft(12);

    // Fader bank on the center-right
    faderBankArea = body.toFloat();
    auto faderInner = body.reduced(14, 14);
    const int stripW = faderInner.getWidth() / static_cast<int>(faders.size());

    for (size_t i = 0; i < faders.size(); ++i)
    {
        auto strip = faderInner.removeFromLeft(stripW).reduced(4, 0);
        faders[i].titleLabel.setBounds(strip.removeFromTop(24));
        faders[i].valueLabel.setBounds(strip.removeFromBottom(22));
        faders[i].slider.setBounds(strip.reduced(0, 4));
    }

    // Bottom action buttons
    auto btnRow = footer.reduced(0, 10);
    const int gap = 12;
    const int btnW = (btnRow.getWidth() - gap * 3) / 4;
    repairMixButton.setBounds(btnRow.removeFromLeft(btnW));
    btnRow.removeFromLeft(gap);
    moreProfessionalButton.setBounds(btnRow.removeFromLeft(btnW));
    btnRow.removeFromLeft(gap);
    masterMagicButton.setBounds(btnRow.removeFromLeft(btnW));
    btnRow.removeFromLeft(gap);
    clientSatisfactionButton.setBounds(btnRow);
}

void PlaceboWizardAudioProcessorEditor::drawEnchantedBackground(juce::Graphics& g) const
{
    const auto bounds = getLocalBounds().toFloat();

    // Deep enchanted studio gradient
    juce::ColourGradient bg(
        juce::Colour(0xFF161032), bounds.getCentreX(), 0.0f,
        juce::Colour(0xFF070712), bounds.getCentreX(), bounds.getBottom(),
        false);
    bg.addColour(0.45, juce::Colour(0xFF0D0B21));
    g.setGradientFill(bg);
    g.fillRect(bounds);

    // Subtle arcane vignette & ambient indigo glow
    juce::ColourGradient centerGlow(
        juce::Colour(0x284D349C), wizardArea.getCentreX(), wizardArea.getCentreY(),
        juce::Colours::transparentBlack, bounds.getRight(), bounds.getBottom(),
        true);
    g.setGradientFill(centerGlow);
    g.fillRect(bounds);

    // Outer gilded studio border
    g.setColour(juce::Colour(0xFFC99D46).withAlpha(0.35f));
    g.drawRoundedRectangle(bounds.reduced(6.0f), 10.0f, 1.2f);

    // Header title & subtitle
    const float w = bounds.getWidth();
    const float headerH = juce::jlimit(64.0f, 92.0f, bounds.getHeight() * 0.13f);

    g.setColour(juce::Colour(0xFFF3D587));
    g.setFont(juce::Font(juce::FontOptions(22.0f, juce::Font::bold)));
    g.drawText(juce::String::fromUTF8("CRAY LDR \xE2\x80\x94 PLACEBO WIZARD"),
               24.0f, 12.0f, w - 48.0f, 28.0f, juce::Justification::centred);

    g.setColour(juce::Colour(0xFFB5ABD8));
    g.setFont(juce::Font(juce::FontOptions(11.5f, juce::Font::bold)));
    g.drawText("THE ULTIMATE CLIENT SATISFACTION PROCESSOR",
               24.0f, 40.0f, w - 48.0f, 18.0f, juce::Justification::centred);

    // Subtle divider line under header
    juce::ColourGradient divGrad(
        juce::Colours::transparentBlack, 30.0f, headerH,
        juce::Colours::transparentBlack, w - 30.0f, headerH,
        false);
    divGrad.addColour(0.5, juce::Colour(0x88E7BA59));
    g.setGradientFill(divGrad);
    g.fillRect(30.0f, headerH, w - 60.0f, 1.2f);

    // Wizard pedestal / spellbook stage frame
    if (!wizardArea.isEmpty())
    {
        g.setColour(juce::Colour(0x80090818));
        g.fillRoundedRectangle(wizardArea, 10.0f);
        g.setColour(juce::Colour(0xFFC99D46).withAlpha(0.35f));
        g.drawRoundedRectangle(wizardArea, 10.0f, 1.0f);
    }

    // Fader bank spellbook console frame
    if (!faderBankArea.isEmpty())
    {
        g.setColour(juce::Colour(0x990B0A1B));
        g.fillRoundedRectangle(faderBankArea, 10.0f);
        g.setColour(juce::Colour(0xFFC99D46).withAlpha(0.42f));
        g.drawRoundedRectangle(faderBankArea, 10.0f, 1.2f);
    }
}

void PlaceboWizardAudioProcessorEditor::paint(juce::Graphics& g)
{
    drawEnchantedBackground(g);
    wizard.paint(g);
}

void PlaceboWizardAudioProcessorEditor::drawSpellBeam(juce::Graphics& g,
                                                      juce::Point<float> from,
                                                      juce::Point<float> to,
                                                      float alpha) const
{
    if (alpha <= 0.01f)
        return;

    const juce::Point<float> ctrl((from.x + to.x) * 0.5f,
                                  std::min(from.y, to.y) - 38.0f);

    juce::Path beam;
    beam.startNewSubPath(from);
    beam.quadraticTo(ctrl, to);

    // Outer arcane blue-gold glow
    g.setColour(juce::Colour::fromFloatRGBA(0.45f, 0.78f, 1.0f, 0.25f * alpha));
    g.strokePath(beam, juce::PathStrokeType(9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Mid golden core
    g.setColour(juce::Colour::fromFloatRGBA(1.0f, 0.85f, 0.36f, 0.70f * alpha));
    g.strokePath(beam, juce::PathStrokeType(3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Bright white filament
    g.setColour(juce::Colours::white.withAlpha(0.85f * alpha));
    g.strokePath(beam, juce::PathStrokeType(1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void PlaceboWizardAudioProcessorEditor::drawRepairMixOverlay(juce::Graphics& g) const
{
    if (repairMixAnimSec <= 0.0f)
        return;

    const float p = 1.0f - (repairMixAnimSec / repairMixDurationSec);
    const float alpha = std::sin(p * juce::MathConstants<float>::pi);
    const auto tip = wizard.getWandTipPosition();

    // Expanding golden rune circle at wand tip
    const float r = 24.0f + p * 86.0f;
    g.setColour(juce::Colour::fromFloatRGBA(1.0f, 0.84f, 0.32f, 0.65f * alpha));
    g.drawEllipse(tip.x - r, tip.y - r, r * 2.0f, r * 2.0f, 2.0f);
    g.drawEllipse(tip.x - r * 0.72f, tip.y - r * 0.72f, r * 1.44f, r * 1.44f, 1.2f);

    // Sweeping golden spell wave across the fader bank
    const float sweepX = juce::jmap(p, 0.0f, 1.0f, wizardArea.getCentreX(), faderBankArea.getRight() + 40.0f);
    juce::ColourGradient wave(
        juce::Colours::transparentBlack, sweepX - 60.0f, faderBankArea.getCentreY(),
        juce::Colours::transparentBlack, sweepX + 60.0f, faderBankArea.getCentreY(),
        false);
    wave.addColour(0.5, juce::Colour::fromFloatRGBA(1.0f, 0.86f, 0.38f, 0.32f * alpha));
    g.setGradientFill(wave);
    g.fillRoundedRectangle(faderBankArea, 10.0f);
}

void PlaceboWizardAudioProcessorEditor::drawMoreProfessionalOverlay(juce::Graphics& g) const
{
    if (moreProAnimSec <= 0.0f)
        return;

    const float p = 1.0f - (moreProAnimSec / moreProDurationSec);
    const float alpha = std::sin(p * juce::MathConstants<float>::pi);
    const auto bounds = getLocalBounds().toFloat();

    // Premium golden border illumination
    g.setColour(juce::Colour::fromFloatRGBA(1.0f, 0.84f, 0.34f, 0.45f * alpha));
    g.drawRoundedRectangle(bounds.reduced(6.0f), 10.0f, 3.2f);
    g.drawRoundedRectangle(faderBankArea, 10.0f, 2.4f);

    // Soundless golden harmonic shimmer
    const float shimmerY = juce::jmap(p, 0.0f, 1.0f, faderBankArea.getBottom(), faderBankArea.getY());
    juce::ColourGradient sheen(
        juce::Colours::transparentBlack, faderBankArea.getX(), shimmerY - 36.0f,
        juce::Colours::transparentBlack, faderBankArea.getX(), shimmerY + 36.0f,
        false);
    sheen.addColour(0.5, juce::Colour::fromFloatRGBA(1.0f, 0.88f, 0.48f, 0.25f * alpha));
    g.setGradientFill(sheen);
    g.fillRoundedRectangle(faderBankArea, 10.0f);
}

void PlaceboWizardAudioProcessorEditor::drawMasterMagicOverlay(juce::Graphics& g) const
{
    if (masterMagicAnimSec <= 0.0f)
        return;

    const float p = 1.0f - (masterMagicAnimSec / masterMagicDurationSec);
    const auto tip = wizard.getWandTipPosition();

    // Energy build-up orb at wand tip
    if (p < 0.45f)
    {
        const float charge = std::sin((p / 0.45f) * juce::MathConstants<float>::pi);
        const float r = 18.0f + charge * 32.0f;
        juce::ColourGradient orb(
            juce::Colour::fromFloatRGBA(1.0f, 0.94f, 0.72f, 0.85f * charge),
            tip.x, tip.y,
            juce::Colours::transparentBlack,
            tip.x + r, tip.y,
            true);
        g.setGradientFill(orb);
        g.fillEllipse(tip.x - r, tip.y - r, r * 2.0f, r * 2.0f);
    }

    // Expanding spell shockwave across the entire interface
    if (p >= 0.22f)
    {
        const float waveP = (p - 0.22f) / 0.78f;
        const float fade = std::sin(waveP * juce::MathConstants<float>::pi);
        const float maxR = static_cast<float>(getWidth()) * 1.15f;
        const float r = waveP * maxR;

        g.setColour(juce::Colour::fromFloatRGBA(1.0f, 0.85f, 0.36f, 0.55f * fade));
        g.drawEllipse(tip.x - r, tip.y - r, r * 2.0f, r * 2.0f, 4.0f);

        g.setColour(juce::Colour::fromFloatRGBA(0.56f, 0.78f, 1.0f, 0.35f * fade));
        g.drawEllipse(tip.x - r * 0.86f, tip.y - r * 0.86f, r * 1.72f, r * 1.72f, 2.2f);
    }
}

void PlaceboWizardAudioProcessorEditor::drawClientSatisfiedOverlay(juce::Graphics& g) const
{
    if (clientSatisfiedAnimSec <= 0.0f)
        return;

    const float p = 1.0f - (clientSatisfiedAnimSec / clientSatisfiedDurationSec);
    const float alpha = std::min(1.0f, std::sin(p * juce::MathConstants<float>::pi) * 1.35f);

    const float bannerW = std::min(420.0f, getWidth() * 0.48f);
    const float bannerH = 64.0f;
    const juce::Rectangle<float> banner(getWidth() * 0.5f - bannerW * 0.5f,
                                        getHeight() * 0.20f,
                                        bannerW, bannerH);

    g.setColour(juce::Colour(0xEE140F2D).withAlpha(alpha));
    g.fillRoundedRectangle(banner, 10.0f);

    g.setColour(juce::Colour(0xFFF6CE6D).withAlpha(alpha));
    g.drawRoundedRectangle(banner, 10.0f, 2.0f);

    g.setColour(juce::Colour(0xFFFFF1C4).withAlpha(alpha));
    g.setFont(juce::Font(juce::FontOptions(22.0f, juce::Font::bold)));
    g.drawText("CLIENT SATISFIED", banner.toNearestInt(), juce::Justification::centred);
}

void PlaceboWizardAudioProcessorEditor::paintOverChildren(juce::Graphics& g)
{
    drawSpellBeam(g, wizard.getWandTipPosition(), lastBeamTarget, beamAlpha);
    drawRepairMixOverlay(g);
    drawMoreProfessionalOverlay(g);
    drawMasterMagicOverlay(g);
    particles.paint(g);
    drawClientSatisfiedOverlay(g);
}
