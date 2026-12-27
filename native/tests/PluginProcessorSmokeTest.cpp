#include "PluginProcessor.h"
#include <cmath>
#include <iostream>
#include <memory>

namespace
{
int failures = 0;
void check(bool condition, const char* name)
{
    if (condition) std::cout << "PASS " << name << '\n';
    else { std::cerr << "FAIL " << name << '\n'; ++failures; }
}
void setParameter(SonivexAudioProcessor& processor, const char* id, float value)
{
    auto* parameter = processor.state.getParameter(id);
    if (parameter == nullptr) return;
    const auto range = parameter->getNormalisableRange();
    parameter->setValueNotifyingHost(range.convertTo0to1(range.snapToLegalValue(value)));
}
float parameterValue(SonivexAudioProcessor& processor, const char* id)
{
    const auto* parameter = processor.state.getRawParameterValue(id);
    return parameter != nullptr ? parameter->load(std::memory_order_relaxed) : 0.0f;
}
bool isFinite(const juce::AudioBuffer<float>& buffer)
{
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
            if (!std::isfinite(buffer.getSample(channel, sample))) return false;
    return true;
}
}
int main()
{
    juce::ScopedJuceInitialiser_GUI guiInitialiser;
    SonivexAudioProcessor processor;
    check(processor.getParameters().size() == 20, "20 host-visible parameters are registered");
    check(processor.getNumPrograms() == 1, "host program interface remains valid");
    constexpr int blockSize = 512;
    processor.prepareToPlay(48000.0, blockSize);
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> stereo(2, blockSize);
    stereo.clear();
    for (int channel = 0; channel < 2; ++channel) for (int i = 0; i < blockSize; ++i) stereo.setSample(channel, i, 0.1f);
    processor.processBlock(stereo, midi);
    check(std::abs(stereo.getSample(0, blockSize - 1) - 0.1f) < 0.002f, "default stereo signal passes through the EQ unity settings");
    check(std::abs(stereo.getSample(1, blockSize - 1) - 0.1f) < 0.002f, "stereo channels are both processed");
    setParameter(processor, "outputGain", 6.0f);
    stereo.clear();
    for (int channel = 0; channel < 2; ++channel) for (int i = 0; i < blockSize; ++i) stereo.setSample(channel, i, 0.1f);
    processor.processBlock(stereo, midi);
    check(stereo.getSample(0, blockSize - 1) > 0.18f && stereo.getSample(0, blockSize - 1) < 0.22f, "output gain parameter changes processed audio");
    setParameter(processor, "outputGain", 0.0f);
    setParameter(processor, "delayOn", 1.0f);
    setParameter(processor, "delayMix", 50.0f);
    stereo.clear();
    for (int channel = 0; channel < 2; ++channel) for (int i = 0; i < blockSize; ++i) stereo.setSample(channel, i, 0.1f);
    processor.processBlock(stereo, midi);
    check(std::abs(stereo.getSample(0, blockSize - 1) - 0.05f) < 0.002f, "delay mix control changes dry/wet output");
    setParameter(processor, "delayOn", 0.0f);
    setParameter(processor, "gateOn", 1.0f);
    setParameter(processor, "gateThreshold", -30.0f);
    stereo.clear();
    for (int channel = 0; channel < 2; ++channel) for (int i = 0; i < blockSize; ++i) stereo.setSample(channel, i, 0.001f);
    processor.processBlock(stereo, midi);
    check(std::abs(stereo.getSample(0, blockSize - 1)) < 0.0005f, "noise gate attenuates a signal below its threshold");
    setParameter(processor, "gateOn", 0.0f);
    setParameter(processor, "lowGain", 12.0f);
    stereo.clear();
    for (int channel = 0; channel < 2; ++channel) for (int i = 0; i < blockSize; ++i) stereo.setSample(channel, i, 0.1f);
    processor.processBlock(stereo, midi);
    check(stereo.getSample(0, blockSize - 1) > 0.35f, "low-band EQ parameter changes the low-frequency/DC signal");
    setParameter(processor, "lowGain", 0.0f);
    setParameter(processor, "saturation", 20.0f);
    stereo.clear();
    for (int channel = 0; channel < 2; ++channel) for (int i = 0; i < blockSize; ++i) stereo.setSample(channel, i, 0.1f);
    processor.processBlock(stereo, midi);
    check(stereo.getSample(0, blockSize - 1) > 0.2f, "saturation drive parameter changes the transfer curve");
    setParameter(processor, "saturation", 0.0f);
    setParameter(processor, "compressorOn", 1.0f);
    setParameter(processor, "compThreshold", -18.0f);
    setParameter(processor, "compRatio", 4.0f);
    stereo.clear();
    for (int channel = 0; channel < 2; ++channel) for (int i = 0; i < blockSize; ++i) stereo.setSample(channel, i, 0.8f);
    processor.processBlock(stereo, midi);
    check(stereo.getSample(0, blockSize - 1) < 0.8f, "compressor threshold/ratio reduce an over-threshold signal");
    setParameter(processor, "compressorOn", 0.0f);
    setParameter(processor, "clipperOn", 1.0f);
    stereo.clear();
    for (int channel = 0; channel < 2; ++channel) for (int i = 0; i < blockSize; ++i) stereo.setSample(channel, i, 2.0f);
    processor.processBlock(stereo, midi);
    check(std::abs(stereo.getSample(0, blockSize - 1)) < 1.0f, "soft clipper limits an over-range signal");
    setParameter(processor, "clipperOn", 0.0f);
    setParameter(processor, "reverbOn", 1.0f);
    setParameter(processor, "reverbMix", 65.0f);
    setParameter(processor, "delayOn", 1.0f);
    for (int block = 0; block < 8; ++block)
    {
        stereo.clear();
        stereo.setSample(0, 0, block == 0 ? 1.0f : 0.0f);
        stereo.setSample(1, 0, block == 0 ? 1.0f : 0.0f);
        processor.processBlock(stereo, midi);
        check(isFinite(stereo), "reverb/delay stereo processing stays finite");
    }
    juce::AudioBuffer<float> mono(1, blockSize);
    mono.clear(); mono.setSample(0, 0, 0.25f);
    processor.processBlock(mono, midi);
    check(isFinite(mono), "mono processing stays finite");
    check(processor.getInputPeak() > 0.0f && processor.getOutputPeak() >= 0.0f, "real input/output peak meters update");
    setParameter(processor, "outputGain", 3.5f);
    juce::MemoryBlock saved;
    processor.getStateInformation(saved);
    SonivexAudioProcessor restored;
    restored.setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
    check(std::abs(parameterValue(restored, "outputGain") - 3.5f) < 0.11f, "APVTS state saves and restores parameter values");
    check(saved.getSize() > 0, "serialized plugin state is non-empty");
    for (const auto sampleRate : { 44100.0, 48000.0, 88200.0, 96000.0 })
    {
        processor.prepareToPlay(sampleRate, 1024);
        for (const auto samples : { 1, 32, 128, 1024 })
        {
            juce::AudioBuffer<float> variableBlock(2, samples);
            for (int channel = 0; channel < 2; ++channel)
                for (int i = 0; i < samples; ++i) variableBlock.setSample(channel, i, 0.2f * std::sin(0.031f * static_cast<float>(i)));
            processor.processBlock(variableBlock, midi);
            check(isFinite(variableBlock), "variable block/sample-rate processing stays finite");
        }
    }
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
    check(editor != nullptr && editor->getWidth() == 1420 && editor->getHeight() == 820, "native JUCE editor opens at its designed size");
    if (editor != nullptr)
    {
        int sliderCount = 0, toggleCount = 0;
        juce::Slider* outputGainSlider = nullptr;
        juce::ToggleButton* clipperToggle = nullptr;
        for (int i = 0; i < editor->getNumChildComponents(); ++i)
        {
            auto* child = editor->getChildComponent(i);
            if (auto* slider = dynamic_cast<juce::Slider*>(child))
            {
                ++sliderCount;
                if (slider->getMinimum() <= -17.9 && slider->getMaximum() >= 11.9 && slider->getMaximum() <= 12.1) outputGainSlider = slider;
            }
            if (auto* toggle = dynamic_cast<juce::ToggleButton*>(child))
            {
                ++toggleCount;
                if (toggle->getButtonText() == "Soft clip") clipperToggle = toggle;
            }
        }
        check(sliderCount == 14 && toggleCount == 6, "all 14 parameter sliders and six switches are attached to the editor");
        if (outputGainSlider != nullptr)
        {
            outputGainSlider->setValue(3.0, juce::sendNotificationSync);
            check(std::abs(parameterValue(processor, "outputGain") - 3.0f) < 0.11f, "editor output-gain slider updates its APVTS host parameter");
        }
        else check(false, "output-gain slider is discoverable by its real parameter range");
        if (clipperToggle != nullptr)
        {
            clipperToggle->setToggleState(true, juce::sendNotificationSync);
            check(clipperToggle->getToggleState() && parameterValue(processor, "clipperOn") > 0.5f, "editor soft-clip toggle updates its APVTS host parameter");
        }
        else check(false, "soft-clip toggle is present");
        juce::Image frame(juce::Image::RGB, editor->getWidth(), editor->getHeight(), true);
        juce::Graphics graphics(frame);
        editor->paintEntireComponent(graphics, true);
        int brightMascotPixels = 0;
        for (int y = 202; y < 317; ++y)
            for (int x = 1025; x < 1128; ++x)
                if (frame.getPixelAt(x, y).getBrightness() > 0.38f) ++brightMascotPixels;
        check(brightMascotPixels > 100, "embedded reference robot crop renders in the editor canvas");
        editor->setSize(1160, 740);
        check(editor->getWidth() == 1160 && editor->getHeight() == 740, "editor resizes to its declared minimum dimensions");
        editor->setSize(1920, 1080);
        check(editor->getWidth() == 1920 && editor->getHeight() == 1080, "editor resizes to its declared maximum dimensions");
    }
    processor.releaseResources();
    restored.releaseResources();
    std::cout << "Failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
