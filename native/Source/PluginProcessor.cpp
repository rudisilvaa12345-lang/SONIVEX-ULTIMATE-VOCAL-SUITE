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
struct Preset
{
    const char* name;
    float low, mid, high, gateThreshold, compThreshold, compRatio, saturation;
    float reverbMix, reverbRoom, delayMix, delayMs, delayFeedback;
    float deEssThreshold, deEssAmount, deEssFreq, multibandThreshold, multibandRatio;
    bool gateOn, compressorOn, clipperOn, reverbOn, delayOn, deEsserOn, multibandOn;
};
Preset makePreset(const char* name, float low=0, float mid=0, float high=0, float gate=-60,
                  float compThreshold=-18, float compRatio=3, float drive=0, float reverb=0,
                  float room=40, float delay=0, float delayMs=240, float feedback=25,
                  float deEssThreshold=-24, float deEssAmount=50, float deEssFreq=6800,
                  float mbThreshold=-18, float mbRatio=2, bool gateOn=false,
                  bool compressorOn=false, bool clipperOn=false, bool reverbOn=false,
                  bool delayOn=false, bool deEsserOn=false, bool multibandOn=false)
{
    return { name, low, mid, high, gate, compThreshold, compRatio, drive, reverb, room,
             delay, delayMs, feedback, deEssThreshold, deEssAmount, deEssFreq,
             mbThreshold, mbRatio, gateOn, compressorOn, clipperOn, reverbOn,
             delayOn, deEsserOn, multibandOn };
}
const std::array<Preset, 12> presets {{
    makePreset("Vocal Limpa", 0, 0, 0, -60, -18, 2.5f, 0, 0, 40, 0, 240, 25, -24, 45, 6800, -18, 2),
    makePreset("Trap Melódico", 2, -1, 1, -55, -20, 4, 18, 18, 32, 12, 320, 22, -32, 60, 7200, -20, 3.5f, true, true, false, true, true, true, true),
    makePreset("Rap Direto", 1, -1, 1, -52, -20, 4, 12, 8, 25, 8, 280, 18, -30, 55, 6800, -21, 3, true, true, false, true, true, true, true),
    makePreset("Funk Presença", 1, 0, 2, -50, -18, 3, 15, 10, 30, 18, 180, 20, -30, 45, 6500, -17, 3, true, true, false, true, true, true, true),
    makePreset("Pop Brilhante", -1, 0, 2, -58, -22, 3, 5, 20, 45, 10, 420, 22, -28, 50, 7000, -20, 2, true, true, false, true, true, true, false),
    makePreset("R&B Suave", 0, -1, 2, -60, -21, 3.5f, 8, 32, 50, 12, 450, 28, -30, 50, 7500, -19, 2.5f, false, true, false, true, true, true, true),
    makePreset("Hip-Hop Clássico", 2, -1, 0, -54, -20, 4.5f, 15, 12, 30, 12, 300, 25, -30, 55, 6800, -20, 3.5f, true, true, false, true, true, true, true),
    makePreset("Sertanejo Claro", 0, 1, 2, -54, -19, 2.8f, 4, 16, 42, 18, 360, 20, -28, 45, 6500, -20, 2, true, true, false, true, true, true, false),
    makePreset("Gospel Aberto", -1, 1, 2, -62, -22, 2.5f, 0, 20, 58, 12, 500, 18, -28, 45, 7000, -20, 2, false, true, false, true, true, true, false),
    makePreset("Rock Vocal", -1, 0, 2, -48, -18, 3.5f, 10, 8, 25, 4, 220, 15, -25, 60, 6000, -16, 3, true, true, true, false, true, true, true),
    makePreset("Reggaeton", 1, 0, 2, -53, -20, 3.5f, 8, 18, 40, 20, 310, 24, -29, 55, 7200, -19, 3, true, true, false, true, true, true, true),
    makePreset("Afrobeat", 1, 0, 1, -55, -19, 3, 6, 24, 48, 16, 380, 20, -30, 55, 7400, -20, 2.5f, true, true, false, true, true, true, false)
}};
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
    addFloat("deEssFreq", "De-Esser frequency", 2500.0f, 12000.0f, 6800.0f, 10.0f);
    addFloat("deEssThreshold", "De-Esser threshold", -60.0f, 0.0f, -24.0f, 0.1f);
    addFloat("deEssAmount", "De-Esser amount", 0.0f, 100.0f, 50.0f, 0.1f);
    addFloat("multibandThreshold", "Multiband threshold", -36.0f, 0.0f, -18.0f, 0.1f);
    addFloat("multibandRatio", "Multiband ratio", 1.0f, 10.0f, 2.0f, 0.1f);
    addBool("eqOn", "EQ", true);
    addBool("gateOn", "Noise gate", false);
    addBool("compressorOn", "Compressor", false);
    addBool("reverbOn", "Reverb", false);
    addBool("delayOn", "Delay", false);
    addBool("clipperOn", "Soft clipper", false);
    addBool("deEsserOn", "De-Esser", false);
    addBool("multibandOn", "Multiband compressor", false);
    return layout;
}

