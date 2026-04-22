#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "TS808.h"

#if (MSVC)
#include "ipps.h"
#endif

struct ChainSettings
{
    bool enabled{ true };
    float inputGain{ 1.0f };
    float drive{ 0.0001f };
    float tone{ 0.5f };
    float level{ 0.9999f };
};

ChainSettings getChainSettings(juce::AudioProcessorValueTreeState& apvts);

class PipeCleanerAudioProcessor : public juce::AudioProcessor
{
public:
    PipeCleanerAudioProcessor();
    ~PipeCleanerAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioProcessorValueTreeState apvts
    {
        *this, nullptr, "Parameters", createParameterLayout()
    };

private:
    using Gain = juce::dsp::Gain<float>;
    using TS808 = TS808<float>;
    using Chain = juce::dsp::ProcessorChain<Gain, TS808>;
    Chain chain;

    enum ChainPositions
    {
        POS_InLevel,
        POS_TS808,
    };

    void processAudio();
private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PipeCleanerAudioProcessor)
};
