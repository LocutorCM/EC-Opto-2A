#include "PluginEditor.h"

Opto2AAudioProcessorEditor::Opto2AAudioProcessorEditor(Opto2AAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      vuMeter([&p]() { return p.getCurrentGainReduction(); })
{
    setLookAndFeel(&vintageLaf);

    auto setupKnob = [this](juce::Slider& slider)
    {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        addAndMakeVisible(slider);
    };

    setupKnob(gainSlider);
    setupKnob(peakReductionSlider);
    addAndMakeVisible(limitToggle);
    addAndMakeVisible(vuMeter);

    gainAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts, "gain", gainSlider);
    peakRedAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts, "peakReduction", peakReductionSlider);
    limitAttachment = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "limitMode", limitToggle);
    setSize(680, 260);
}

Opto2AAudioProcessorEditor::~Opto2AAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
}

void Opto2AAudioProcessorEditor::paint(juce::Graphics& g)
{
    juce::ColourGradient panelGrad(juce::Colour(0xff9da3a8), 0, 0,
                                   juce::Colour(0xff7e8489), 0, static_cast<float>(getHeight()), false);
    g.setGradientFill(panelGrad);
    g.fillAll();

    g.setColour(juce::Colour(0xff3a3d40));
    g.drawRect(getLocalBounds(), 4);

    g.setColour(juce::Colour(0xff1c1e20));
    g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    g.drawText("EC AUDIO  |  OPTO 2A", 24, 18, 320, 28, juce::Justification::left);

    g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    g.drawText("GAIN", 75, 215, 110, 20, juce::Justification::centred);
    g.drawText("PEAK REDUCTION", 475, 215, 140, 20, juce::Justification::centred);
    g.drawText("COMPRESS", 38, 130, 80, 20, juce::Justification::left);
}

void Opto2AAudioProcessorEditor::resized()
{
    limitToggle.setBounds(35, 105, 80, 26);
    gainSlider.setBounds(75, 85, 120, 120);
    vuMeter.setBounds(235, 65, 210, 135);
    peakReductionSlider.setBounds(485, 85, 120, 120);
}
