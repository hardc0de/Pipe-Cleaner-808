#pragma once

#include <juce_dsp/juce_dsp.h>

template <typename FloatType>
class TS808
{
public:
    TS808();
    ~TS808();

    void prepare(const juce::dsp::ProcessSpec& spec) noexcept;

    template <typename SampleType>
    SampleType JUCE_VECTOR_CALLTYPE processSample(SampleType s) noexcept;

    template <typename ProcessContext>
    void process(const ProcessContext& context) noexcept
    {
        auto&& inBlock = context.getInputBlock();
        auto&& outBlock = context.getOutputBlock();

        int numSamples = inBlock.getNumSamples();

        jassert(inBlock.getNumChannels() == outBlock.getNumChannels());
        jassert(inBlock.getNumSamples() == outBlock.getNumSamples());

        //jassert(level >= 0.0001f && level <= 0.9999f);
        //jassert(tone >= 0.0001f && tone <= 0.9999f);
        //jassert(drive >= 0.0001f && drive <= 0.9999f);

        if (context.isBypassed)
        {
            if (context.usesSeparateInputAndOutputBlocks())
                outBlock.copyFrom(inBlock);

            return;
        }

        for (int channel = 0; channel < channels; ++channel)
        {
            FloatType* src = (FloatType*)inBlock.getChannelPointer(channel);
            FloatType* dst = (FloatType*)outBlock.getChannelPointer(channel);

            for (size_t sampleIdx = 0; sampleIdx < numSamples; sampleIdx++)
            {
                float outSample = src[sampleIdx];

                outSample = processClippingSection(outSample);
                outSample = processToneSection(outSample);

                dst[sampleIdx] = outSample;
            }
        }
    }

    void setLevel(float newLevel);
    void setTone(float newtone);
    void setDrive(float newDrive);
    void setChannels(int newChannels);

private:
    FloatType sampleRate = 44100.0;
    FloatType Ts = 1.0 / sampleRate;
    int channels = 1;

    FloatType level = 0.9999;
    FloatType tone = 0.5;
    FloatType drive = 0.0001;

    // Tone section
    const FloatType C1 = .22e-6;
    FloatType R1 = Ts / (2.0 * C1);

    const FloatType C2 = .22e-6;
    FloatType R2 = Ts / (2.0 * C2);

    const FloatType C3 = .22e-6;
    FloatType R3 = Ts / (2.0 * C3);

    const FloatType C4 = 10e-6;
    FloatType R4 = Ts / (2.0 * C4);

    const FloatType R5 = 220.0;
    const FloatType R6 = 1000.0;
    const FloatType R7 = 1000.0;
    const FloatType R8 = 220.0;

    const FloatType R9 = 1000.0;

    // States
    FloatType tx1 = (FloatType)0.0;
    FloatType tx2 = (FloatType)0.0;
    FloatType tx3 = (FloatType)0.0;
    FloatType tx4 = (FloatType)0.0;

    // Clipping section

    const FloatType eta = 1.0;
    const FloatType Is = 10e-15;
    const FloatType Vt = 26.0 * 10e-3;

    const FloatType CC1 = 47.0e-9;
    FloatType CR1 = Ts / (2.0 * CC1);
    const FloatType CC2 = 51.0e-12;
    FloatType CR2 = Ts / (2.0 * CC2);

    FloatType cx1 = (FloatType)0.0;
    FloatType cx2 = (FloatType)0.0;
    FloatType thr = (FloatType)0.00000000001;
    FloatType Vd = (FloatType)0.0;

    FloatType processToneSection(FloatType inputSample);
    FloatType processClippingSection(FloatType inputSample);
};