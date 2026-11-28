#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "VintageLookAndFeel.h"

class Opto2AAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Opto2AAudioProcessorEditor(Opto2AAudioProcessor&);
    ~Opto2AAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void updateControlReadouts();

    Opto2AAudioProcessor& audioProcessor;
    VintageLookAndFeel vintageLaf;
    juce::Slider gainSlider, peakReductionSlider;
    juce::Label gainValueLabel, peakReductionValueLabel, inputLevelLabel;
    juce::ToggleButton limitToggle { "LIMIT" };
    VUMeterComponent vuMeter;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SliderAttachment> gainAttachment;
    std::unique_ptr<SliderAttachment> peakRedAttachment;
    std::unique_ptr<ButtonAttachment> limitAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Opto2AAudioProcessorEditor)
};