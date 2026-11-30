#include "PluginProcessor.h"
#include "ParameterIds.h"
#include "MeterBallistics.h"

#include <array>
#include <cmath>
#include <cstring>
#include <iostream>

namespace
{
void fillTestSignal(juce::AudioBuffer<float>& buffer, double sampleRate)
{
    juce::Random rng(42);
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        float* data = buffer.getWritePointer(ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const double t = static_cast<double>(i) / sampleRate;
            const float sine = 0.45f * static_cast<float>(std::sin(
                2.0 * juce::MathConstants<double>::pi * (220.0 + ch * 110.0) * t));
            const float noise = 0.25f * (rng.nextFloat() * 2.0f - 1.0f);
            data[i] = sine + noise + ((i == 17) ? 0.9f : 0.0f);
        }
    }
}

bool buffersAreBitIdentical(const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b)
{
    if (a.getNumChannels() != b.getNumChannels() || a.getNumSamples() != b.getNumSamples())
        return false;
    for (int ch = 0; ch < a.getNumChannels(); ++ch)
        if (std::memcmp(a.getReadPointer(ch), b.getReadPointer(ch),
                        static_cast<size_t>(a.getNumSamples()) * sizeof(float)) != 0)
            return false;
    return true;
}

bool testNeutralPassThrough(double sampleRate, int channels)
{
    PlaceboWizardAudioProcessor processor;
    const auto channelSet = channels == 1 ? juce::AudioChannelSet::mono()
                                           : juce::AudioChannelSet::stereo();
    juce::AudioProcessor::BusesLayout layout;
    layout.inputBuses.add(channelSet);
    layout.outputBuses.add(channelSet);
    if (!processor.isBusesLayoutSupported(layout)) return false;
    processor.setBusesLayout(layout);
    constexpr int blockSize = 512;
    processor.prepareToPlay(sampleRate, blockSize);

    juce::AudioBuffer<float> input(channels, blockSize);
    fillTestSignal(input, sampleRate);
    juce::AudioBuffer<float> output(channels, blockSize);
    output.makeCopyOf(input);
    juce::MidiBuffer midi;
    processor.processBlock(output, midi);

    if (!buffersAreBitIdentical(input, output))
    {
        std::cerr << "FAIL: Neutral 50% is not bit-identical at " << sampleRate
                  << " Hz / " << channels << " channels\n";
        return false;
    }
    return processor.getLatencySamples() == 0;
}

bool testEveryControlChangesAudio(double sampleRate)
{
    const std::array<const char*, 5> ids {
        PlaceboParams::brightness, PlaceboParams::punch, PlaceboParams::warmth,
        PlaceboParams::presence, PlaceboParams::air
    };

    for (const char* id : ids)
    {
        PlaceboWizardAudioProcessor processor;
        juce::AudioProcessor::BusesLayout layout;
        layout.inputBuses.add(juce::AudioChannelSet::stereo());
        layout.outputBuses.add(juce::AudioChannelSet::stereo());
        processor.setBusesLayout(layout);
        constexpr int blockSize = 512;
        processor.prepareToPlay(sampleRate, blockSize);

        auto* parameter = processor.getAPVTS().getParameter(id);
        if (parameter == nullptr) return false;
        parameter->setValueNotifyingHost(1.0f);

        bool changed = false;
        juce::MidiBuffer midi;
        for (int block = 0; block < 40; ++block)
        {
            juce::AudioBuffer<float> buffer(2, blockSize);
            fillTestSignal(buffer, sampleRate);
            juce::AudioBuffer<float> original(2, blockSize);
            original.makeCopyOf(buffer);
            processor.processBlock(buffer, midi);

            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < blockSize; ++i)
                    if (!std::isfinite(buffer.getSample(ch, i))) return false;

            if (!buffersAreBitIdentical(original, buffer))
                changed = true;
        }

        if (!changed)
        {
            std::cerr << "FAIL: Control did not affect audio: " << id << "\n";
            return false;
        }
    }
    return true;
}

bool testParametersAndStatePersistence()
{
    PlaceboWizardAudioProcessor writer;
    const std::array<std::pair<const char*, float>, 5> expected {{
        { PlaceboParams::brightness, 12.5f }, { PlaceboParams::punch, 87.0f },
        { PlaceboParams::warmth, 33.3f }, { PlaceboParams::presence, 99.5f },
        { PlaceboParams::air, 0.0f }
    }};
    for (const auto& item : expected)
    {
        auto* raw = writer.getAPVTS().getRawParameterValue(item.first);
        if (raw == nullptr || std::abs(raw->load() - 50.0f) > 0.01f) return false;
        writer.getAPVTS().getParameter(item.first)->setValueNotifyingHost(item.second / 100.0f);
    }

    juce::MemoryBlock state;
    writer.getStateInformation(state);
    PlaceboWizardAudioProcessor reader;
    reader.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
    for (const auto& item : expected)
    {
        auto* raw = reader.getAPVTS().getRawParameterValue(item.first);
        if (raw == nullptr || std::abs(raw->load() - item.second) > 0.2f) return false;
    }
    return true;
}

bool testMeterBallistics()
{
    MeterBallistics ballistics;
    const float attack = ballistics.update(1.0f, 1.0f / 60.0f);
    if (attack <= 0.8f) return false;
    return ballistics.update(0.0f, 0.2f) < attack;
}
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    const std::array<double, 4> sampleRates { 44100.0, 48000.0, 88200.0, 96000.0 };
    for (double sr : sampleRates)
        for (int channels : { 1, 2 })
            if (!testNeutralPassThrough(sr, channels)) return 1;

    for (double sr : sampleRates)
        if (!testEveryControlChangesAudio(sr)) return 1;

    if (!testParametersAndStatePersistence() || !testMeterBallistics()) return 1;
    std::cout << "ALL PLACEBO WIZARD TESTS PASSED (neutral bypass, five tone controls, state, meters).\n";
    return 0;
}
