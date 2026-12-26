#pragma once

#include "PluginProcessor.h"
#include <memory>
#include <vector>

class SonivexAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                           private juce::Timer
{
public:
    explicit SonivexAudioProcessorEditor(SonivexAudioProcessor& processor);
    ~SonivexAudioProcessorEditor() override = default;
    void paint(juce::Graphics& graphics) override;
    void resized() override;

private:
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    struct Control
    {
        juce::String id;
        juce::String label;
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<Attachment> attachment;
    };
    struct PendingChange { juce::String id; juce::String label; float before; float after; };

    SonivexAudioProcessor& processor;
    std::vector<std::unique_ptr<Control>> controls;
    std::array<std::unique_ptr<juce::ToggleButton>, 6> switches;
    std::array<std::unique_ptr<ButtonAttachment>, 6> switchAttachments;
    juce::TextEditor command;
    juce::TextEditor history;
    juce::Label previewLabel;
    juce::TextButton sendButton{ "Executar" };
    juce::TextButton applyButton{ "Aplicar prévia" };
    juce::TextButton undoButton{ "Desfazer" };
    juce::TextButton suggestReverb{ "Muito reverb" };
    juce::TextButton suggestDelay{ "Delay vocal" };
    juce::TextButton suggestGate{ "Ativar gate" };
    juce::TextButton suggestUnsupported{ "AutoTune pesado" };
    std::vector<PendingChange> pending;
    std::vector<PendingChange> lastApplied;
    juce::String status = "Operador local: os comandos alteram somente parâmetros implementados.";

    void addControl(const char* id, const char* label);
    void submitCommand();
    void setCommandText(const juce::String& text);
    float currentValue(const juce::String& id) const;
    void setValue(const juce::String& id, float value);
    void log(const juce::String& line);
    void timerCallback() override;
    void drawCard(juce::Graphics& g, juce::Rectangle<float> bounds, const juce::String& title) const;
    void drawMeter(juce::Graphics& g, juce::Rectangle<float> bounds, float level, const juce::String& label) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SonivexAudioProcessorEditor)
};
