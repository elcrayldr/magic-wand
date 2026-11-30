#include "PluginProcessor.h"
#include "ParameterIds.h"

#ifndef PLACEBO_WIZARD_HEADLESS_TESTS
    #include "PluginEditor.h"
#endif

#include <algorithm>
#include <cmath>

PlaceboWizardAudioProcessor::PlaceboWizardAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PlaceboWizardState", createParameterLayout())
{
    parameterValues = {
        apvts.getRawParameterValue(PlaceboParams::brightness),
        apvts.getRawParameterValue(PlaceboParams::punch),
        apvts.getRawParameterValue(PlaceboParams::warmth),
        apvts.getRawParameterValue(PlaceboParams::presence),
        apvts.getRawParameterValue(PlaceboParams::air)
    };
}

juce::AudioProcessorValueTreeState::ParameterLayout PlaceboWizardAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    auto makePercentParam = [](const char* id, const char* name)
    {
        return std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { id, 1 }, name,
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 50.0f,
            juce::AudioParameterFloatAttributes().withLabel("%"));
    };

    params.push_back(makePercentParam(PlaceboParams::brightness, "BRIGHTNESS"));
    params.push_back(makePercentParam(PlaceboParams::punch, "PUNCH"));
    params.push_back(makePercentParam(PlaceboParams::warmth, "WARMTH"));
    params.push_back(makePercentParam(PlaceboParams::presence, "PRESENCE"));
    params.push_back(makePercentParam(PlaceboParams::air, "AIR"));
    return { params.begin(), params.end() };
}

const juce::String PlaceboWizardAudioProcessor::getName() const { return "CRAY LDR - PLACEBO WIZARD"; }
bool PlaceboWizardAudioProcessor::acceptsMidi() const { return false; }
bool PlaceboWizardAudioProcessor::producesMidi() const { return false; }
bool PlaceboWizardAudioProcessor::isMidiEffect() const { return false; }
double PlaceboWizardAudioProcessor::getTailLengthSeconds() const { return 0.0; }
int PlaceboWizardAudioProcessor::getNumPrograms() { return 1; }
int PlaceboWizardAudioProcessor::getCurrentProgram() { return 0; }
void PlaceboWizardAudioProcessor::setCurrentProgram(int) {}
const juce::String PlaceboWizardAudioProcessor::getProgramName(int) { return "Default"; }
void PlaceboWizardAudioProcessor::changeProgramName(int, const juce::String&) {}

void PlaceboWizardAudioProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = std::max(22050.0, sampleRate);
    setLatencySamples(0);
    smoothedPercentages.fill(50.0f);
    toneProcessingActive = false;

    for (auto& channelFilters : toneFilters)
        for (auto& filter : channelFilters)
            filter.reset();

    for (auto& p : inputPeaks) p.store(0.0f, std::memory_order_relaxed);
    for (auto& p : outputPeaks) p.store(0.0f, std::memory_order_relaxed);
}

void PlaceboWizardAudioProcessor::releaseResources() {}

bool PlaceboWizardAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto mainOut = layouts.getMainOutputChannelSet();
    const auto mainIn = layouts.getMainInputChannelSet();
    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;
    return mainIn == mainOut;
}

void PlaceboWizardAudioProcessor::updateToneFilters(float brightness, float punch, float warmth,
                                                     float presence, float air)
{
    const auto gain = [](float percent, float maxDb)
    {
        return juce::Decibels::decibelsToGain((percent - 50.0f) * (maxDb / 50.0f));
    };

    const std::array<juce::IIRCoefficients, 5> coefficients {
        juce::IIRCoefficients::makeHighShelf(currentSampleRate, 5200.0, 0.707, gain(brightness, 1.5f)),
        juce::IIRCoefficients::makePeakFilter(currentSampleRate, 105.0, 0.85, gain(punch, 1.0f)),
        juce::IIRCoefficients::makeLowShelf(currentSampleRate, 155.0, 0.707, gain(warmth, 1.5f)),
        juce::IIRCoefficients::makePeakFilter(currentSampleRate, 3200.0, 0.85, gain(presence, 1.5f)),
        juce::IIRCoefficients::makeHighShelf(currentSampleRate, 12000.0, 0.707, gain(air, 1.0f))
    };

    for (auto& channelFilters : toneFilters)
        for (size_t band = 0; band < coefficients.size(); ++band)
            channelFilters[band].setCoefficients(coefficients[band]);
}

void PlaceboWizardAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int inputChannels = getTotalNumInputChannels();
    const int outputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int ch = inputChannels; ch < outputChannels; ++ch)
        buffer.clear(ch, 0, numSamples);

    const int meteredChannels = std::min(inputChannels, 2);
    activeChannelCount.store(std::max(1, meteredChannels), std::memory_order_relaxed);

    for (int ch = 0; ch < meteredChannels; ++ch)
        updateAtomicPeak(inputPeaks[static_cast<size_t>(ch)],
                         buffer.getMagnitude(ch, 0, numSamples));

    // Smooth parameter changes over approximately 30 ms to prevent zipper noise.
    const float smoothing = 1.0f - std::exp(-static_cast<float>(numSamples)
                                             / static_cast<float>(currentSampleRate * 0.03));
    for (size_t i = 0; i < smoothedPercentages.size(); ++i)
    {
        const float target = parameterValues[i] != nullptr
                                 ? parameterValues[i]->load(std::memory_order_relaxed)
                                 : 50.0f;
        smoothedPercentages[i] += (target - smoothedPercentages[i]) * smoothing;
    }

    toneProcessingActive = false;
    for (const float value : smoothedPercentages)
        toneProcessingActive = toneProcessingActive || std::abs(value - 50.0f) > 0.0001f;

    if (toneProcessingActive && meteredChannels > 0 && numSamples > 0)
    {
        updateToneFilters(smoothedPercentages[0], smoothedPercentages[1],
                          smoothedPercentages[2], smoothedPercentages[3],
                          smoothedPercentages[4]);

        for (int ch = 0; ch < meteredChannels; ++ch)
        {
            float* samples = buffer.getWritePointer(ch);
            for (auto& filter : toneFilters[static_cast<size_t>(ch)])
                filter.processSamples(samples, numSamples);
        }
    }

    for (int ch = 0; ch < meteredChannels; ++ch)
        updateAtomicPeak(outputPeaks[static_cast<size_t>(ch)],
                         buffer.getMagnitude(ch, 0, numSamples));
}

void PlaceboWizardAudioProcessor::updateAtomicPeak(std::atomic<float>& target, float newPeak) noexcept
{
    float previous = target.load(std::memory_order_relaxed);
    while (newPeak > previous
           && !target.compare_exchange_weak(previous, newPeak,
                                             std::memory_order_relaxed,
                                             std::memory_order_relaxed)) {}
}

float PlaceboWizardAudioProcessor::consumeInputPeak(int channel) noexcept
{
    if (channel < 0 || channel >= 2) return 0.0f;
    return inputPeaks[static_cast<size_t>(channel)].exchange(0.0f, std::memory_order_relaxed);
}

float PlaceboWizardAudioProcessor::consumeOutputPeak(int channel) noexcept
{
    if (channel < 0 || channel >= 2) return 0.0f;
    return outputPeaks[static_cast<size_t>(channel)].exchange(0.0f, std::memory_order_relaxed);
}

bool PlaceboWizardAudioProcessor::hasEditor() const
{
#ifdef PLACEBO_WIZARD_HEADLESS_TESTS
    return false;
#else
    return true;
#endif
}

juce::AudioProcessorEditor* PlaceboWizardAudioProcessor::createEditor()
{
#ifdef PLACEBO_WIZARD_HEADLESS_TESTS
    return nullptr;
#else
    return new PlaceboWizardAudioProcessorEditor(*this);
#endif
}

void PlaceboWizardAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    const auto state = apvts.copyState();
    if (const auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void PlaceboWizardAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (const auto xmlState = getXmlFromBinary(data, sizeInBytes))
        if (xmlState->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

#ifndef PLACEBO_WIZARD_HEADLESS_TESTS
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PlaceboWizardAudioProcessor();
}
#endif
