#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
constexpr float pi = 3.14159265358979323846f;
float dbToGain(float db) { return std::pow(10.0f, db / 20.0f); }
float load(const juce::AudioProcessorValueTreeState& tree, const char* id)
{
    const auto* value = tree.getRawParameterValue(id);
    return value != nullptr ? value->load(std::memory_order_relaxed) : 0.0f;
}
}

SonivexAudioProcessor::SonivexAudioProcessor()
    : juce::AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      state(*this, nullptr, "SONIVEX_STATE", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout SonivexAudioProcessor::createParameterLayout()
{
    using Float = juce::AudioParameterFloat;
    using Bool = juce::AudioParameterBool;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    const auto addFloat = [&layout](const char* id, const char* name, float minimum, float maximum, float initial, float step)
    {
        layout.add(std::make_unique<Float>(juce::ParameterID{ id, 1 }, name,
            juce::NormalisableRange<float>(minimum, maximum, step), initial));
    };
    const auto addBool = [&layout](const char* id, const char* name, bool initial)
    {
        layout.add(std::make_unique<Bool>(juce::ParameterID{ id, 1 }, name, initial));
    };

    addFloat("inputGain", "Input", -18.0f, 18.0f, 0.0f, 0.1f);
    addFloat("outputGain", "Output", -18.0f, 12.0f, 0.0f, 0.1f);
    addFloat("lowGain", "Low", -12.0f, 12.0f, 0.0f, 0.1f);
    addFloat("midGain", "Mid", -12.0f, 12.0f, 0.0f, 0.1f);
    addFloat("highGain", "High", -12.0f, 12.0f, 0.0f, 0.1f);
    addFloat("gateThreshold", "Gate threshold", -80.0f, 0.0f, -60.0f, 0.1f);
    addFloat("compThreshold", "Compressor threshold", -36.0f, 0.0f, -18.0f, 0.1f);
    addFloat("compRatio", "Compressor ratio", 1.0f, 20.0f, 3.0f, 0.1f);
    addFloat("saturation", "Saturation", 0.0f, 100.0f, 0.0f, 0.1f);
    addFloat("reverbMix", "Reverb mix", 0.0f, 100.0f, 0.0f, 0.1f);
    addFloat("reverbRoom", "Reverb room", 0.0f, 100.0f, 40.0f, 0.1f);
    addFloat("delayMix", "Delay mix", 0.0f, 100.0f, 0.0f, 0.1f);
    addFloat("delayMs", "Delay time", 1.0f, 1000.0f, 240.0f, 1.0f);
    addFloat("delayFeedback", "Delay feedback", 0.0f, 90.0f, 25.0f, 0.1f);
    addBool("eqOn", "EQ", true);
    addBool("gateOn", "Noise gate", false);
    addBool("compressorOn", "Compressor", false);
    addBool("reverbOn", "Reverb", false);
    addBool("delayOn", "Delay", false);
    addBool("clipperOn", "Soft clipper", false);
    return layout;
}

const juce::String SonivexAudioProcessor::getName() const { return "SONIVEX"; }
bool SonivexAudioProcessor::acceptsMidi() const { return false; }
bool SonivexAudioProcessor::producesMidi() const { return false; }
bool SonivexAudioProcessor::isMidiEffect() const { return false; }
double SonivexAudioProcessor::getTailLengthSeconds() const { return 2.5; }
int SonivexAudioProcessor::getNumPrograms() { return 1; }
int SonivexAudioProcessor::getCurrentProgram() { return 0; }
void SonivexAudioProcessor::setCurrentProgram(int index) { juce::ignoreUnused(index); }
const juce::String SonivexAudioProcessor::getProgramName(int index) { juce::ignoreUnused(index); return {}; }
void SonivexAudioProcessor::changeProgramName(int index, const juce::String& name) { juce::ignoreUnused(index, name); }

void SonivexAudioProcessor::prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock)
{
    juce::ignoreUnused(maximumExpectedSamplesPerBlock);
    currentSampleRate = juce::jmax(8000.0, sampleRate);
    const auto delayCapacity = static_cast<std::size_t>(std::ceil(currentSampleRate * 2.1));
    for (auto& channel : delayBuffers)
        channel.assign(delayCapacity, 0.0f);
    delayWriteIndex = 0;
    gateEnvelope.fill(0.0f);
    gateGain.fill(1.0f);
    compressorEnvelope.fill(0.0f);
    lowState.fill(0.0f);
    upperState.fill(0.0f);
    inputPeak.store(0.0f, std::memory_order_relaxed);
    outputPeak.store(0.0f, std::memory_order_relaxed);
    reverb.setSampleRate(currentSampleRate);
    reverb.reset();
}

