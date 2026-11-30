#include "PluginProcessor.h"
#include "ParameterIds.h"

#ifndef PLACEBO_WIZARD_HEADLESS_TESTS
    #include "PluginEditor.h"
#endif

#include <algorithm>

PlaceboWizardAudioProcessor::PlaceboWizardAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PlaceboWizardState", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout PlaceboWizardAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto makePercentParam = [](const char* id, const char* name)
    {
        return std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { id, 1 },
            name,
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
            50.0f,
            juce::AudioParameterFloatAttributes().withLabel("%"));
    };

    params.push_back(makePercentParam(PlaceboParams::brightness, "BRIGHTNESS"));
    params.push_back(makePercentParam(PlaceboParams::punch,      "PUNCH"));
    params.push_back(makePercentParam(PlaceboParams::warmth,     "WARMTH"));
    params.push_back(makePercentParam(PlaceboParams::presence,   "PRESENCE"));
    params.push_back(makePercentParam(PlaceboParams::air,        "AIR"));

    return { params.begin(), params.end() };
}

const juce::String PlaceboWizardAudioProcessor::getName() const
{
    return "CRAY LDR - PLACEBO WIZARD";
}

bool PlaceboWizardAudioProcessor::acceptsMidi() const { return false; }
bool PlaceboWizardAudioProcessor::producesMidi() const { return false; }
bool PlaceboWizardAudioProcessor::isMidiEffect() const { return false; }
double PlaceboWizardAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int PlaceboWizardAudioProcessor::getNumPrograms() { return 1; }
int PlaceboWizardAudioProcessor::getCurrentProgram() { return 0; }
void PlaceboWizardAudioProcessor::setCurrentProgram(int) {}
const juce::String PlaceboWizardAudioProcessor::getProgramName(int) { return "Default"; }
void PlaceboWizardAudioProcessor::changeProgramName(int, const juce::String&) {}

void PlaceboWizardAudioProcessor::prepareToPlay(double /*sampleRate*/, int /*samplesPerBlock*/)
{
    setLatencySamples(0);

    for (auto& p : inputPeaks)
        p.store(0.0f, std::memory_order_relaxed);

    for (auto& p : outputPeaks)
        p.store(0.0f, std::memory_order_relaxed);
}

void PlaceboWizardAudioProcessor::releaseResources()
{
}

bool PlaceboWizardAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto mainOut = layouts.getMainOutputChannelSet();
    const auto mainIn  = layouts.getMainInputChannelSet();

    if (mainOut != juce::AudioChannelSet::mono()
        && mainOut != juce::AudioChannelSet::stereo())
    {
        return false;
    }

    return mainIn == mainOut;
}

void PlaceboWizardAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                               juce::MidiBuffer& /*midiMessages*/)
{
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples             = buffer.getNumSamples();

    // Clear any unused output channels if host provides more outputs than inputs.
    for (int ch = totalNumInputChannels; ch < totalNumOutputChannels; ++ch)
        buffer.clear(ch, 0, numSamples);

    // Measure incoming audio peak levels without modifying a single sample.
    const int meteredChannels = std::min(totalNumInputChannels, 2);
    activeChannelCount.store(std::max(1, meteredChannels), std::memory_order_relaxed);

    for (int ch = 0; ch < meteredChannels; ++ch)
    {
        const float peak = buffer.getMagnitude(ch, 0, numSamples);
        updateAtomicPeak(inputPeaks[static_cast<size_t>(ch)], peak);
        // Output is bit-identical to input; mirror exact measured peak to output meter.
        updateAtomicPeak(outputPeaks[static_cast<size_t>(ch)], peak);
    }

    // Audio samples in `buffer` are intentionally untouched: 100% transparent pass-through.
}

void PlaceboWizardAudioProcessor::updateAtomicPeak(std::atomic<float>& target, float newPeak) noexcept
{
    float prev = target.load(std::memory_order_relaxed);
    while (newPeak > prev
           && !target.compare_exchange_weak(prev, newPeak, std::memory_order_relaxed, std::memory_order_relaxed))
    {
    }
}

float PlaceboWizardAudioProcessor::consumeInputPeak(int channel) noexcept
{
    if (channel < 0 || channel >= 2)
        return 0.0f;

    return inputPeaks[static_cast<size_t>(channel)].exchange(0.0f, std::memory_order_relaxed);
}

float PlaceboWizardAudioProcessor::consumeOutputPeak(int channel) noexcept
{
    if (channel < 0 || channel >= 2)
        return 0.0f;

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
    {
        if (xmlState->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
    }
}

#ifndef PLACEBO_WIZARD_HEADLESS_TESTS
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PlaceboWizardAudioProcessor();
}
#endif
