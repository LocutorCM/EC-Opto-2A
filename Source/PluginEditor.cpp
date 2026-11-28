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

    auto setupReadout = [this](juce::Label& label)
    {
        label.setFont(juce::FontOptions(14.0f, juce::Font::bold));
        label.setColour(juce::Label:: textColourId, juce::Colour(0xfff5e6bd));
        label.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(label);
    };

    setupKnob(gainSlider);
    setupKnob(peakReductionSlider);
    setupReadout(gainValueLabel);
    setupReadout(peakReductionValueLabel);
    setupReadout(inputLevelLabel);

    addAndMakeVisible(limitToggle);
    addAndMakeVisible(vuMeter);

    gainAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts, "gain", gainSlider);
    peakRedAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts, "peakReduction", peakReductionSlider);
    limitAttachment = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "limitMode", limitToggle);

    gainSlider.onValueChange = [this] { updateControlReadouts(); };
    peakReductionSlider.onValueChange = [this] { updateControlReadouts(); };

    setSize(680, 285);
    updateControlReadouts();
    startTimerHz(15);
}

Opto2AAudioProcessorEditor::~Opto2AAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void Opto2AAudioProcessorEditor::updateControlReadouts()
{
    gainValueLabel.setText(juce::String(gainSlider.getValue(), 1) + " dB",
                           juce::dontSendNotification);
    peakReductionValueLabel.setText(juce::String(peakReductionSlider.getValue(), 1),
                                    juce::dontSendNotification);
}

void Opto2AAudioProcessorEditor::timerCallback()
{
    const float inputDb = audioProcessor.getInputPeakDb();
    const auto inputText = inputDb <= -99.9f
        ? juce::String("-INF dBFS")
        : juce::String(inputDb, 1) + " dBFS";
    inputLevelLabel.setText("INPUT  " + inputText, juce::dontSendNotification);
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
    g.drawText("GAIN", 75, 235, 120, 18, juce::Justification::centred);
    g.drawText("PEAK REDUCTION", 475, 235, 140, 18, juce::Justification::centred);
    g.drawText("COMPRESS", 38, 130, 80, 20, juce::Justification::left);
}

void Opto2AAudioProcessorEditor::resized()
{
    limitToggle.setBounds(35, 105, 80, 26);
    gainSlider.setBounds(75, 85, 120, 120);
    gainValueLabel.setBounds(75, 205, 120, 25);
    inputLevelLabel.setBounds(30, 255, 210, 20);

    vuMeter.setBounds(235, 65, 210, 155);

    peakReductionSlider.setBounds(485, 85, 120, 120);
    peakReductionValueLabel.setBounds(485, 205, 120, 25);
}