const juce::String SonivexAudioProcessor::getName() const { return "SONIVEX"; }
bool SonivexAudioProcessor::acceptsMidi() const { return false; }
bool SonivexAudioProcessor::producesMidi() const { return false; }
bool SonivexAudioProcessor::isMidiEffect() const { return false; }
double SonivexAudioProcessor::getTailLengthSeconds() const { return 2.5; }
int SonivexAudioProcessor::getNumPrograms() { return static_cast<int>(presets.size()); }
int SonivexAudioProcessor::getCurrentProgram() { return currentProgram.load(std::memory_order_relaxed); }
juce::String SonivexAudioProcessor::getBuiltinPresetName(int index)
{
    return presets[static_cast<std::size_t>(juce::jlimit(0, static_cast<int>(presets.size()) - 1, index))].name;
}
void SonivexAudioProcessor::setCurrentProgram(int index)
{
    const auto safeIndex = juce::jlimit(0, static_cast<int>(presets.size()) - 1, index);
    const auto& preset = presets[static_cast<std::size_t>(safeIndex)];
    const auto setFloat = [this](const char* id, float value)
    {
        if (auto* parameter = state.getParameter(id))
        {
            const auto range = parameter->getNormalisableRange();
            parameter->setValueNotifyingHost(range.convertTo0to1(range.snapToLegalValue(value)));
        }
    };
    const auto setBool = [&setFloat](const char* id, bool value) { setFloat(id, value ? 1.0f : 0.0f); };
    setFloat("inputGain", 0); setFloat("outputGain", 0);
    setFloat("lowGain", preset.low); setFloat("midGain", preset.mid); setFloat("highGain", preset.high);
    setFloat("gateThreshold", preset.gateThreshold); setFloat("compThreshold", preset.compThreshold); setFloat("compRatio", preset.compRatio);
    setFloat("saturation", preset.saturation); setFloat("reverbMix", preset.reverbMix); setFloat("reverbRoom", preset.reverbRoom);
    setFloat("delayMix", preset.delayMix); setFloat("delayMs", preset.delayMs); setFloat("delayFeedback", preset.delayFeedback);
    setFloat("deEssThreshold", preset.deEssThreshold); setFloat("deEssAmount", preset.deEssAmount); setFloat("deEssFreq", preset.deEssFreq);
    setFloat("multibandThreshold", preset.multibandThreshold); setFloat("multibandRatio", preset.multibandRatio);
    setBool("eqOn", true); setBool("gateOn", preset.gateOn); setBool("compressorOn", preset.compressorOn);
    setBool("clipperOn", preset.clipperOn); setBool("reverbOn", preset.reverbOn); setBool("delayOn", preset.delayOn);
    setBool("deEsserOn", preset.deEsserOn); setBool("multibandOn", preset.multibandOn);
    currentProgram.store(safeIndex, std::memory_order_relaxed);
}
const juce::String SonivexAudioProcessor::getProgramName(int index) { return getBuiltinPresetName(index); }
void SonivexAudioProcessor::changeProgramName(int index, const juce::String& name) { juce::ignoreUnused(index, name); }
juce::File SonivexAudioProcessor::getUserPresetFile()
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("SONIVEX").getChildFile("Presets").getChildFile("Minha configuracao.sonivex");
}
bool SonivexAudioProcessor::saveUserPreset(const juce::File& destination)
{
    if (!destination.getParentDirectory().createDirectory().wasOk() && !destination.getParentDirectory().isDirectory())
        return false;
    auto snapshot = state.copyState();
    snapshot.setProperty("sonivexProgram", getCurrentProgram(), nullptr);
    if (const auto xml = snapshot.createXml())
        return xml->writeTo(destination);
    return false;
}
bool SonivexAudioProcessor::loadUserPreset(const juce::File& source)
{
    const auto xml = juce::XmlDocument::parse(source);
    if (xml == nullptr || !xml->hasTagName(state.state.getType()))
        return false;
    const auto restored = juce::ValueTree::fromXml(*xml);
    currentProgram.store(juce::jlimit(0, getNumPrograms() - 1, static_cast<int>(restored.getProperty("sonivexProgram", 0))), std::memory_order_relaxed);
    state.replaceState(restored);
    return true;
}

