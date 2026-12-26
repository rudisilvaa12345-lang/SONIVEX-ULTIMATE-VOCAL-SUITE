#include "PluginEditor.h"
#include <cmath>

namespace
{
const juce::Colour black{ 0xff080605 };
const juce::Colour panel{ 0xff110c09 };
const juce::Colour orange{ 0xffff6b12 };
const juce::Colour gold{ 0xffffbd42 };
const juce::Colour pale{ 0xfff5e9dd };
const juce::Colour muted{ 0xffaa9382 };
}

SonivexAudioProcessorEditor::SonivexAudioProcessorEditor(SonivexAudioProcessor& p)
    : juce::AudioProcessorEditor(&p), processor(p)
{
    setSize(1200, 760);
    setResizable(true, true);
    addControl("lowGain", "Graves");
    addControl("midGain", "Médios");
    addControl("highGain", "Agudos");
    addControl("gateThreshold", "Gate dB");
    addControl("compThreshold", "Comp dB");
    addControl("compRatio", "Ratio");
    addControl("inputGain", "Entrada dB");
    addControl("saturation", "Saturação %");
    addControl("outputGain", "Saída dB");
    addControl("reverbMix", "Reverb %");
    addControl("delayMix", "Delay %");
    addControl("delayFeedback", "Feedback %");
    addControl("delayMs", "Tempo ms");

    const std::array<const char*, 6> switchIds{ "eqOn", "gateOn", "compressorOn", "clipperOn", "reverbOn", "delayOn" };
    const std::array<const char*, 6> switchLabels{ "EQ", "Gate", "Compressor", "Soft clip", "Reverb", "Delay" };
    for (std::size_t i = 0; i < switches.size(); ++i)
    {
        switches[i] = std::make_unique<juce::ToggleButton>(switchLabels[i]);
        switches[i]->setColour(juce::ToggleButton::textColourId, pale);
        switches[i]->setColour(juce::ToggleButton::tickColourId, orange);
        switchAttachments[i] = std::make_unique<ButtonAttachment>(processor.state, switchIds[i], *switches[i]);
        addAndMakeVisible(*switches[i]);
    }

    auto styleButton = [](juce::TextButton& button)
    {
        button.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff251208));
        button.setColour(juce::TextButton::buttonOnColourId, orange.darker(0.35f));
        button.setColour(juce::TextButton::textColourOffId, pale);
        button.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    };
    for (auto* button : { &sendButton, &applyButton, &undoButton, &suggestReverb, &suggestDelay, &suggestGate, &suggestUnsupported })
    {
        styleButton(*button);
        addAndMakeVisible(*button);
    }
    applyButton.setEnabled(false);
    undoButton.setEnabled(false);

    command.setMultiLine(false);
    command.setTextToShowWhenEmpty("Ex.: coloque o reverb em 65%", muted);
    command.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff090706));
    command.setColour(juce::TextEditor::textColourId, pale);
    command.setColour(juce::TextEditor::outlineColourId, orange.withAlpha(0.7f));
    command.onReturnKey = [this] { submitCommand(); };
    addAndMakeVisible(command);

    history.setMultiLine(true);
    history.setReadOnly(true);
    history.setScrollbarsShown(true);
    history.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff090706));
    history.setColour(juce::TextEditor::textColourId, pale);
    history.setColour(juce::TextEditor::outlineColourId, juce::Colour(0x44ff8a32));
    history.setText("SONIVEX • comandos aplicados aparecerão aqui.\nNão há IA remota nem ações ocultas.");
    addAndMakeVisible(history);

    previewLabel.setColour(juce::Label::textColourId, gold);
    previewLabel.setJustificationType(juce::Justification::centredLeft);
    previewLabel.setText(status, juce::dontSendNotification);
    addAndMakeVisible(previewLabel);

    sendButton.onClick = [this] { submitCommand(); };
    applyButton.onClick = [this]
    {
        if (pending.empty()) return;
        for (const auto& change : pending) setValue(change.id, change.after);
        lastApplied = pending;
        log("Aplicado: " + previewLabel.getText());
        status = "Parâmetros alterados no DSP. Use Desfazer para reverter.";
        pending.clear();
        applyButton.setEnabled(false);
        undoButton.setEnabled(true);
        previewLabel.setText(status, juce::dontSendNotification);
        repaint();
    };
    undoButton.onClick = [this]
    {
        if (lastApplied.empty()) return;
        for (const auto& change : lastApplied) setValue(change.id, change.before);
        log("Desfeito: parâmetros anteriores restaurados.");
        status = "Última alteração do operador foi revertida.";
        lastApplied.clear();
        undoButton.setEnabled(false);
        previewLabel.setText(status, juce::dontSendNotification);
        repaint();
    };
    suggestReverb.onClick = [this] { setCommandText("coloque muito reverb"); };
    suggestDelay.onClick = [this] { setCommandText("delay vocal em 35%"); };
    suggestGate.onClick = [this] { setCommandText("ative o gate em -55 dB"); };
    suggestUnsupported.onClick = [this] { setCommandText("quero AutoTune pesado"); };
    startTimerHz(15);
}

