#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <utility>

class VintageLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, const float rotaryStartAngle,
                          const float rotaryEndAngle, juce::Slider&) override
    {
        auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                             static_cast<float>(width), static_cast<float>(height)).reduced(10.0f);
        const auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) / 2.0f;
        const auto centre = bounds.getCentre();
        const auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        g.setColour(juce::Colours::black.withAlpha(0.45f));
        g.fillEllipse(centre.x - radius + 3.0f, centre.y - radius + 5.0f, radius * 2.0f, radius * 2.0f);

        juce::ColourGradient knobGrad(juce::Colour(0xff2d2d2d), centre.x, centre.y - radius,
                                      juce::Colour(0xff111111), centre.x, centre.y + radius, false);
        g.setGradientFill(knobGrad);
        g.fillEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

        g.setColour(juce::Colour(0xff444444));
        g.drawEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 2.0f);

        juce::Path pointer;
        const float pointerLength = radius * 0.72f;
        constexpr float pointerThickness = 3.5f;
        pointer.addRoundedRectangle(-pointerThickness * 0.5f, -radius + 5.0f,
                                    pointerThickness, pointerLength, 1.5f);
        pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
        g.setColour(juce::Colour(0xfff4f1ea));
        g.fillPath(pointer);
    }
};

class VUMeterComponent : public juce::Component, private juce::Timer
{
public:
    explicit VUMeterComponent(std::function<float()> grSupplier)
        : getGainReduction(std::move(grSupplier))
    {
        startTimerHz(30);
    }

    void paint(juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();
        g.setColour(juce::Colour(0xff181818));
        g.fillRoundedRectangle(bounds, 6.0f);

        auto screen = bounds.reduced(6.0f);
        juce::ColourGradient bgGrad(juce::Colour(0xfff7e3b5), screen.getCentreX(), screen.getY(),
                                    juce::Colour(0xffd9b87c), screen.getCentreX(), screen.getBottom(), false);
        g.setGradientFill(bgGrad);
        g.fillRoundedRectangle(screen, 3.0f);

        g.setColour(juce::Colour(0xff222222));
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText("GAIN REDUCTION", screen.removeFromBottom(16.0f), juce::Justification::centred);

        const auto pivot = juce::Point<float>(screen.getCentreX(), screen.getBottom() + 18.0f);
        const float arcRadius = screen.getHeight() * 0.92f;
        constexpr float minAngle = -0.68f;
        constexpr float maxAngle = 0.58f;

        for (int db = -20; db <= 0; db += 4)
        {
            const float norm = (static_cast<float>(db) + 20.0f) / 20.0f;
            const float a = minAngle + norm * (maxAngle - minAngle);
            const auto p1 = pivot.getPointOnCircumference(arcRadius - 5.0f, a);
            const auto p2 = pivot.getPointOnCircumference(arcRadius + 1.0f, a);

            g.setColour(db >= -4 ? juce::Colour(0xff9b2922) : juce::Colour(0xff29231b));
            g.drawLine(p1.x, p1.y, p2.x, p2.y, 1.4f);

            const auto textPoint = pivot.getPointOnCircumference(arcRadius - 16.0f, a);
            g.setColour(juce::Colour(0xff30271d));
            g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
            g.drawText(juce::String(db), juce::Rectangle<float>(textPoint.x - 11.0f,
                      textPoint.y - 6.0f, 22.0f, 12.0f), juce::Justification::centred);
        }

        const float clampedGr = juce::jlimit(-20.0f, 0.0f, smoothedGr);
        const float normNeedle = (clampedGr + 20.0f) / 20.0f;
        const float needleAngle = minAngle + normNeedle * (maxAngle - minAngle);
        const auto needleTip = pivot.getPointOnCircumference(arcRadius - 7.0f, needleAngle);

        g.setColour(juce::Colour(0xff1a1a1a));
        g.drawLine(pivot.x, pivot.y, needleTip.x, needleTip.y, 2.0f);
        g.setColour(juce::Colour(0xff1a1a1a));
        g.fillEllipse(pivot.x - 3.0f, pivot.y - 3.0f, 6.0f, 6.0f);

        const float actualGr = juce::jlimit(-99.0f, 0.0f, getGainReduction());
        const juce::String readout = actualGr < -0.05f
            ? juce::String(actualGr, 1) + " dB"
            : "0.0 dB";
        g.setColour(juce::Colour(0xff251f17));
        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        g.drawText(readout, bounds.removeFromBottom(18.0f), juce::Justification::centred);
    }

private:
    void timerCallback() override
    {
        const float target = getGainReduction();
        smoothedGr = 0.75f * smoothedGr + 0.25f * target;
        repaint();
    }

    std::function<float()> getGainReduction;
    float smoothedGr = 0.0f;
};