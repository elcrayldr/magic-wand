#include "PluginProcessor.h"
#include "ParameterIds.h"
#include "MeterBallistics.h"

#include <array>
#include <cmath>
#include <cstring>
#include <iostream>
#include <vector>

namespace
{
void fillTestSignal(juce::AudioBuffer<float>& buffer, double sampleRate)
{
    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();
    juce::Random rng(42);

    for (int ch = 0; ch < numChannels; ++ch)
    {
        float* data = buffer.getWritePointer(ch);
        for (int i = 0; i < numSamples; ++i)
        {
            const double t = static_cast<double>(i) / sampleRate;
            const float sine = 0.45f * static_cast<float>(std::sin(2.0 * juce::MathConstants<double>::pi * (220.0 + ch * 110.0) * t));
            const float noise = 0.25f * (rng.nextFloat() * 2.0f - 1.0f);
            const float impulse = (i == 17) ? 0.9f : 0.0f;
            data[i] = sine + noise + impulse;
        }
    }
}

bool buffersAreBitIdentical(const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b)
{
    if (a.getNumChannels() != b.getNumChannels() || a.getNumSamples() != b.getNumSamples())
        return false;

    for (int ch = 0; ch < a.getNumChannels(); ++ch)
    {
        if (std::memcmp(a.getReadPointer(ch),
                        b.getReadPointer(ch),
                        static_cast<size_t>(a.getNumSamples()) * sizeof(float)) != 0)
        {
            return false;
        }
    }
    return true;
}

bool testPassThroughConfiguration(double sampleRate, int numChannels)
{
    PlaceboWizardAudioProcessor processor;

    const auto channelSet = (numChannels == 1)
                                ? juce::AudioChannelSet::mono()
                                : juce::AudioChannelSet::stereo();

    juce::AudioProcessor::BusesLayout layout;
    layout.inputBuses.add(channelSet);
    layout.outputBuses.add(channelSet);

    if (!processor.isBusesLayoutSupported(layout))
    {
        std::cerr << "FAIL: Layout not supported for " << numChannels << " channels\n";
        return false;
    }

    processor.setBusesLayout(layout);
    constexpr int blockSize = 512;
    processor.prepareToPlay(sampleRate, blockSize);

    if (processor.getLatencySamples() != 0)
    {
        std::cerr << "FAIL: Latency is non-zero (" << processor.getLatencySamples() << ")\n";
        return false;
    }

    const std::array<float, 3> testValues { 0.0f, 50.0f, 100.0f };
    const std::array<const char*, 5> paramIds {
        PlaceboParams::brightness,
        PlaceboParams::punch,
        PlaceboParams::warmth,
        PlaceboParams::presence,
        PlaceboParams::air
    };

    for (float val : testValues)
    {
        for (const char* id : paramIds)
        {
            if (auto* param = processor.getAPVTS().getParameter(id))
                param->setValueNotifyingHost(val / 100.0f);
        }

        juce::AudioBuffer<float> input(numChannels, blockSize);
        fillTestSignal(input, sampleRate);

        juce::AudioBuffer<float> processed(numChannels, blockSize);
        processed.makeCopyOf(input);

        juce::MidiBuffer midi;
        processor.processBlock(processed, midi);

        if (!buffersAreBitIdentical(input, processed))
        {
            std::cerr << "FAIL: Audio modified at " << sampleRate << " Hz, "
                      << numChannels << " ch, faders=" << val << "%\n";
            return false;
        }

        // Verify input and output meters match exact peak
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float expectedPeak = input.getMagnitude(ch, 0, blockSize);
            const float inPeak = processor.consumeInputPeak(ch);
            const float outPeak = processor.consumeOutputPeak(ch);

            if (std::abs(inPeak - expectedPeak) > 1.0e-6f
                || std::abs(outPeak - expectedPeak) > 1.0e-6f)
            {
                std::cerr << "FAIL: Meter peak mismatch on ch " << ch << "\n";
                return false;
            }
        }
    }

    return true;
}

bool testParametersAndStatePersistence()
{
    PlaceboWizardAudioProcessor writer;
    const std::array<std::pair<const char*, float>, 5> expected { {
        { PlaceboParams::brightness, 12.5f },
        { PlaceboParams::punch,      87.0f },
        { PlaceboParams::warmth,     33.3f },
        { PlaceboParams::presence,   99.5f },
        { PlaceboParams::air,         0.0f }
    } };

    for (const auto& [id, targetPercent] : expected)
    {
        auto* raw = writer.getAPVTS().getRawParameterValue(id);
        if (raw == nullptr || std::abs(raw->load() - 50.0f) > 0.01f)
        {
            std::cerr << "FAIL: Default value for " << id << " is not 50%\n";
            return false;
        }

        auto* param = writer.getAPVTS().getParameter(id);
        param->setValueNotifyingHost(targetPercent / 100.0f);
    }

    juce::MemoryBlock stateBlock;
    writer.getStateInformation(stateBlock);

    PlaceboWizardAudioProcessor reader;
    reader.setStateInformation(stateBlock.getData(), static_cast<int>(stateBlock.getSize()));

    for (const auto& [id, targetPercent] : expected)
    {
        auto* raw = reader.getAPVTS().getRawParameterValue(id);
        if (raw == nullptr || std::abs(raw->load() - targetPercent) > 0.2f)
        {
            std::cerr << "FAIL: State restore mismatch for " << id << "\n";
            return false;
        }
    }

    return true;
}

bool testMeterBallistics()
{
    MeterBallistics ballistics;
    const float attackLevel = ballistics.update(1.0f, 1.0f / 60.0f);
    if (attackLevel <= 0.8f)
    {
        std::cerr << "FAIL: MeterBallistics attack did not reach 0 dB\n";
        return false;
    }

    const float decayed = ballistics.update(0.0f, 0.2f);
    if (decayed >= attackLevel)
    {
        std::cerr << "FAIL: MeterBallistics did not decay smoothly\n";
        return false;
    }

    return true;
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    const std::array<double, 4> sampleRates { 44100.0, 48000.0, 88200.0, 96000.0 };
    const std::array<int, 2> channelCounts { 1, 2 };

    for (double sr : sampleRates)
    {
        for (int ch : channelCounts)
        {
            if (!testPassThroughConfiguration(sr, ch))
                return 1;
        }
    }

    if (!testParametersAndStatePersistence())
        return 1;

    if (!testMeterBallistics())
        return 1;

    std::cout << "ALL PLACEBO WIZARD TESTS PASSED (bit-exact pass-through, state, meters).\n";
    return 0;
}
