#include "PluginProcessor.h"
#include "PluginEditor.h"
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
    check(processor.getParameters().size() == 27, "27 host-visible parameters are registered");
    check(processor.getNumPrograms() == 12, "12 host program slots are registered");
    processor.setCurrentProgram(1);
    check(processor.getProgramName(1).startsWith("Trap") && std::abs(parameterValue(processor, "saturation") - 18.0f) < 0.11f,
          "genre program loads real DSP values and has a readable Portuguese name");
    processor.setCurrentProgram(0);
    constexpr int blockSize = 512;
    processor.prepareToPlay(48000.0, blockSize);
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> stereo(2, blockSize);
    stereo.clear();
    for (int channel = 0; channel < 2; ++channel) for (int i = 0; i < blockSize; ++i) stereo.setSample(channel, i, 0.1f);
    processor.processBlock(stereo, midi);
    check(std::abs(stereo.getSample(0, blockSize - 1) - 0.1f) < 0.002f, "default stereo signal passes through the EQ unity settings");
    check(std::abs(stereo.getSample(1, blockSize - 1) - 0.1f) < 0.002f, "stereo channels are both processed");
    check(std::abs(processor.getInputPeak() - 0.1f) < 0.002f && std::abs(processor.getOutputPeak() - 0.1f) < 0.002f,
          "input and output peak meters report the active audio level in linear gain");
    setParameter(processor, "outputGain", 6.0f);
    stereo.clear();
    for (int channel = 0; channel < 2; ++channel) for (int i = 0; i < blockSize; ++i) stereo.setSample(channel, i, 0.1f);
    processor.processBlock(stereo, midi);
    check(stereo.getSample(0, blockSize - 1) > 0.18f && stereo.getSample(0, blockSize - 1) < 0.22f, "output gain parameter changes processed audio");
    setParameter(processor, "outputGain", 0.0f);
    setParameter(processor, "inputGain", 6.0f);
    stereo.clear(); for (int channel = 0; channel < 2; ++channel) for (int i = 0; i < blockSize; ++i) stereo.setSample(channel, i, 0.25f);
    processor.processBlock(stereo, midi);
    check(std::abs(processor.getInputPeak() - 0.25f) < 0.002f && stereo.getSample(0, blockSize - 1) > 0.48f,
          "input meter is pre-gain while the input-gain control changes returned audio");
    setParameter(processor, "inputGain", 0.0f);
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
    setParameter(processor, "eqOn", 0.0f);
    setParameter(processor, "compressorOn", 0.0f);
    setParameter(processor, "gateOn", 0.0f);
    setParameter(processor, "reverbOn", 0.0f);
    setParameter(processor, "delayOn", 0.0f);
    setParameter(processor, "saturation", 0.0f);
    setParameter(processor, "deEssThreshold", -45.0f);
    setParameter(processor, "deEssAmount", 100.0f);
    setParameter(processor, "deEssFreq", 6000.0f);
    juce::AudioBuffer<float> sibilance(1, 1024);
    for (int i = 0; i < sibilance.getNumSamples(); ++i)
        sibilance.setSample(0, i, 0.5f * std::sin(2.0f * 3.14159265f * 8000.0f * static_cast<float>(i) / 48000.0f));
    setParameter(processor, "deEsserOn", 1.0f);
    processor.prepareToPlay(48000.0, 1024);
    processor.processBlock(sibilance, midi);
    double deEssRms = 0.0;
    for (int i = 128; i < sibilance.getNumSamples(); ++i) deEssRms += sibilance.getSample(0, i) * sibilance.getSample(0, i);
    deEssRms = std::sqrt(deEssRms / static_cast<double>(sibilance.getNumSamples() - 128));
    setParameter(processor, "deEsserOn", 0.0f);
    sibilance.clear();
    for (int i = 0; i < sibilance.getNumSamples(); ++i)
        sibilance.setSample(0, i, 0.5f * std::sin(2.0f * 3.14159265f * 8000.0f * static_cast<float>(i) / 48000.0f));
    processor.prepareToPlay(48000.0, 1024);
    processor.processBlock(sibilance, midi);
    double drySibilanceRms = 0.0;
    for (int i = 128; i < sibilance.getNumSamples(); ++i) drySibilanceRms += sibilance.getSample(0, i) * sibilance.getSample(0, i);
    drySibilanceRms = std::sqrt(drySibilanceRms / static_cast<double>(sibilance.getNumSamples() - 128));
    check(deEssRms < drySibilanceRms * 0.8, "De-Esser reduces an above-threshold high-frequency sibilant signal");
    setParameter(processor, "deEsserOn", 0.0f);
    setParameter(processor, "multibandThreshold", -30.0f);
    setParameter(processor, "multibandRatio", 8.0f);
    juce::AudioBuffer<float> multibandSignal(1, 2048);
    multibandSignal.clear(); for (int i = 0; i < multibandSignal.getNumSamples(); ++i) multibandSignal.setSample(0, i, 0.5f);
    processor.prepareToPlay(48000.0, 2048);
    processor.processBlock(multibandSignal, midi);
    const auto dryMultiband = std::abs(multibandSignal.getSample(0, multibandSignal.getNumSamples() - 1));
    setParameter(processor, "multibandOn", 1.0f);
    multibandSignal.clear(); for (int i = 0; i < multibandSignal.getNumSamples(); ++i) multibandSignal.setSample(0, i, 0.5f);
    processor.prepareToPlay(48000.0, 2048);
    processor.processBlock(multibandSignal, midi);
    const auto compressedMultiband = std::abs(multibandSignal.getSample(0, multibandSignal.getNumSamples() - 1));
    check(compressedMultiband < dryMultiband * 0.8f, "three-band compressor changes an over-threshold signal");
    setParameter(processor, "multibandOn", 0.0f);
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
    const auto userPresetFile = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("sonivex-smoke-user-preset.sonivex");
    check(processor.saveUserPreset(userPresetFile), "user preset writes a portable state file");
    setParameter(processor, "outputGain", -2.0f);
    const auto userPresetLoaded = processor.loadUserPreset(userPresetFile);
    check(userPresetLoaded && std::abs(parameterValue(processor, "outputGain") - 3.5f) < 0.11f,
          "user preset restores actual APVTS parameter values");
    userPresetFile.deleteFile();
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
        juce::ToggleButton* deEsserToggle = nullptr;
        juce::ComboBox* presetSelector = nullptr;
        juce::TextButton* presetLoad = nullptr;
        juce::TextButton* userPresetSave = nullptr;
        juce::TextButton* vocalFxNav = nullptr;
        juce::TextButton* presetsNav = nullptr;
        auto* editorView = dynamic_cast<SonivexAudioProcessorEditor*>(editor.get());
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
                if (toggle->getButtonText() == "Clip suave") clipperToggle = toggle;
                if (toggle->getButtonText() == "De-Esser") deEsserToggle = toggle;
            }
            if (auto* combo = dynamic_cast<juce::ComboBox*>(child)) presetSelector = combo;
            if (auto* button = dynamic_cast<juce::TextButton*>(child))
            {
                if (button->getButtonText() == "Carregar preset") presetLoad = button;
                if (button->getButtonText().startsWith("Salvar")) userPresetSave = button;
                if (button->getButtonText().contains("Vocal FX")) vocalFxNav = button;
                if (button->getButtonText().contains("Presets")) presetsNav = button;
            }
        }
        check(sliderCount == 19 && toggleCount == 8, "all 19 parameter sliders and eight switches are attached to the editor");
        check(presetSelector != nullptr && presetLoad != nullptr && userPresetSave != nullptr, "preset browser, load and user-save actions exist in the editor");
        if (editorView != nullptr && vocalFxNav != nullptr && deEsserToggle != nullptr)
        {
            editorView->selectPage(4);
            check(!deEsserToggle->getBounds().isEmpty(), "Vocal FX page exposes the attached De-Esser switch");
            deEsserToggle->setToggleState(true, juce::sendNotificationSync);
            check(parameterValue(processor, "deEsserOn") > 0.5f, "De-Esser UI switch updates its APVTS parameter");
            deEsserToggle->setToggleState(false, juce::sendNotificationSync);
        }
        else check(false, "Vocal FX page and De-Esser switch are discoverable");
        if (editorView != nullptr && presetsNav != nullptr && presetSelector != nullptr && presetLoad != nullptr)
        {
            editorView->selectPage(8);
            presetSelector->setSelectedId(2, juce::sendNotificationSync);
            editorView->applySelectedPreset();
            check(processor.getCurrentProgram() == 1 && std::abs(parameterValue(processor, "saturation") - 18.0f) < 0.11f,
                  "preset page loads the selected program into real processor parameters");
        }
        else check(false, "preset page navigation and load action are discoverable");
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
        for (const auto size : { juce::Point<int>(1160, 740), juce::Point<int>(1920, 1080) })
        {
            editor->setSize(size.x, size.y);
            const auto bounds = editor->getLocalBounds();
            int clippedChildren = 0;
            for (int i = 0; i < editor->getNumChildComponents(); ++i)
            {
                const auto childBounds = editor->getChildComponent(i)->getBounds();
                if (editor->getChildComponent(i)->isVisible() && !childBounds.isEmpty() && childBounds != childBounds.getIntersection(bounds))
                    ++clippedChildren;
            }
            check(clippedChildren == 0, size.x == 1160 ? "visible controls fit the minimum editor size" : "visible controls fit the maximum editor size");
        }
        check(editor->getWidth() == 1920 && editor->getHeight() == 1080, "editor resizes to its declared maximum dimensions");
    }
    processor.releaseResources();
    restored.releaseResources();
    std::cout << "Failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