void SonivexAudioProcessorEditor::addControl(const char* id, const char* label)
{
    auto control = std::make_unique<Control>();
    control->id = id;
    control->label = label;
    control->slider = std::make_unique<juce::Slider>();
    control->slider->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    control->slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 74, 20);
    control->slider->setColour(juce::Slider::rotarySliderFillColourId, orange);
    control->slider->setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff56301a));
    control->slider->setColour(juce::Slider::thumbColourId, gold);
    control->slider->setColour(juce::Slider::textBoxTextColourId, pale);
    control->slider->setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff100b08));
    control->slider->setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0x55ff7a19));
    control->attachment = std::make_unique<Attachment>(processor.state, id, *control->slider);
    addAndMakeVisible(*control->slider);
    controls.push_back(std::move(control));
}

void SonivexAudioProcessorEditor::drawCard(juce::Graphics& g, juce::Rectangle<float> bounds, const juce::String& title) const
{
    g.setColour(panel);
    g.fillRoundedRectangle(bounds, 13.0f);
    g.setColour(orange.withAlpha(0.8f));
    g.drawRoundedRectangle(bounds, 13.0f, 1.2f);
    g.setColour(orange.withAlpha(0.12f));
    g.drawRoundedRectangle(bounds.expanded(2.0f), 15.0f, 3.0f);
    g.setColour(gold);
    g.setFont(juce::Font(17.0f, juce::Font::bold));
    g.drawText(title, bounds.removeFromTop(34.0f).reduced(12.0f, 2.0f), juce::Justification::centredLeft);
}

void SonivexAudioProcessorEditor::drawMeter(juce::Graphics& g, juce::Rectangle<float> bounds, float level, const juce::String& label) const
{
    g.setColour(muted);
    g.setFont(12.0f);
    g.drawText(label, bounds.removeFromTop(18.0f), juce::Justification::centredLeft);
    g.setColour(juce::Colour(0xff090807));
    g.fillRoundedRectangle(bounds, 4.0f);
    const auto amount = juce::jlimit(0.0f, 1.0f, level);
    auto fill = bounds.withWidth(bounds.getWidth() * amount);
    g.setGradientFill(juce::ColourGradient(gold, fill.getX(), fill.getY(), orange, fill.getRight(), fill.getY(), false));
    g.fillRoundedRectangle(fill, 4.0f);
    g.setColour(juce::Colour(0x55ffffff));
    for (int i = 1; i < 10; ++i)
    {
        const auto x = bounds.getX() + bounds.getWidth() * static_cast<float>(i) / 10.0f;
        g.drawVerticalLine(static_cast<int>(x), bounds.getY(), bounds.getBottom());
    }
}

void SonivexAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(black);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff211006), 0.0f, 0.0f, black, static_cast<float>(getWidth()), 90.0f, false));
    g.fillRect(0, 0, getWidth(), 80);
    g.setColour(orange.withAlpha(0.9f));
    g.drawLine(14.0f, 78.0f, static_cast<float>(getWidth() - 14), 78.0f, 2.0f);
    g.setColour(pale);
    g.setFont(juce::Font(31.0f, juce::Font::bold));
    g.drawText("SONIVEX", 22, 8, 260, 39, juce::Justification::centredLeft);
    g.setColour(gold);
    g.setFont(juce::Font(14.0f, juce::Font::bold));
    g.drawText("ULTIMATE VOCAL SUITE", 25, 44, 270, 22, juce::Justification::centredLeft);
    g.setColour(orange);
    g.setFont(juce::Font(14.0f, juce::Font::bold));
    g.drawText("CAPTURA  •  MIXE  •  PRODUZA", 360, 21, 430, 28, juce::Justification::centred);
    g.setColour(muted);
    g.setFont(12.0f);
    g.drawText("VST3  |  Processamento local", getWidth() - 260, 20, 235, 24, juce::Justification::centredRight);

    const auto w = static_cast<float>(getWidth());
    const auto cardGap = 10.0f;
    const auto cardWidth = (w - 42.0f - cardGap * 3.0f) / 4.0f;
    const auto y1 = 92.0f;
    const auto cardHeight = 263.0f;
    drawCard(g, { 16.0f, y1, cardWidth, cardHeight }, "Equalizador • 3 bandas reais");
    drawCard(g, { 16.0f + cardWidth + cardGap, y1, cardWidth, cardHeight }, "Dinâmica • Gate + Compressor");
    drawCard(g, { 16.0f + (cardWidth + cardGap) * 2.0f, y1, cardWidth, cardHeight }, "Vocal FX • Drive + ganho");
    drawCard(g, { 16.0f + (cardWidth + cardGap) * 3.0f, y1, cardWidth, cardHeight }, "Ambiência • Reverb + Delay");

    auto plot = juce::Rectangle<float>(30.0f, 154.0f, cardWidth - 28.0f, 52.0f);
    g.setColour(juce::Colour(0xff090807));
    g.fillRoundedRectangle(plot, 5.0f);
    g.setColour(juce::Colour(0x55a8876b));
    for (int i = 1; i < 5; ++i) g.drawHorizontalLine(static_cast<int>(plot.getY() + plot.getHeight() * i / 5.0f), plot.getX(), plot.getRight());
    for (int i = 1; i < 7; ++i) g.drawVerticalLine(static_cast<int>(plot.getX() + plot.getWidth() * i / 7.0f), plot.getY(), plot.getBottom());
    const auto dbLow = processor.state.getRawParameterValue("lowGain")->load();
    const auto dbMid = processor.state.getRawParameterValue("midGain")->load();
    const auto dbHigh = processor.state.getRawParameterValue("highGain")->load();
    juce::Path curve;
    const auto midY = plot.getCentreY() - dbLow * 2.0f;
    curve.startNewSubPath(plot.getX(), plot.getCentreY() - dbLow * 2.0f);
    curve.quadraticTo(plot.getX() + plot.getWidth() * 0.25f, midY, plot.getX() + plot.getWidth() * 0.5f, plot.getCentreY() - dbMid * 2.0f);
    curve.quadraticTo(plot.getX() + plot.getWidth() * 0.75f, plot.getCentreY() - dbHigh * 2.0f, plot.getRight(), plot.getCentreY() - dbHigh * 2.0f);
    g.setColour(orange);
    g.strokePath(curve, juce::PathStrokeType(2.5f));

    const auto y2 = 368.0f;
    const auto operatorWidth = w - 356.0f;
    drawCard(g, { 16.0f, y2, operatorWidth, 330.0f }, "Operador • comandos com prévia e confirmação");
    drawCard(g, { operatorWidth + 26.0f, y2, w - operatorWidth - 42.0f, 330.0f }, "Saída • medição de pico");
    g.setColour(muted);
    g.setFont(12.0f);
    g.drawText("Este operador altera apenas os parâmetros de mixagem implementados; não gera voz ou melodia.", 34, 410, static_cast<int>(operatorWidth - 36), 20, juce::Justification::centredLeft);
    drawMeter(g, { operatorWidth + 44.0f, 450.0f, w - operatorWidth - 78.0f, 38.0f }, processor.getInputPeak(), "INPUT");
    drawMeter(g, { operatorWidth + 44.0f, 510.0f, w - operatorWidth - 78.0f, 38.0f }, processor.getOutputPeak(), "OUTPUT");
    g.setColour(muted);
    g.setFont(12.0f);
    g.drawText("Ajustes guardados no estado do projeto/DAW.", static_cast<int>(operatorWidth + 42.0f), 566, static_cast<int>(w - operatorWidth - 70.0f), 40, juce::Justification::centredLeft);

    g.setColour(orange.withAlpha(0.5f));
    g.drawLine(18.0f, static_cast<float>(getHeight() - 24), w - 18.0f, static_cast<float>(getHeight() - 24), 1.0f);
    g.setColour(muted);
    g.setFont(11.0f);
    g.drawText("SONIVEX • incrementação nativa em andamento • AutoTune, melodias e licenciamento não estão incluídos nesta etapa", 20, getHeight() - 21, getWidth() - 40, 16, juce::Justification::centred);
}

