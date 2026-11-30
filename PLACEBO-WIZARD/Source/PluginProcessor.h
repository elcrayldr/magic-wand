#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>

/**
 * CRAY LDR - PLACEBO WIZARD AudioProcessor.
 *
 * Strictly a transparent, bit-exact audio pass-through.
 * All parameters and UI controls are 100% visual-only and never modify audio.
 */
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

    /**
     * Atomically consumes and resets the peak linear amplitude for the given channel (0 or 1).
     * Safe to call from the GUI timer thread.
     */
    float consumeInputPeak(int channel) noexcept;
    float consumeOutputPeak(int channel) noexcept;
    int getActiveChannelCount() const noexcept { return activeChannelCount.load(std::memory_order_relaxed); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    static void updateAtomicPeak(std::atomic<float>& target, float newPeak) noexcept;

    juce::AudioProcessorValueTreeState apvts;

    std::array<std::atomic<float>, 2> inputPeaks { 0.0f, 0.0f };
    std::array<std::atomic<float>, 2> outputPeaks { 0.0f, 0.0f };
    std::atomic<int> activeChannelCount { 2 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PlaceboWizardAudioProcessor)
};