void SonivexAudioProcessor::prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock)
{
    juce::ignoreUnused(maximumExpectedSamplesPerBlock);
    currentSampleRate = juce::jmax(8000.0, sampleRate);
    displaySampleRate.store(currentSampleRate, std::memory_order_relaxed);
    const auto delayCapacity = static_cast<std::size_t>(std::ceil(currentSampleRate * 2.1));
    for (auto& channel : delayBuffers)
        channel.assign(delayCapacity, 0.0f);
    delayWriteIndex = 0;
    gateEnvelope.fill(0.0f);
    gateGain.fill(1.0f);
    compressorEnvelope.fill(0.0f);
    lowState.fill(0.0f);
    upperState.fill(0.0f);
    deEssLowState.fill(0.0f);
    deEssEnvelope.fill(0.0f);
    for (auto& channel : multibandEnvelope) channel.fill(0.0f);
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
    const auto deEsserEnabled = load(state, "deEsserOn") > 0.5f;
    const auto deEssThreshold = dbToGain(load(state, "deEssThreshold"));
    const auto deEssAmount = juce::jlimit(0.0f, 1.0f, load(state, "deEssAmount") * 0.01f);
    const auto deEssAlpha = 1.0f - std::exp(-2.0f * pi * juce::jlimit(2500.0f, 12000.0f, load(state, "deEssFreq")) / static_cast<float>(currentSampleRate));
    const auto multibandEnabled = load(state, "multibandOn") > 0.5f;
    const auto multibandThreshold = dbToGain(load(state, "multibandThreshold"));
    const auto multibandRatio = juce::jmax(1.0f, load(state, "multibandRatio"));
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
            const auto inputSample = audio.getSample(channel, i);
            blockInputPeak = juce::jmax(blockInputPeak, std::abs(inputSample));
            auto x = inputSample * inputGain;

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

            if (eqEnabled || multibandEnabled)
            {
                auto& low = lowState[static_cast<std::size_t>(channel)];
                auto& upper = upperState[static_cast<std::size_t>(channel)];
                low += lowAlpha * (x - low);
                upper += upperAlpha * (x - upper);
                std::array<float, 3> bands{ low, upper - low, x - upper };
                if (multibandEnabled)
                {
                    auto& envelopes = multibandEnvelope[static_cast<std::size_t>(channel)];
                    for (std::size_t band = 0; band < bands.size(); ++band)
                    {
                        const auto magnitude = std::abs(bands[band]);
                        const auto coefficient = magnitude > envelopes[band] ? compAttack : compRelease;
                        envelopes[band] = coefficient * envelopes[band] + (1.0f - coefficient) * magnitude;
                        if (envelopes[band] > multibandThreshold)
                        {
                            const auto over = envelopes[band] / multibandThreshold;
                            bands[band] *= std::pow(over, (1.0f / multibandRatio) - 1.0f);
                        }
                    }
                }
                if (eqEnabled)
                {
                    bands[0] *= lowGain;
                    bands[1] *= midGain;
                    bands[2] *= highGain;
                }
                x = bands[0] + bands[1] + bands[2];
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

            if (deEsserEnabled && deEssAmount > 0.0f)
            {
                auto& low = deEssLowState[static_cast<std::size_t>(channel)];
                auto& envelope = deEssEnvelope[static_cast<std::size_t>(channel)];
                low += deEssAlpha * (x - low);
                const auto sibilant = x - low;
                const auto magnitude = std::abs(sibilant);
                const auto coefficient = magnitude > envelope ? std::exp(-1.0f / static_cast<float>(currentSampleRate * 0.0015))
                                                               : std::exp(-1.0f / static_cast<float>(currentSampleRate * 0.080));
                envelope = coefficient * envelope + (1.0f - coefficient) * magnitude;
                const auto detectorRatio = juce::jmax(envelope / deEssThreshold, 1.0e-6f);
                const auto deEssGain = juce::jlimit(dbToGain(-18.0f), 1.0f, std::pow(detectorRatio, -deEssAmount));
                x -= sibilant * (1.0f - deEssGain);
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

    const auto meterRelease = std::exp(-static_cast<float>(samples) / static_cast<float>(currentSampleRate * 0.25));
    inputPeak.store(juce::jmax(blockInputPeak, inputPeak.load(std::memory_order_relaxed) * meterRelease), std::memory_order_relaxed);
    outputPeak.store(juce::jmax(blockOutputPeak, outputPeak.load(std::memory_order_relaxed) * meterRelease), std::memory_order_relaxed);
}

bool SonivexAudioProcessor::hasEditor() const { return true; }
juce::AudioProcessorEditor* SonivexAudioProcessor::createEditor() { return new SonivexAudioProcessorEditor(*this); }

void SonivexAudioProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    auto snapshot = state.copyState();
    snapshot.setProperty("sonivexProgram", getCurrentProgram(), nullptr);
    if (const auto xml = snapshot.createXml())
        copyXmlToBinary(*xml, destination);
}

void SonivexAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (const auto xml = getXmlFromBinary(data, sizeInBytes); xml != nullptr && xml->hasTagName(state.state.getType()))
    {
        const auto restored = juce::ValueTree::fromXml(*xml);
        currentProgram.store(juce::jlimit(0, getNumPrograms() - 1, static_cast<int>(restored.getProperty("sonivexProgram", 0))), std::memory_order_relaxed);
        state.replaceState(restored);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SonivexAudioProcessor();
}