void SonivexAudioProcessorEditor::resized()
{
    const auto w = getWidth();
    const auto cardGap = 10;
    const auto cardWidth = (w - 42 - cardGap * 3) / 4;
    const auto sliderY = 210;
    const auto toggleY = 122;
    const auto putSwitch = [this](std::size_t i, int x, int y, int width)
    {
        if (i < switches.size()) switches[i]->setBounds(x, y, width, 24);
    };
    putSwitch(0, 28, toggleY, 82);
    putSwitch(1, 16 + cardWidth + 18, toggleY, 90);
    putSwitch(2, 16 + cardWidth + 108, toggleY, 120);
    putSwitch(3, 16 + (cardWidth + cardGap) * 2 + 18, toggleY, 118);
    const auto fxX = 16 + (cardWidth + cardGap) * 3 + 16;
    putSwitch(4, fxX, toggleY, 105);
    putSwitch(5, fxX + 112, toggleY, 95);
    const auto sliderH = 130;
    const auto put = [this](std::size_t i, int x, int y, int width, int height)
    {
        if (i < controls.size()) controls[i]->slider->setBounds(x, y, width, height);
    };
    const auto knobWidth = juce::jmax(72, (cardWidth - 26) / 3);
    for (int i = 0; i < 3; ++i) put(static_cast<std::size_t>(i), 27 + i * knobWidth, sliderY, knobWidth, sliderH);
    put(3, 16 + cardWidth + 18, sliderY, knobWidth, sliderH);
    put(4, 16 + cardWidth + 18 + knobWidth, sliderY, knobWidth, sliderH);
    put(5, 16 + cardWidth + 18 + knobWidth * 2, sliderY, knobWidth, sliderH);
    put(6, 16 + (cardWidth + cardGap) * 2 + 18, sliderY, knobWidth, sliderH);
    put(7, 16 + (cardWidth + cardGap) * 2 + 18 + knobWidth, sliderY, knobWidth, sliderH);
    put(8, 16 + (cardWidth + cardGap) * 2 + 18 + knobWidth * 2, sliderY, knobWidth, sliderH);
    const auto fxW = juce::jmax(68, (cardWidth - 20) / 2);
    put(9, fxX, 166, fxW, 88);
    put(10, fxX + fxW, 166, fxW, 88);
    put(11, fxX, 256, fxW, 88);
    put(12, fxX + fxW, 256, fxW, 88);

    const auto operatorWidth = w - 356;
    command.setBounds(34, 444, operatorWidth - 55, 32);
    sendButton.setBounds(operatorWidth - 15, 444, 92, 32);
    suggestReverb.setBounds(34, 482, 120, 28);
    suggestDelay.setBounds(160, 482, 120, 28);
    suggestGate.setBounds(286, 482, 120, 28);
    suggestUnsupported.setBounds(412, 482, 145, 28);
    history.setBounds(34, 516, operatorWidth - 55, 74);
    previewLabel.setBounds(34, 594, operatorWidth - 52, 25);
    applyButton.setBounds(operatorWidth - 230, 625, 130, 30);
    undoButton.setBounds(operatorWidth - 94, 625, 80, 30);
}

float SonivexAudioProcessorEditor::currentValue(const juce::String& id) const
{
    const auto* value = processor.state.getRawParameterValue(id);
    return value != nullptr ? value->load(std::memory_order_relaxed) : 0.0f;
}

void SonivexAudioProcessorEditor::setValue(const juce::String& id, float value)
{
    if (auto* parameter = processor.state.getParameter(id))
    {
        const auto range = parameter->getNormalisableRange();
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost(range.convertTo0to1(range.snapToLegalValue(value)));
        parameter->endChangeGesture();
    }
}

void SonivexAudioProcessorEditor::setCommandText(const juce::String& text)
{
    command.setText(text, true);
    command.grabKeyboardFocus();
}

void SonivexAudioProcessorEditor::log(const juce::String& line)
{
    auto lines = juce::StringArray::fromLines(history.getText());
    lines.add(line);
    while (lines.size() > 8) lines.remove(0);
    history.setText(lines.joinIntoString("\n"), false);
    history.moveCaretToEnd();
}

