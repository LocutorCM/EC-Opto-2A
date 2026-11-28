#pragma once
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <cmath>
#include <algorithm>
#include <memory>

class OptoDSP
{
public:
    void prepare(const juce::dsp::ProcessSpec& spec)
    {
        fs = spec.sampleRate;
        oversampler = std::make_unique<juce::dsp::Oversampling<float>>(
            spec.numChannels, 1,
            juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);
        oversampler->initProcessing(spec.maximumBlockSize);

        attackCoeff      = std::exp(-1.0f / (0.010f * static_cast<float>(fs)));
        fastReleaseCoeff = std::exp(-1.0f / (0.060f * static_cast<float>(fs)));
        slowReleaseCoeff = std::exp(-1.0f / (1.200f * static_cast<float>(fs)));

        fastEnv = slowEnv = 0.0f;
        currentGrDb.store(0.0f);

        auto hfCoeffs = juce::dsp::IIR::Coefficients<float>::makeHighShelf(
            fs, 2000.0f, 0.707f, 1.4f);
        sidechainFilterL.coefficients = hfCoeffs;
        sidechainFilterR.coefficients = hfCoeffs;
        sidechainFilterL.reset();
        sidechainFilterR.reset();
    }

    void reset()
    {
        fastEnv = slowEnv = 0.0f;
        sidechainFilterL.reset();
        sidechainFilterR.reset();
        if (oversampler != nullptr)
            oversampler->reset();
        currentGrDb.store(0.0f);
    }

    void process(juce::AudioBuffer<float>& buffer, float peakReduction, float gainDb, bool isLimitMode)
    {
        if (oversampler == nullptr)
            return;

        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        if (numChannels == 0)
            return;

        const float thresholdDb = -0.45f * peakReduction;
        const float ratio = isLimitMode ? 12.0f : 3.2f;
        constexpr float kneeWidthDb = 6.0f;
        const float makeupLinear = juce::Decibels::decibelsToGain(gainDb);
        float maxGrInBlock = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            const float inL = buffer.getSample(0, i);
            const float inR = (numChannels > 1) ? buffer.getSample(1, i) : inL;
            const float scL = sidechainFilterL.processSample(inL);
            const float scR = (numChannels > 1) ? sidechainFilterR.processSample(inR) : scL;
            const float detectorIn = std::max(std::abs(scL), std::abs(scR));

            if (detectorIn > fastEnv)
                fastEnv = attackCoeff * fastEnv + (1.0f - attackCoeff) * detectorIn;
            else
                fastEnv = fastReleaseCoeff * fastEnv + (1.0f - fastReleaseCoeff) * detectorIn;

            if (detectorIn > slowEnv)
                slowEnv = attackCoeff * slowEnv + (1.0f - attackCoeff) * detectorIn;
            else
                slowEnv = slowReleaseCoeff * slowEnv + (1.0f - slowReleaseCoeff) * detectorIn;

            const float combinedEnv = 0.65f * fastEnv + 0.35f * slowEnv;
            const float envDb = juce::Decibels::gainToDecibels(combinedEnv + 1.0e-6f);
            const float overDb = envDb - thresholdDb;
            float grDb = 0.0f;

            if (overDb > -kneeWidthDb * 0.5f && overDb < kneeWidthDb * 0.5f)
            {
                const float x = overDb + kneeWidthDb * 0.5f;
                grDb = ((1.0f / ratio - 1.0f) * (x * x)) / (2.0f * kneeWidthDb);
            }
            else if (overDb >= kneeWidthDb * 0.5f)
            {
                grDb = (overDb - kneeWidthDb * 0.5f) * (1.0f / ratio - 1.0f);
                grDb += (kneeWidthDb * 0.25f) * (1.0f / ratio - 1.0f);
            }

            maxGrInBlock = std::min(maxGrInBlock, grDb);
            const float compGain = juce::Decibels::decibelsToGain(grDb) * makeupLinear;

            for (int ch = 0; ch < numChannels; ++ch)
                buffer.setSample(ch, i, buffer.getSample(ch, i) * compGain);
        }

        currentGrDb.store(maxGrInBlock);

        juce::dsp::AudioBlock<float> block(buffer);
        auto oversampledBlock = oversampler->processSamplesUp(block);
        for (size_t ch = 0; ch < oversampledBlock.getNumChannels(); ++ch)
        {
            float* data = oversampledBlock.getChannelPointer(ch);
            for (size_t i = 0; i < oversampledBlock.getNumSamples(); ++i)
                data[i] = tubeStage(data[i]);
        }
        oversampler->processSamplesDown(block);
    }

    float getGainReductionDb() const { return currentGrDb.load(); }

private:
    double fs = 44100.0;
    float attackCoeff = 0.0f, fastReleaseCoeff = 0.0f, slowReleaseCoeff = 0.0f;
    float fastEnv = 0.0f, slowEnv = 0.0f;
    std::atomic<float> currentGrDb { 0.0f };
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    juce::dsp::IIR::Filter<float> sidechainFilterL, sidechainFilterR;

    inline float tubeStage(float x) const
    {
        constexpr float bias = 0.04f;
        constexpr float drive = 1.25f;
        const float saturated = std::tanh((x + bias) * drive) - std::tanh(bias * drive);
        return saturated / std::tanh(drive);
    }
};
