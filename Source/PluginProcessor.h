#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>

class PlaceboWizardAudioProcessor final : public juce::AudioProcessor
{
public:
    PlaceboWizardAudioProcessor();
    ~PlaceboWizardAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;
    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    float consumeInputPeak(int channel) noexcept;
    float consumeOutputPeak(int channel) noexcept;
    int getActiveChannelCount() const noexcept { return activeChannelCount.load(std::memory_order_relaxed); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    static void updateAtomicPeak(std::atomic<float>& target, float newPeak) noexcept;
    void updateToneFilters(float brightness, float punch, float warmth, float presence, float air);
    juce::AudioProcessorValueTreeState apvts;

    std::array<std::atomic<float>*, 5> parameterValues {};
    std::array<std::array<juce::IIRFilter, 5>, 2> toneFilters;
    std::array<float, 5> smoothedPercentages { 50.0f, 50.0f, 50.0f, 50.0f, 50.0f };
    double currentSampleRate = 44100.0;
    bool toneProcessingActive = false;

    std::array<std::atomic<float>, 2> inputPeaks { 0.0f, 0.0f };
    std::array<std::atomic<float>, 2> outputPeaks { 0.0f, 0.0f };
    std::atomic<int> activeChannelCount { 2 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PlaceboWizardAudioProcessor)
};