void SonivexAudioProcessorEditor::submitCommand()
{
    const auto text = command.getText().trim();
    if (text.isEmpty()) return;
    pending.clear();
    const auto lower = text.toLowerCase();
    const auto add = [this](const juce::String& id, const juce::String& label, float value)
    {
        const auto* parameter = processor.state.getParameter(id);
        if (parameter == nullptr) return;
        const auto range = parameter->getNormalisableRange();
        const auto next = range.snapToLegalValue(value);
        pending.push_back({ id, label, currentValue(id), next });
    };
    const auto parsePercent = [&lower](float fallback)
    {
        auto digits = juce::String{};
        bool started = false;
        for (int i = 0; i < lower.length(); ++i)
        {
            const auto c = lower[i];
            if (juce::CharacterFunctions::isDigit(c) || c == '.' || c == ',')
            {
                digits += c == ',' ? '.' : c;
                started = true;
            }
            else if (!started && (c == '-' || c == '+') && i + 1 < lower.length() && juce::CharacterFunctions::isDigit(lower[i + 1]))
            {
                digits += c;
                started = true;
            }
            else if (started) break;
        }
        return digits.isNotEmpty() ? digits.getFloatValue() : fallback;
    };

    if (lower.contains("autotune") || lower.contains("afina") || lower.contains("melodia") || lower.contains("melody") || lower.contains("harmon") || ((lower.contains("ad-lib") || lower.contains("adlib")) && !lower.contains("reverb") && !lower.contains("delay")))
    {
        status = "Sem alteração: AutoTune, geração de melodias, harmonias e criação de ad-libs ainda não estão implementados.";
    }
    else if (lower.contains("teto") && lower.contains("preset"))
    {
        add("lowGain", "Graves", 2.0f); add("midGain", "Médios", -1.0f); add("highGain", "Agudos", 1.0f);
        add("compThreshold", "Comp dB", -20.0f); add("compRatio", "Ratio", 4.0f);
        add("saturation", "Saturação %", 18.0f); add("reverbMix", "Reverb %", 18.0f); add("delayMix", "Delay %", 12.0f);
        add("compressorOn", "Compressor ligado", 1.0f); add("reverbOn", "Reverb ligado", 1.0f); add("delayOn", "Delay ligado", 1.0f);
        status = "Prévia de cadeia trap melódica genérica — inspirada apenas no gênero, não é preset oficial nem reproduz o artista.";
    }
    else
    {
        if (lower.contains("reverb") || lower.contains("reverber"))
        {
            const auto fallback = lower.contains("muito") || lower.contains("bastante") || lower.contains("pesado") ? 72.0f : 45.0f;
            add("reverbMix", "Reverb %", parsePercent(fallback));
            add("reverbOn", "Reverb ligado", 1.0f);
        }
        if (lower.contains("delay"))
        {
            const auto fallback = lower.contains("muito") || lower.contains("bastante") ? 45.0f : 30.0f;
            add("delayMix", "Delay %", parsePercent(fallback));
            add("delayOn", "Delay ligado", 1.0f);
        }
        if (lower.contains("satur") || lower.contains("drive") || lower.contains("distor"))
        {
            const auto fallback = lower.contains("muito") || lower.contains("pesado") ? 55.0f : 25.0f;
            add("saturation", "Saturação %", parsePercent(fallback));
        }
        if (lower.contains("gate") || lower.contains("ruído") || lower.contains("ruido"))
        {
            add("gateOn", "Gate ligado", 1.0f);
            if (text.containsChar('-')) add("gateThreshold", "Gate dB", parsePercent(-55.0f));
        }
        if (lower.contains("clipper") || lower.contains("soft clip") || lower.contains("limitador"))
            add("clipperOn", "Soft clip ligado", 1.0f);
        if (lower.contains("compress"))
        {
            add("compressorOn", "Compressor ligado", 1.0f);
            if (lower.contains("pesado") || lower.contains("forte")) add("compRatio", "Ratio", 6.0f);
        }
        if (lower.contains("entrada") && lower.contains("ganho")) add("inputGain", "Entrada dB", parsePercent(3.0f));
        if (lower.contains("saída") || lower.contains("saida")) add("outputGain", "Saída dB", parsePercent(-1.0f));
        if (pending.empty()) status = "Sem alteração: não reconheci um controle disponível. Nada foi executado.";
        else status = "Prévia de " + juce::String(static_cast<int>(pending.size())) + " parâmetro(s). Nenhum muda até Aplicar prévia.";
        if ((lower.contains("ad-lib") || lower.contains("adlib")) && (lower.contains("reverb") || lower.contains("delay")) && !pending.empty())
            status = "Prévia dos efeitos para um ad-lib. O plugin não grava nem gera voz/ad-lib nesta etapa.";
    }

    if (!pending.empty())
    {
        juce::StringArray changes;
        for (const auto& item : pending)
            changes.add(item.label + " " + juce::String(item.before, 1) + " → " + juce::String(item.after, 1));
        status += "  [" + changes.joinIntoString("; ") + "]";
        applyButton.setEnabled(true);
    }
    else applyButton.setEnabled(false);
    previewLabel.setText(status, juce::dontSendNotification);
    log("Comando: " + text + " | " + status);
    repaint();
}

void SonivexAudioProcessorEditor::timerCallback()
{
    repaint();
}