void SonivexAudioProcessor::releaseResources()
{
    for (auto& channel : delayBuffers)
        std::fill(channel.begin(), channel.end(), 0.0f);
    reverb.reset();
}

bool SonivexAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    return (input == juce::AudioChannelSet::mono() || input == juce::AudioChannelSet::stereo())
        && input == layouts.getMainOutputChannelSet();
}

void SonivexAudioProcessor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused(midi);
    const auto channels = juce::jmin(audio.getNumChannels(), 2);
    const auto samples = audio.getNumSamples();
    if (channels == 0 || samples == 0)
        return;

    const auto inputGain = dbToGain(load(state, "inputGain"));
    const auto outputGain = dbToGain(load(state, "outputGain"));
    const auto lowGain = dbToGain(load(state, "lowGain"));
    const auto midGain = dbToGain(load(state, "midGain"));
    const auto highGain = dbToGain(load(state, "highGain"));
    const auto gateEnabled = load(state, "gateOn") > 0.5f;
    const auto gateThreshold = dbToGain(load(state, "gateThreshold"));
    const auto compEnabled = load(state, "compressorOn") > 0.5f;
    const auto compThresholdDb = load(state, "compThreshold");
    const auto compThreshold = dbToGain(compThresholdDb);
    const auto compRatio = juce::jmax(1.0f, load(state, "compRatio"));
    const auto drive = 1.0f + load(state, "saturation") * 0.12f;
    const auto saturationNorm = std::tanh(drive);
    const auto eqEnabled = load(state, "eqOn") > 0.5f;
    const auto gateAttack = std::exp(-1.0f / static_cast<float>(currentSampleRate * 0.004));
    const auto gateRelease = std::exp(-1.0f / static_cast<float>(currentSampleRate * 0.070));
    const auto compAttack = std::exp(-1.0f / static_cast<float>(currentSampleRate * 0.010));
    const auto compRelease = std::exp(-1.0f / static_cast<float>(currentSampleRate * 0.110));
    const auto lowAlpha = 1.0f - std::exp(-2.0f * pi * 250.0f / static_cast<float>(currentSampleRate));
    const auto upperAlpha = 1.0f - std::exp(-2.0f * pi * 2800.0f / static_cast<float>(currentSampleRate));
    const auto delayOn = load(state, "delayOn") > 0.5f;
    const auto delayMix = juce::jlimit(0.0f, 1.0f, load(state, "delayMix") * 0.01f);
    const auto feedback = juce::jlimit(0.0f, 0.90f, load(state, "delayFeedback") * 0.01f);
    const auto requestedDelay = static_cast<std::size_t>(currentSampleRate * load(state, "delayMs") * 0.001f);
    const auto reverbOn = load(state, "reverbOn") > 0.5f;
    const auto clipperEnabled = load(state, "clipperOn") > 0.5f;
    const auto reverbMix = reverbOn ? juce::jlimit(0.0f, 1.0f, load(state, "reverbMix") * 0.01f) : 0.0f;
    const auto room = juce::jlimit(0.0f, 1.0f, load(state, "reverbRoom") * 0.01f);
    juce::Reverb::Parameters reverbParameters;
    reverbParameters.roomSize = room;
    reverbParameters.damping = 0.45f;
    reverbParameters.wetLevel = reverbMix;
    reverbParameters.dryLevel = 1.0f - reverbMix;
    reverbParameters.width = 1.0f;
    reverbParameters.freezeMode = 0.0f;
    reverb.setParameters(reverbParameters);

    float blockInputPeak = 0.0f;
    float blockOutputPeak = 0.0f;
    const auto delayCapacity = delayBuffers[0].size();
    const auto delaySamples = delayCapacity > 1 ? juce::jlimit<std::size_t>(1, delayCapacity - 1, requestedDelay) : 1;

    for (int i = 0; i < samples; ++i)
    {
        for (int channel = 0; channel < channels; ++channel)
        {
            auto x = audio.getSample(channel, i) * inputGain;
            blockInputPeak = juce::jmax(blockInputPeak, std::abs(x));

            if (gateEnabled)
            {
                const auto magnitude = std::abs(x);
                const auto envelopeCoefficient = magnitude > gateEnvelope[static_cast<std::size_t>(channel)] ? gateAttack : gateRelease;
                gateEnvelope[static_cast<std::size_t>(channel)] = envelopeCoefficient * gateEnvelope[static_cast<std::size_t>(channel)] + (1.0f - envelopeCoefficient) * magnitude;
                const auto target = gateEnvelope[static_cast<std::size_t>(channel)] < gateThreshold ? 0.035f : 1.0f;
                const auto gainCoefficient = target < gateGain[static_cast<std::size_t>(channel)] ? gateAttack : gateRelease;
                gateGain[static_cast<std::size_t>(channel)] = gainCoefficient * gateGain[static_cast<std::size_t>(channel)] + (1.0f - gainCoefficient) * target;
                x *= gateGain[static_cast<std::size_t>(channel)];
            }

            if (eqEnabled)
            {
                auto& low = lowState[static_cast<std::size_t>(channel)];
                auto& upper = upperState[static_cast<std::size_t>(channel)];
                low += lowAlpha * (x - low);
                upper += upperAlpha * (x - upper);
                const auto lowBand = low;
                const auto midBand = upper - low;
                const auto highBand = x - upper;
                x = lowBand * lowGain + midBand * midGain + highBand * highGain;
            }

            if (compEnabled)
            {
                const auto magnitude = std::abs(x);
                const auto coefficient = magnitude > compressorEnvelope[static_cast<std::size_t>(channel)] ? compAttack : compRelease;
                compressorEnvelope[static_cast<std::size_t>(channel)] = coefficient * compressorEnvelope[static_cast<std::size_t>(channel)] + (1.0f - coefficient) * magnitude;
                if (compressorEnvelope[static_cast<std::size_t>(channel)] > compThreshold)
                {
                    const auto over = compressorEnvelope[static_cast<std::size_t>(channel)] / compThreshold;
                    x *= std::pow(over, (1.0f / compRatio) - 1.0f);
                }
            }

            if (drive > 1.001f)
                x = std::tanh(x * drive) / saturationNorm;

            if (delayOn && delayCapacity > 1)
            {
                auto& ring = delayBuffers[static_cast<std::size_t>(channel)];
                const auto readIndex = (delayWriteIndex + delayCapacity - delaySamples) % delayCapacity;
                const auto delayed = ring[readIndex];
                ring[delayWriteIndex] = x + delayed * feedback;
                x = x * (1.0f - delayMix) + delayed * delayMix;
            }
            else if (delayCapacity > 1)
            {
                delayBuffers[static_cast<std::size_t>(channel)][delayWriteIndex] = x;
            }

            if (clipperEnabled)
                x = 0.98f * std::tanh(x / 0.98f);

            audio.setSample(channel, i, x);
        }
        if (delayCapacity > 1)
            delayWriteIndex = (delayWriteIndex + 1) % delayCapacity;
    }

    if (reverbOn && channels == 2)
        reverb.processStereo(audio.getWritePointer(0), audio.getWritePointer(1), samples);
    else if (reverbOn)
        reverb.processMono(audio.getWritePointer(0), samples);

    for (int channel = 0; channel < channels; ++channel)
    {
        auto* data = audio.getWritePointer(channel);
        for (int i = 0; i < samples; ++i)
        {
            data[i] *= outputGain;
            blockOutputPeak = juce::jmax(blockOutputPeak, std::abs(data[i]));
        }
    }

    inputPeak.store(juce::jmax(blockInputPeak, inputPeak.load(std::memory_order_relaxed) * 0.72f), std::memory_order_relaxed);
    outputPeak.store(juce::jmax(blockOutputPeak, outputPeak.load(std::memory_order_relaxed) * 0.72f), std::memory_order_relaxed);
}

bool SonivexAudioProcessor::hasEditor() const { return true; }
juce::AudioProcessorEditor* SonivexAudioProcessor::createEditor() { return new SonivexAudioProcessorEditor(*this); }

void SonivexAudioProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    if (const auto xml = state.copyState().createXml())
        copyXmlToBinary(*xml, destination);
}

void SonivexAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (const auto xml = getXmlFromBinary(data, sizeInBytes); xml != nullptr && xml->hasTagName(state.state.getType()))
        state.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SonivexAudioProcessor();
}
