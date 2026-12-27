#pragma once
#include "PluginProcessor.h"
#include <array>
#include <memory>
#include <vector>

class SonivexLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool, bool) override;
};

class SonivexAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SonivexAudioProcessorEditor(SonivexAudioProcessor&);
    ~SonivexAudioProcessorEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;
    void selectPage(int page);
    void applySelectedPreset();
private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    enum class OperatorState { idle, previewReady, applied, undone, rejected };
    struct Control { juce::String id, label; std::unique_ptr<juce::Slider> slider; std::unique_ptr<SliderAttachment> attachment; };
    struct PendingChange { juce::String id, label; float before, after; };
    struct Layout { juce::Rectangle<int> left, upper, lower, eq, dynamics, gain, effects, operatorPanel; };
    SonivexAudioProcessor& processor;
    std::vector<std::unique_ptr<Control>> controls;
    std::array<std::unique_ptr<juce::ToggleButton>, 8> switches;
    std::array<std::unique_ptr<ButtonAttachment>, 8> switchAttachments;
    std::array<std::unique_ptr<juce::TextButton>, 9> navigation;
    juce::Image robotMascot;
    juce::TextEditor command, history, operationResult;
    juce::Label moduleLabel, activityLabel, presetDescription;
    juce::ComboBox presetSelector;
    juce::TextButton loadPresetButton{ "Carregar preset" }, restorePresetButton{ "Restaurar configuração" }, saveUserPresetButton{ "Salvar minha configuração" };
    int displayedProgram = 0;
    juce::TextButton sendButton{ "Executar" }, applyButton{ "Aplicar prévia" }, undoButton{ "Desfazer" };
    juce::TextButton suggestReverb{ "Muito reverb" }, suggestDelay{ "Delay vocal 35%" }, suggestGate{ "Ativar gate" }, suggestUnsupported{ "AutoTune pesado" };
    std::vector<PendingChange> pending, lastApplied;
    juce::String status = "Pronto. O operador atua somente nos controles realmente disponíveis.";
    OperatorState operatorState = OperatorState::idle;
    int activePage = 2;
    void addControl(const char*, const char*);
    void updateNavigation();
    void submitCommand();
    void setCommandText(const juce::String&);
    float currentValue(const juce::String&) const;
    void setValue(const juce::String&, float);
    void log(const juce::String&);
    juce::String activeModuleName() const;
    Layout calculateLayout() const;
    void positionControl(std::size_t, juce::Rectangle<int>);
    void drawPanel(juce::Graphics&, juce::Rectangle<int>, const juce::String&, const juce::String& = {}) const;
    void drawHeader(juce::Graphics&);
    void drawNavigation(juce::Graphics&);
    void drawMixPage(juce::Graphics&, const Layout&);
    void drawSpatialPage(juce::Graphics&, const Layout&, bool);
    void drawVocalFxPage(juce::Graphics&, const Layout&);
    void drawPresetsPage(juce::Graphics&, const Layout&);
    void drawUnavailablePage(juce::Graphics&, const Layout&);
    void drawEqResponse(juce::Graphics&, juce::Rectangle<int>) const;
    void drawControlLabels(juce::Graphics&) const;
    void drawOperator(juce::Graphics&, juce::Rectangle<int>) const;
    void drawMeter(juce::Graphics&, juce::Rectangle<int>, float, const juce::String&) const;
    void timerCallback() override;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SonivexAudioProcessorEditor)
};
