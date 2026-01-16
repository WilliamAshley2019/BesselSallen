// PluginProcessor.cpp
#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
PluginProcessor::PluginProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true))
    , parameters(*this, nullptr, juce::Identifier("PARAMETERS"),
        {
            std::make_unique<juce::AudioParameterFloat>("cutoff",
                                                        "Cutoff",
                                                        0.0f,
                                                        100.0f,
                                                        100.0f),  // Default: fully open
            std::make_unique<juce::AudioParameterFloat>("resonance",
                                                        "Resonance",
                                                        0.0f,
                                                        100.0f,
                                                        0.0f),    // Default: no resonance
            std::make_unique<juce::AudioParameterFloat>("trim",
                                                        "Trim",
                                                        0.0f,
                                                        100.0f,
                                                        50.0f)     // Default: center (0dB)
        })
{
}

PluginProcessor::~PluginProcessor() = default;

//==============================================================================
void PluginProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    // Prepare the filter with sample rate and block size
    filterEngine.prepare(sampleRate, samplesPerBlock, getTotalNumOutputChannels());

    // Prepare smoothed value for trim
    trimSmoothed.reset(sampleRate, 0.001); // 1ms smoothing time
    trimSmoothed.setCurrentAndTargetValue(1.0f); // Start at unity gain
}

void PluginProcessor::releaseResources()
{
}

//==============================================================================
void PluginProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // Get parameter values
    const float cutoffValue = parameters.getRawParameterValue("cutoff")->load();
    const float resonanceValue = parameters.getRawParameterValue("resonance")->load();
    const float trimValue = parameters.getRawParameterValue("trim")->load();

    // Set filter parameters
    filterEngine.setCutoff(cutoffValue);
    filterEngine.setResonance(resonanceValue);

    // Process audio through filter first
    filterEngine.processBlock(buffer);

    // Apply post-filter trim gain
    // Convert trim percentage to dB: 0% = -6dB, 50% = 0dB, 100% = +6dB
    const float trimDB = (trimValue - 50.0f) * 0.12f;
    const float targetGain = juce::Decibels::decibelsToGain(trimDB);

    // Set smoothed target
    trimSmoothed.setTargetValue(targetGain);

    // Apply smoothed gain to buffer
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    if (trimSmoothed.isSmoothing())
    {
        // Apply per-sample smoothing
        for (int channel = 0; channel < numChannels; ++channel)
        {
            auto* channelData = buffer.getWritePointer(channel);

            for (int sample = 0; sample < numSamples; ++sample)
            {
                const float gain = trimSmoothed.getNextValue();
                channelData[sample] *= gain;
            }

            // Reset smoothing for next channel
            trimSmoothed.skip(numSamples);
        }
    }
    else
    {
        // Apply constant gain
        const float gain = trimSmoothed.getTargetValue();
        if (gain != 1.0f)
        {
            buffer.applyGain(gain);
        }
    }
}

//==============================================================================
juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor(*this);
}

bool PluginProcessor::hasEditor() const
{
    return true;
}

//==============================================================================
const juce::String PluginProcessor::getName() const
{
    return JucePlugin_Name;
}

bool PluginProcessor::acceptsMidi() const
{
    return false;
}

bool PluginProcessor::producesMidi() const
{
    return false;
}

bool PluginProcessor::isMidiEffect() const
{
    return false;
}

double PluginProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

//==============================================================================
int PluginProcessor::getNumPrograms() { return 1; }
int PluginProcessor::getCurrentProgram() { return 0; }
void PluginProcessor::setCurrentProgram(int) {}
const juce::String PluginProcessor::getProgramName(int) { return {}; }
void PluginProcessor::changeProgramName(int, const juce::String&) {}

//==============================================================================
void PluginProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    juce::MemoryOutputStream stream(destData, true);
    parameters.state.writeToStream(stream);
}

void PluginProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    auto tree = juce::ValueTree::readFromData(data, static_cast<size_t>(sizeInBytes));
    if (tree.isValid())
        parameters.replaceState(tree);
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}