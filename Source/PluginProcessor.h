#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "OptoDSP.h"
#include <atomic>

class Opto2AAudioProcessor : public juce::AudioProcessor
{
public:
    Opto2AAudioProcessor();
    ~Opto2AAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override { optoDsp.reset(); }
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "EC Opto 2A"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    float getCurrentGainReduction() const { return optoDsp.getGainReductionDb(); }
    float getInputPeakDb() const { return inputPeakDb.load(std::memory_order_relaxed); }

private:
    OptoDSP optoDsp;
    std::atomic<float> inputPeakDb { -100.0f };
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Opto2AAudioProcessor)
};