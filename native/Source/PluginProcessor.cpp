#include "PluginProcessor.h"

SonivexAudioProcessor::SonivexAudioProcessor()
    : juce::AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
}

const juce::String SonivexAudioProcessor::getName() const { return "SONIVEX"; }
bool SonivexAudioProcessor::acceptsMidi() const { return true; }
bool SonivexAudioProcessor::producesMidi() const { return true; }
bool SonivexAudioProcessor::isMidiEffect() const { return false; }
double SonivexAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int SonivexAudioProcessor::getNumPrograms() { return 1; }
int SonivexAudioProcessor::getCurrentProgram() { return 0; }
void SonivexAudioProcessor::setCurrentProgram(int index) { juce::ignoreUnused(index); }
const juce::String SonivexAudioProcessor::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}
void SonivexAudioProcessor::changeProgramName(int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

void SonivexAudioProcessor::prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock)
{
    juce::ignoreUnused(sampleRate, maximumExpectedSamplesPerBlock);
}

void SonivexAudioProcessor::releaseResources() {}

bool SonivexAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();
    const auto isSupported = input == juce::AudioChannelSet::mono()
        || input == juce::AudioChannelSet::stereo();
    return isSupported && input == output;
}

void SonivexAudioProcessor::processBlock(juce::AudioBuffer<float>& audio,
                                         juce::MidiBuffer& midi)
{
    // Deliberately transparent foundation: no parameters, no fake controls, no DSP.
    // Keep this callback allocation-free and lock-free as real-time DSP is added.
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused(audio, midi);
}

bool SonivexAudioProcessor::hasEditor() const { return false; }
juce::AudioProcessorEditor* SonivexAudioProcessor::createEditor() { return nullptr; }

void SonivexAudioProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    destination.reset();
}

void SonivexAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    juce::ignoreUnused(data, sizeInBytes);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SonivexAudioProcessor();
}
