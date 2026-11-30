#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "PlaceboLookAndFeel.h"
#include "WizardCharacter.h"
#include "MagicalParticleSystem.h"
#include "LevelMeterComponent.h"

#include <array>
#include <memory>

class PlaceboWizardAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                              private juce::Timer
{
public:
    explicit PlaceboWizardAudioProcessorEditor(PlaceboWizardAudioProcessor& processor);
    ~PlaceboWizardAudioProcessorEditor() override;

    void paint(juce::Graphics& g) override;
    void paintOverChildren(juce::Graphics& g) override;
    void resized() override;

private:
    struct FaderStrip
    {
        juce::String paramId;
        juce::String title;
        juce::Slider slider;
        juce::Label titleLabel;
        juce::Label valueLabel;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
        float glow = 0.0f;
        bool isDragging = false;
    };

    void timerCallback() override;
    void setupFader(size_t index, const char* paramId, const juce::String& title);
    void setupActionButton(juce::TextButton& button, const juce::String& text);

    juce::Point<float> getFaderThumbPositionInEditor(size_t index) const;
    void triggerRepairMixAnimation();
    void triggerMoreProfessionalAnimation();
    void triggerMasterMagicAnimation();
    void triggerClientSatisfiedAnimation();
    void triggerRandomFaderPreset();

    void drawEnchantedBackground(juce::Graphics& g) const;
    void drawSpellBeam(juce::Graphics& g, juce::Point<float> from, juce::Point<float> to, float alpha) const;
    void drawRepairMixOverlay(juce::Graphics& g) const;
    void drawMoreProfessionalOverlay(juce::Graphics& g) const;
    void drawMasterMagicOverlay(juce::Graphics& g) const;
    void drawClientSatisfiedOverlay(juce::Graphics& g) const;

    PlaceboWizardAudioProcessor& audioProcessor;
    PlaceboLookAndFeel lookAndFeel;

    std::array<FaderStrip, 5> faders;

    juce::TextButton repairMixButton;
    juce::TextButton moreProfessionalButton;
    juce::TextButton masterMagicButton;
    juce::TextButton clientSatisfactionButton;

    LevelMeterComponent inputMeter { "INPUT" };
    LevelMeterComponent outputMeter { "OUTPUT" };

    WizardCharacter wizard;
    MagicalParticleSystem particles;

    juce::Rectangle<float> wizardArea;
    juce::Rectangle<float> faderBankArea;

    // Animation state
    juce::int64 lastFrameTimeMs = 0;
    float ambientTimeSec = 0.0f;
    float ambientMoteAccumSec = 0.0f;
    float trailParticleAccumSec = 0.0f;

    int activeFaderIndex = -1;

    // Random visual preset movement for the five placebo controls.
    std::array<double, 5> presetStartValues {};
    std::array<double, 5> presetTargetValues {};
    float presetAnimationElapsedSec = 0.0f;
    static constexpr float presetAnimationDurationSec = 0.72f;
    juce::Random presetRandom;
    float beamAlpha = 0.0f;
    juce::Point<float> lastBeamTarget { 0.0f, 0.0f };
    juce::Point<float> lastSpellTarget { 0.0f, 0.0f };

    // Timed spell animations (remaining seconds, > 0 when active)
    float repairMixAnimSec = 0.0f;
    static constexpr float repairMixDurationSec = 1.8f;

    float moreProAnimSec = 0.0f;
    static constexpr float moreProDurationSec = 2.0f;

    float masterMagicAnimSec = 0.0f;
    static constexpr float masterMagicDurationSec = 3.2f;

    float clientSatisfiedAnimSec = 0.0f;
    static constexpr float clientSatisfiedDurationSec = 2.6f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PlaceboWizardAudioProcessorEditor)
};
