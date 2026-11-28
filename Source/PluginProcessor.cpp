#include "PluginProcessor.h"
#include "PluginEditor.h"

Opto2AAudioProcessor::Opto2AAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout Opto2AAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "gain", "Gain", juce::NormalisableRange<float>(0.0f, 40.0f, 0.1f), 10.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "peakReduction", "Peak Reduction", juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 35.0f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "limitMode", "Compress / Limit", false));
    return { params.begin(), params.end() };
}

void Opto2AAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec {
        sampleRate,
        static_cast<juce::uint32>(samplesPerBlock),
        static_cast<juce::uint32>(getTotalNumOutputChannels())
    };
    optoDsp.prepare(spec);
    inputPeakDb.store(-100.0f, std::memory_order_relaxed);
}

bool Opto2AAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    return (output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo())
        && output == layouts.getMainInputChannelSet();
}

void Opto2AAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    float inputPeak = 0.0f;
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        const auto* data = buffer.getReadPointer(channel);
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
            inputPeak = juce::jmax(inputPeak, std::abs(data[sample]));
    }

    inputPeakDb.store(juce::Decibels::gainToDecibels(inputPeak, -100.0f),
                      std::memory_order_relaxed);

    const float gain = apvts.getRawParameterValue("gain")->load();
    const float peakRed = apvts.getRawParameterValue("peakReduction")->load();
    const bool isLimit = apvts.getRawParameterValue("limitMode")->load() > 0.5f;
    optoDsp.process(buffer, peakRed, gain, isLimit);
}

juce::AudioProcessorEditor* Opto2AAudioProcessor::createEditor()
{
    return new Opto2AAudioProcessorEditor(*this);
}

void Opto2AAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void Opto2AAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Opto2AAudioProcessor();
}