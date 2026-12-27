#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <atomic>
#include <vector>

class SonivexAudioProcessor final : public juce::AudioProcessor
{
public:
    SonivexAudioProcessor();
    ~SonivexAudioProcessor() override = default;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;
    void prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) override;
    bool hasEditor() const override;
    juce::AudioProcessorEditor* createEditor() override;
    void getStateInformation(juce::MemoryBlock& destination) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState state;
    float getInputPeak() const noexcept { return inputPeak.load(std::memory_order_relaxed); }
    float getOutputPeak() const noexcept { return outputPeak.load(std::memory_order_relaxed); }
    double getCurrentSampleRateForDisplay() const noexcept { return displaySampleRate.load(std::memory_order_relaxed); }
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static juce::String getBuiltinPresetName(int index);
    static juce::File getUserPresetFile();
    bool saveUserPreset(const juce::File& destination);
    bool loadUserPreset(const juce::File& source);

private:
    juce::Reverb reverb;
    std::array<std::vector<float>, 2> delayBuffers;
    std::size_t delayWriteIndex = 0;
    std::array<float, 2> gateEnvelope{};
    std::array<float, 2> gateGain{ 1.0f, 1.0f };
    std::array<float, 2> compressorEnvelope{};
    std::array<float, 2> lowState{};
    std::array<float, 2> upperState{};
    std::array<float, 2> deEssLowState{};
    std::array<float, 2> deEssEnvelope{};
    std::array<std::array<float, 3>, 2> multibandEnvelope{};
    std::atomic<int> currentProgram{ 0 };
    std::atomic<float> inputPeak{ 0.0f };
    std::atomic<float> outputPeak{ 0.0f };
    double currentSampleRate = 44100.0;
    std::atomic<double> displaySampleRate{ 44100.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SonivexAudioProcessor)
};
