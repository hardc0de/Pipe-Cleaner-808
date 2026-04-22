#include "PluginProcessor.h"
#include "PluginEditor.h"


//==============================================================================
PipeCleanerAudioProcessor::PipeCleanerAudioProcessor()
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       )
{
}

PipeCleanerAudioProcessor::~PipeCleanerAudioProcessor()
{
}

//==============================================================================
const juce::String PipeCleanerAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool PipeCleanerAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool PipeCleanerAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool PipeCleanerAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double PipeCleanerAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int PipeCleanerAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int PipeCleanerAudioProcessor::getCurrentProgram()
{
    return 0;
}

void PipeCleanerAudioProcessor::setCurrentProgram (int index)
{
    juce::ignoreUnused (index);
}

const juce::String PipeCleanerAudioProcessor::getProgramName (int index)
{
    juce::ignoreUnused (index);
    return {};
}

void PipeCleanerAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
void PipeCleanerAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    // Use this method as the place to do any pre-playback
    // initialisation that you need..
    juce::ignoreUnused (sampleRate, samplesPerBlock);
}

void PipeCleanerAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

bool PipeCleanerAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}

void PipeCleanerAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                              juce::MidiBuffer& midiMessages)
{
    auto chainSettings = getChainSettings(apvts);

    if (!chainSettings.enabled)
    {
        return;
    }

    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    // In case we have more outputs than inputs, this code clears any output
    // channels that didn't contain input data, (because these aren't
    // guaranteed to be empty - they may contain garbage).
    // This is here to avoid people getting screaming feedback
    // when they first compile a plugin, but obviously you don't need to keep
    // this code if your algorithm always overwrites all the output channels.
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
    {
        buffer.clear(i, 0, buffer.getNumSamples());
    }

    juce::dsp::AudioBlock<float> audioBlock(buffer);

    auto block = audioBlock.getSingleChannelBlock(0);

    juce::dsp::ProcessContextReplacing<float> context(block);
    chain.process(context);
    processAudio();

    if (totalNumOutputChannels > 1)
    {
        for (size_t i = 1; i < totalNumOutputChannels; i++)
        {
            buffer.copyFrom(i, 0, buffer.getReadPointer(0), buffer.getNumSamples());
        }
    }
}

void PipeCleanerAudioProcessor::processAudio()
{
    auto chainSettings = getChainSettings(apvts);

    chain.setBypassed<ChainPositions::POS_TS808>(!chainSettings.enabled);
    chain.get<ChainPositions::POS_InLevel>().setGainLinear(chainSettings.inputGain);
    chain.get<ChainPositions::POS_TS808>().setDrive(chainSettings.drive);
    chain.get<ChainPositions::POS_TS808>().setLevel(chainSettings.level);
    chain.get<ChainPositions::POS_TS808>().setTone(chainSettings.tone);
}

//==============================================================================
bool PipeCleanerAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* PipeCleanerAudioProcessor::createEditor()
{
    //return new PluginEditor (*this);
    return new juce::GenericAudioProcessorEditor(*this);
}

//==============================================================================
void PipeCleanerAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::MemoryOutputStream mos(destData, true);
    apvts.state.writeToStream(mos);
}

void PipeCleanerAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto tree = juce::ValueTree::readFromData(data, sizeInBytes);

    if (tree.isValid())
    {
        apvts.replaceState(tree);
        processAudio();
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout PipeCleanerAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add(std::make_unique<juce::AudioParameterBool>("Enabled", "Enabled", true));

    layout.add(std::make_unique<juce::AudioParameterFloat>("InputGain",
        "Input Gain",
        juce::NormalisableRange<float>(1.0f, 5.0f, 0.01f, 1.0f),
        1.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>("Drive",
        "Drive",
        juce::NormalisableRange<float>(0.0001f, 0.9999f, 0.01f, 1.0f),
        0.0001f));

    layout.add(std::make_unique<juce::AudioParameterFloat>("Tone",
        "Tone",
        juce::NormalisableRange<float>(0.0001f, 0.9999f, 0.01f, 1.0f),
        0.5f));

    layout.add(std::make_unique<juce::AudioParameterFloat>("Level",
        "Level",
        juce::NormalisableRange<float>(0.0001f, 0.9999f, 0.01f, 1.0f),
        0.9999f));

    return layout;
}

ChainSettings getChainSettings(juce::AudioProcessorValueTreeState& apvts)
{
    ChainSettings settings;

    settings.inputGain = apvts.getRawParameterValue("InputGain")->load();
    settings.enabled = apvts.getRawParameterValue("Enabled")->load();
    settings.drive = apvts.getRawParameterValue("Drive")->load();
    settings.tone = apvts.getRawParameterValue("Tone")->load();
    settings.level = apvts.getRawParameterValue("Level")->load();

    return settings;
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PipeCleanerAudioProcessor();
}
