#include "PluginEditor.h"
#include <SONIVEXReferenceData.h>
#include <cmath>
#include <complex>

namespace
{
const juce::Colour ink{ 0xff070605 }, panel{ 0xff100b08 }, panelLift{ 0xff1a100a };
const juce::Colour ember{ 0xffff5d12 }, amber{ 0xffffb536 }, ivory{ 0xfff5eadf };
const juce::Colour secondary{ 0xffb19b88 }, dim{ 0xff665447 };
constexpr float pi = 3.14159265358979323846f;
SonivexLookAndFeel& sonivexLookAndFeel() { static SonivexLookAndFeel look; return look; }
const std::array<juce::String, 9> pageNames{ "AutoPitch", "AutoTune", "Mixagem", "Ad-libs", "Vocal FX", "Reverb/Delay", "Harmonizer", "Melodia IA", "Presets" };
juce::String moduleDetails(int page)
{
    switch (page)
    {
        case 0: return "Monitoramento da altura vocal e correção automática";
        case 1: return "Velocidade de correção, humanização e formantes";
        case 2: return "Equalização, dinâmica, ganho e efeitos disponíveis";
        case 3: return "Camadas vocais gravadas e respostas";
        case 4: return "Processadores vocais disponíveis nesta versão";
        case 5: return "Ambiência e ecos do canal atual";
        case 6: return "Harmonias vocais e vozes adicionais";
        case 7: return "Melodias, acordes e exportação musical";
        default: return "Biblioteca e gerenciamento de presets";
    }
}
}

void SonivexLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float position, float start, float end, juce::Slider& slider)
{
    const auto b=juce::Rectangle<float>(static_cast<float>(x),static_cast<float>(y),static_cast<float>(width),static_cast<float>(height)).reduced(8.0f);
    const auto radius=juce::jmax(8.0f,juce::jmin(b.getWidth(),b.getHeight())*0.34f);
    const auto cx=b.getCentreX(),cy=b.getCentreY()-3.0f,angle=start+position*(end-start);
    juce::Path track,progress;track.addCentredArc(cx,cy,radius,radius,0.0f,start,end,true);progress.addCentredArc(cx,cy,radius,radius,0.0f,start,angle,true);
    const juce::PathStrokeType stroke(5.0f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded);
    g.setColour(juce::Colour(0xff352015));g.strokePath(track,stroke);g.setColour(slider.findColour(juce::Slider::rotarySliderFillColourId));g.strokePath(progress,stroke);
    g.setColour(juce::Colour(0xff1c120d));g.fillEllipse(cx-radius*0.77f,cy-radius*0.77f,radius*1.54f,radius*1.54f);
    g.setColour(juce::Colour(0xff5b351d));g.drawEllipse(cx-radius*0.77f,cy-radius*0.77f,radius*1.54f,radius*1.54f,1.2f);
    const auto px=cx+std::sin(angle)*radius*0.62f,py=cy-std::cos(angle)*radius*0.62f;
    g.setColour(amber);g.drawLine(cx,cy,px,py,2.5f);g.fillEllipse(px-3.0f,py-3.0f,6.0f,6.0f);
}

void SonivexLookAndFeel::drawButtonBackground(juce::Graphics& g,juce::Button& button,const juce::Colour& background,bool hovered,bool down)
{
    const auto b=button.getLocalBounds().toFloat().reduced(1.0f);auto base=button.getToggleState()?ember.darker(0.22f):background;if(!button.isEnabled())base=juce::Colour(0xff191411);
    const auto top=down?ember:(hovered?base.brighter(0.35f):base.brighter(0.12f));g.setGradientFill(juce::ColourGradient(top,b.getX(),b.getY(),base.darker(0.55f),b.getX(),b.getBottom(),false));g.fillRoundedRectangle(b,8.0f);
    g.setColour(button.getToggleState()?amber.withAlpha(0.95f):ember.withAlpha(hovered?0.85f:0.44f));g.drawRoundedRectangle(b,8.0f,button.getToggleState()?1.7f:1.0f);
    if(button.getToggleState()){g.setColour(ember.withAlpha(0.15f));g.drawRoundedRectangle(b.expanded(2.0f),10.0f,2.0f);}
}

void SonivexLookAndFeel::drawToggleButton(juce::Graphics& g,juce::ToggleButton& button,bool highlighted,bool pressed)
{
    auto b=button.getLocalBounds().toFloat().reduced(2.0f);const auto track=b.removeFromRight(38.0f).reduced(2.0f,5.0f);const auto active=button.getToggleState();
    g.setColour(active?ember.withAlpha(0.82f):juce::Colour(0xff37281d));g.fillRoundedRectangle(track,track.getHeight()*0.5f);g.setColour(active?amber:dim);g.drawRoundedRectangle(track,track.getHeight()*0.5f,1.0f);
    const auto diameter=juce::jmax(7.0f,track.getHeight()-6.0f),knobX=active?track.getRight()-diameter-3.0f:track.getX()+3.0f;
    g.setColour(juce::Colour(0xffffead8));g.fillEllipse(knobX,track.getCentreY()-diameter*0.5f,diameter,diameter);g.setColour(highlighted||pressed?amber:ivory);g.setFont(juce::Font(12.5f,juce::Font::bold));
    g.drawFittedText(button.getButtonText(),b.toNearestInt().reduced(3,0),juce::Justification::centredLeft,1);
}

SonivexAudioProcessorEditor::SonivexAudioProcessorEditor(SonivexAudioProcessor& p):juce::AudioProcessorEditor(&p),processor(p)
{
    setLookAndFeel(&sonivexLookAndFeel());
    int imageBytes=0;
    if(SONIVEXReference::namedResourceListSize>0){const auto* data=SONIVEXReference::getNamedResource(SONIVEXReference::namedResourceList[0],imageBytes);if(data!=nullptr&&imageBytes>0){const auto source=juce::ImageFileFormat::loadFrom(data,static_cast<std::size_t>(imageBytes));if(source.isValid()){const auto crop=juce::Rectangle<int>(235,920,130,150).getIntersection(juce::Rectangle<int>(0,0,source.getWidth(),source.getHeight()));if(!crop.isEmpty())robotMascot=source.getClippedImage(crop);}}}
    addControl("lowGain","Graves dB");addControl("midGain","Médios dB");addControl("highGain","Agudos dB");addControl("gateThreshold","Limiar gate dB");addControl("compThreshold","Limiar dB");addControl("compRatio","Proporção:1");
    addControl("inputGain","Entrada dB");addControl("saturation","Saturação %");addControl("outputGain","Saída dB");addControl("reverbMix","Mix reverb %");addControl("reverbRoom","Tamanho sala %");addControl("delayMix","Mix delay %");addControl("delayFeedback","Retorno delay %");addControl("delayMs","Tempo delay ms");
    addControl("deEssFreq","Frequência Hz");addControl("deEssThreshold","Limiar dB");addControl("deEssAmount","Redução %");addControl("multibandThreshold","Limiar dB");addControl("multibandRatio","Proporção");
    const std::array<const char*,8> switchIds{"eqOn","gateOn","compressorOn","clipperOn","reverbOn","delayOn","deEsserOn","multibandOn"};const std::array<const char*,8> switchNames{"EQ","Gate","Compressor","Clip suave","Reverb","Delay","De-Esser","Multibanda"};
    for(std::size_t i=0;i<switches.size();++i){switches[i]=std::make_unique<juce::ToggleButton>(switchNames[i]);switches[i]->setColour(juce::ToggleButton::textColourId,ivory);switches[i]->setColour(juce::ToggleButton::tickColourId,ember);switchAttachments[i]=std::make_unique<ButtonAttachment>(processor.state,switchIds[i],*switches[i]);switches[i]->onClick=[this]{repaint();};addAndMakeVisible(*switches[i]);}
    const std::array<juce::String,9> navLabels{"01  AutoPitch","02  AutoTune","03  Mixagem","04  Ad-libs","05  Vocal FX","06  Reverb/Delay","07  Harmonizer","08  Melodia IA","09  Presets"};
    for(std::size_t i=0;i<navigation.size();++i){navigation[i]=std::make_unique<juce::TextButton>(navLabels[i]);navigation[i]->setClickingTogglesState(true);navigation[i]->setColour(juce::TextButton::buttonColourId,panel);navigation[i]->setColour(juce::TextButton::buttonOnColourId,juce::Colour(0xff321608));navigation[i]->setColour(juce::TextButton::textColourOffId,ivory);navigation[i]->setColour(juce::TextButton::textColourOnId,amber);navigation[i]->onClick=[this,i]{selectPage(static_cast<int>(i));};addAndMakeVisible(*navigation[i]);}
    const auto styleButton=[](juce::TextButton& b){b.setColour(juce::TextButton::buttonColourId,juce::Colour(0xff29150b));b.setColour(juce::TextButton::buttonOnColourId,ember.darker(0.2f));b.setColour(juce::TextButton::textColourOffId,ivory);b.setColour(juce::TextButton::textColourOnId,juce::Colours::white);};
    for(auto* b:{&sendButton,&applyButton,&undoButton,&suggestReverb,&suggestDelay,&suggestGate,&suggestUnsupported,&loadPresetButton,&restorePresetButton,&saveUserPresetButton}){styleButton(*b);addAndMakeVisible(*b);}applyButton.setEnabled(false);undoButton.setEnabled(false);
    for (int i = 0; i < processor.getNumPrograms(); ++i) presetSelector.addItem(processor.getBuiltinPresetName(i), i + 1);
    if (processor.getUserPresetFile().existsAsFile()) presetSelector.addItem("Minha configuração", processor.getNumPrograms() + 1);
    presetSelector.setColour(juce::ComboBox::backgroundColourId, panel);
    presetSelector.setColour(juce::ComboBox::textColourId, ivory);
    presetSelector.setColour(juce::ComboBox::outlineColourId, ember.withAlpha(0.75f));
    presetSelector.setSelectedId(processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetSelector.onChange = [this]
    {
        const auto selected = presetSelector.getSelectedId() - 1;
        if (selected >= 0 && selected < processor.getNumPrograms())
            presetDescription.setText("Preset de partida: " + processor.getBuiltinPresetName(selected) + ". Os parâmetros são aplicados ao DSP real e salvos no estado da sessão da DAW.", juce::dontSendNotification);
    };
    presetDescription.setColour(juce::Label::textColourId, ivory);
    presetDescription.setFont(juce::Font(15.0f));
    presetDescription.setJustificationType(juce::Justification::topLeft);
    presetDescription.setMinimumHorizontalScale(0.85f);
    presetDescription.setText("Presets de partida SONIVEX. Selecione um estilo e carregue os valores reais de EQ, dinâmica e ambiência.", juce::dontSendNotification);
    addAndMakeVisible(presetSelector); addAndMakeVisible(presetDescription);
    command.setMultiLine(false);command.setFont(juce::Font(14.0f));command.setTextToShowWhenEmpty("Ex.: coloque o reverb em 65%",secondary);command.setColour(juce::TextEditor::backgroundColourId,juce::Colour(0xff080706));command.setColour(juce::TextEditor::textColourId,ivory);command.setColour(juce::TextEditor::outlineColourId,ember.withAlpha(0.8f));command.setColour(juce::TextEditor::focusedOutlineColourId,amber);command.onReturnKey=[this]{submitCommand();};addAndMakeVisible(command);
    history.setMultiLine(true);history.setReadOnly(true);history.setScrollbarsShown(true);history.setFont(juce::Font(11.5f));history.setColour(juce::TextEditor::backgroundColourId,juce::Colour(0xff080706));history.setColour(juce::TextEditor::textColourId,ivory);history.setColour(juce::TextEditor::outlineColourId,juce::Colour(0x44ff8a32));history.setText("SONIVEX • histórico operacional.\nComandos não reconhecidos não alteram parâmetros.",false);addAndMakeVisible(history);
    operationResult.setMultiLine(true);operationResult.setReadOnly(true);operationResult.setScrollbarsShown(false);operationResult.setFont(juce::Font(11.5f,juce::Font::bold));operationResult.setColour(juce::TextEditor::backgroundColourId,juce::Colour(0xff0a0806));operationResult.setColour(juce::TextEditor::textColourId,amber);operationResult.setColour(juce::TextEditor::outlineColourId,ember.withAlpha(0.45f));operationResult.setText(status,false);addAndMakeVisible(operationResult);
    moduleLabel.setColour(juce::Label::textColourId,ivory);moduleLabel.setFont(juce::Font(15.0f,juce::Font::bold));moduleLabel.setJustificationType(juce::Justification::centredLeft);moduleLabel.setText(pageNames[2],juce::dontSendNotification);addAndMakeVisible(moduleLabel);
    activityLabel.setColour(juce::Label::textColourId,amber);activityLabel.setFont(juce::Font(11.0f,juce::Font::bold));activityLabel.setJustificationType(juce::Justification::centredLeft);activityLabel.setText("PRONTO • AGUARDANDO COMANDO",juce::dontSendNotification);addAndMakeVisible(activityLabel);
    sendButton.onClick=[this]{submitCommand();};
    applyButton.onClick=[this]{if(pending.empty())return;for(const auto& c:pending)setValue(c.id,c.after);lastApplied=pending;log("APLICADO • "+status);pending.clear();operatorState=OperatorState::applied;status="Aplicado aos parâmetros reais. Desfazer restaura valores anteriores.";operationResult.setColour(juce::TextEditor::textColourId,amber);operationResult.setText(status,false);activityLabel.setText("APLICADO",juce::dontSendNotification);applyButton.setEnabled(false);undoButton.setEnabled(true);repaint();};
    undoButton.onClick=[this]{if(lastApplied.empty())return;for(const auto& c:lastApplied)setValue(c.id,c.before);lastApplied.clear();operatorState=OperatorState::undone;status="Desfeito • valores anteriores restaurados no processador.";operationResult.setText(status,false);activityLabel.setText("DESFEITO",juce::dontSendNotification);undoButton.setEnabled(false);log(status);repaint();};
    loadPresetButton.onClick = [this] { applySelectedPreset(); };
    restorePresetButton.onClick = [this]
    {
        if (presetSelector.getSelectedId() == processor.getNumPrograms() + 1)
        {
            if (!processor.loadUserPreset(processor.getUserPresetFile())) { status = "Não foi possível ler a configuração salva."; operationResult.setText(status, false); return; }
            displayedProgram = processor.getCurrentProgram();
            status = "Configuração salva restaurada aos parâmetros do processador.";
            activityLabel.setText("CONFIGURAÇÃO RESTAURADA", juce::dontSendNotification);
        }
        else
        {
            const auto active = processor.getCurrentProgram();
            processor.setCurrentProgram(active);
            presetSelector.setSelectedId(active + 1, juce::dontSendNotification);
            displayedProgram = active;
            status = "Preset ativo restaurado: " + processor.getProgramName(active) + ".";
            activityLabel.setText("PRESET RESTAURADO", juce::dontSendNotification);
        }
        operationResult.setText(status, false); log(status); repaint();
    };
    saveUserPresetButton.onClick = [this]
    {
        const auto file = processor.getUserPresetFile();
        if (!processor.saveUserPreset(file)) { status = "Não foi possível salvar a configuração do usuário."; operationResult.setText(status, false); return; }
        if (presetSelector.indexOfItemId(processor.getNumPrograms() + 1) < 0) presetSelector.addItem("Minha configuração", processor.getNumPrograms() + 1);
        presetSelector.setSelectedId(processor.getNumPrograms() + 1, juce::dontSendNotification);
        displayedProgram = processor.getCurrentProgram();
        status = "Configuração salva em " + file.getFileName() + ". Ela poderá ser carregada nesta máquina.";
        activityLabel.setText("CONFIGURAÇÃO SALVA", juce::dontSendNotification);
        operationResult.setText(status, false); log(status); repaint();
    };
    suggestReverb.onClick=[this]{setCommandText("coloque muito reverb");};suggestDelay.onClick=[this]{setCommandText("delay vocal em 35%");};suggestGate.onClick=[this]{setCommandText("ative o gate em -55 dB");};suggestUnsupported.onClick=[this]{setCommandText("quero AutoTune pesado");};
    displayedProgram = processor.getCurrentProgram();
    updateNavigation();setResizable(true,true);setResizeLimits(1160,740,1920,1080);setSize(1420,820);startTimerHz(12);
}

void SonivexAudioProcessorEditor::addControl(const char* id,const char* label)
{
    auto c=std::make_unique<Control>();c->id=id;c->label=label;c->slider=std::make_unique<juce::Slider>();c->slider->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);c->slider->setTextBoxStyle(juce::Slider::TextBoxBelow,false,72,20);
    c->slider->setColour(juce::Slider::rotarySliderFillColourId,ember);c->slider->setColour(juce::Slider::rotarySliderOutlineColourId,juce::Colour(0xff52321d));c->slider->setColour(juce::Slider::thumbColourId,amber);c->slider->setColour(juce::Slider::textBoxTextColourId,ivory);c->slider->setColour(juce::Slider::textBoxBackgroundColourId,juce::Colour(0xff100b08));c->slider->setColour(juce::Slider::textBoxOutlineColourId,juce::Colour(0x55ff7a19));
    c->attachment=std::make_unique<SliderAttachment>(processor.state,id,*c->slider);c->slider->onValueChange=[this]{repaint();};addAndMakeVisible(*c->slider);controls.push_back(std::move(c));
}

void SonivexAudioProcessorEditor::selectPage(int page){activePage=juce::jlimit(0,static_cast<int>(navigation.size())-1,page);updateNavigation();moduleLabel.setText(pageNames[static_cast<std::size_t>(activePage)],juce::dontSendNotification);resized();repaint();}
void SonivexAudioProcessorEditor::applySelectedPreset()
{
    const auto selected = presetSelector.getSelectedId() - 1;
    if (selected == processor.getNumPrograms())
    {
        if (!processor.loadUserPreset(processor.getUserPresetFile())) { status = "Não foi possível carregar a configuração salva."; operationResult.setText(status, false); return; }
        displayedProgram = processor.getCurrentProgram();
        status = "Configuração de usuário carregada nos parâmetros reais.";
    }
    else
    {
        if (selected < 0 || selected >= processor.getNumPrograms()) return;
        processor.setCurrentProgram(selected);
        displayedProgram = selected;
        status = "Preset carregado: " + processor.getProgramName(selected) + ". Os parâmetros reais foram atualizados.";
    }
    activityLabel.setText("PRESET CARREGADO", juce::dontSendNotification);
    operationResult.setText(status, false);
    log(status); repaint();
}
void SonivexAudioProcessorEditor::updateNavigation(){for(std::size_t i=0;i<navigation.size();++i)if(navigation[i]!=nullptr)navigation[i]->setToggleState(static_cast<int>(i)==activePage,juce::dontSendNotification);}

SonivexAudioProcessorEditor::Layout SonivexAudioProcessorEditor::calculateLayout() const
{
    const auto width=getWidth(),contentTop=151,contentBottom=getHeight()-39,panelHeight=juce::jmax(1,contentBottom-contentTop);
    const auto rightWidth=juce::jlimit(350,398,width/3),rightX=width-rightWidth-16,leftX=16,leftWidth=rightX-leftX-14;
    const auto upperHeight=(panelHeight-12)/2,lowerY=contentTop+upperHeight+12,lowerHeight=contentBottom-lowerY,eqWidth=(leftWidth-12)*60/100,gainWidth=(leftWidth-12)*34/100;
    return{{leftX,contentTop,leftWidth,panelHeight},{leftX,contentTop,leftWidth,upperHeight},{leftX,lowerY,leftWidth,lowerHeight},{leftX,contentTop,eqWidth,upperHeight},{leftX+eqWidth+12,contentTop,leftWidth-eqWidth-12,upperHeight},{leftX,lowerY,gainWidth,lowerHeight},{leftX+gainWidth+12,lowerY,leftWidth-gainWidth-12,lowerHeight},{rightX,contentTop,rightWidth,panelHeight}};
}
void SonivexAudioProcessorEditor::positionControl(std::size_t i,juce::Rectangle<int> b){if(i<controls.size())controls[i]->slider->setBounds(b);}

void SonivexAudioProcessorEditor::resized()
{
    const auto width=getWidth(), navY=88, navGap=5;
    const auto navWidth=(width-32-navGap*static_cast<int>(navigation.size()-1))/static_cast<int>(navigation.size());
    for(std::size_t i=0;i<navigation.size();++i) navigation[i]->setBounds(16+static_cast<int>(i)*(navWidth+navGap),navY,navWidth,52);
    for(auto& c:controls) c->slider->setBounds(0,0,0,0);
    for(auto& t:switches) if(t!=nullptr) t->setBounds(0,0,0,0);
    presetSelector.setBounds(0,0,0,0); presetDescription.setBounds(0,0,0,0);
    loadPresetButton.setBounds(0,0,0,0); restorePresetButton.setBounds(0,0,0,0); saveUserPresetButton.setBounds(0,0,0,0);
    const auto l=calculateLayout();
    if(activePage==2)
    {
        const auto ty=l.eq.getY()+38;
        switches[0]->setBounds(l.eq.getX()+14,ty,102,24);switches[1]->setBounds(l.dynamics.getX()+12,ty,100,24);switches[2]->setBounds(l.dynamics.getX()+118,ty,142,24);
        switches[3]->setBounds(l.gain.getX()+12,l.gain.getY()+38,132,24);switches[4]->setBounds(l.effects.getX()+12,l.effects.getY()+38,104,24);switches[5]->setBounds(l.effects.getX()+124,l.effects.getY()+38,96,24);
        const auto eqCol=(l.eq.getWidth()-30)/3;for(int i=0;i<3;++i)positionControl(static_cast<std::size_t>(i),{l.eq.getX()+12+i*eqCol,l.eq.getY()+126,eqCol,l.eq.getHeight()-134});
        const auto dynCol=(l.dynamics.getWidth()-22)/3;for(int i=0;i<3;++i)positionControl(static_cast<std::size_t>(3+i),{l.dynamics.getX()+10+i*dynCol,l.dynamics.getY()+82,dynCol,l.dynamics.getHeight()-90});
        const auto gainCol=(l.gain.getWidth()-22)/3;for(int i=0;i<3;++i)positionControl(static_cast<std::size_t>(6+i),{l.gain.getX()+10+i*gainCol,l.gain.getY()+72,gainCol,l.gain.getHeight()-80});
        const auto effectCol=(l.effects.getWidth()-22)/5;for(int i=0;i<5;++i)positionControl(static_cast<std::size_t>(9+i),{l.effects.getX()+10+i*effectCol,l.effects.getY()+72,effectCol,l.effects.getHeight()-80});
    }
    else if(activePage==4)
    {
        switches[6]->setBounds(l.upper.getX()+16,l.upper.getY()+40,150,26);
        for(int i=0;i<3;++i)positionControl(static_cast<std::size_t>(14+i),{l.upper.getX()+18+i*((l.upper.getWidth()-48)/3),l.upper.getY()+77,(l.upper.getWidth()-48)/3,l.upper.getHeight()-90});
        switches[7]->setBounds(l.lower.getX()+16,l.lower.getY()+40,180,26);
        for(int i=0;i<2;++i)positionControl(static_cast<std::size_t>(17+i),{l.lower.getX()+24+i*((l.lower.getWidth()-60)/2),l.lower.getY()+78,(l.lower.getWidth()-60)/2,l.lower.getHeight()-88});
    }
    else if(activePage==3||activePage==5)
    {
        switches[4]->setBounds(l.lower.getX()+14,l.lower.getY()+38,108,24);switches[5]->setBounds(l.lower.getX()+130,l.lower.getY()+38,100,24);
        const auto col=(l.lower.getWidth()-30)/5;for(int i=0;i<5;++i)positionControl(static_cast<std::size_t>(9+i),{l.lower.getX()+12+i*col,l.lower.getY()+76,col,l.lower.getHeight()-84});
    }
    else if(activePage==8)
    {
        const auto inset=24, panelWidth=l.upper.getWidth()-inset*2;
        presetSelector.setBounds(l.upper.getX()+inset,l.upper.getY()+72,panelWidth,42);
        presetDescription.setBounds(l.upper.getX()+inset,l.upper.getY()+126,panelWidth,72);
        const auto actionWidth=(panelWidth-16)/3;
        loadPresetButton.setBounds(l.upper.getX()+inset,l.upper.getY()+216,actionWidth,40);
        saveUserPresetButton.setBounds(l.upper.getX()+inset+actionWidth+8,l.upper.getY()+216,actionWidth,40);
        restorePresetButton.setBounds(l.upper.getX()+inset+2*(actionWidth+8),l.upper.getY()+216,actionWidth,40);
    }
    const auto op=l.operatorPanel;const auto inset=16,inner=op.getWidth()-inset*2,top=op.getY(),bottom=op.getBottom(),x=op.getX()+inset,sendWidth=84;
    moduleLabel.setBounds(x+136,top+73,inner-136,27);command.setBounds(x,top+157,inner-sendWidth-8,36);sendButton.setBounds(x+inner-sendWidth,top+157,sendWidth,36);
    const auto gap=7,suggestWidth=(inner-gap)/2;suggestReverb.setBounds(x,top+201,suggestWidth,30);suggestDelay.setBounds(x+suggestWidth+gap,top+201,suggestWidth,30);suggestGate.setBounds(x,top+237,suggestWidth,30);suggestUnsupported.setBounds(x+suggestWidth+gap,top+237,suggestWidth,30);
    activityLabel.setBounds(x,top+271,inner,20);operationResult.setBounds(x,top+293,inner,53);history.setBounds(x,top+369,inner,juce::jmax(62,bottom-(top+369)-111));
    applyButton.setBounds(op.getRight()-256,bottom-40,140,29);undoButton.setBounds(op.getRight()-108,bottom-40,92,29);
}

void SonivexAudioProcessorEditor::drawPanel(juce::Graphics& g,juce::Rectangle<int> b,const juce::String& title,const juce::String& subtitle) const
{
    const auto r=b.toFloat();g.setColour(juce::Colour(0x8a000000));g.fillRoundedRectangle(r.translated(0.0f,3.0f),13.0f);g.setGradientFill(juce::ColourGradient(panelLift,r.getX(),r.getY(),panel,r.getX(),r.getBottom(),false));g.fillRoundedRectangle(r,13.0f);
    g.setColour(ember.withAlpha(0.70f));g.drawRoundedRectangle(r,13.0f,1.15f);g.setColour(ember.withAlpha(0.11f));g.drawRoundedRectangle(r.expanded(2.0f),15.0f,3.0f);g.setColour(amber);g.setFont(juce::Font(16.0f,juce::Font::bold));g.drawText(title,b.reduced(13,6).removeFromTop(24),juce::Justification::centredLeft);
    if(subtitle.isNotEmpty()){g.setColour(secondary);g.setFont(juce::Font(10.5f));auto s=b.reduced(14,6);s.setY(s.getY()+24);s.setHeight(18);g.drawText(subtitle,s,juce::Justification::centredLeft);}
}
void SonivexAudioProcessorEditor::drawHeader(juce::Graphics& g)
{
    const auto w=static_cast<float>(getWidth());g.setGradientFill(juce::ColourGradient(juce::Colour(0xff241006),0.0f,0.0f,ink,w,82.0f,false));g.fillRect(0.0f,0.0f,w,80.0f);g.setColour(ember.withAlpha(0.75f));g.drawLine(15.0f,78.0f,w-15.0f,78.0f,1.8f);
    g.setColour(ivory);g.setFont(juce::Font(30.0f,juce::Font::bold));g.drawText("SONIVEX",22,7,270,37,juce::Justification::centredLeft);g.setColour(amber);g.setFont(juce::Font(13.5f,juce::Font::bold));g.drawText("ULTIMATE VOCAL SUITE",26,43,270,20,juce::Justification::centredLeft);
    g.setColour(ember.withAlpha(0.8f));
    for (int i = 0; i < 3; ++i) g.fillRoundedRectangle(304.0f + static_cast<float>(i) * 9.0f, 24.0f + static_cast<float>(i % 2) * 4.0f, 4.0f, 22.0f - static_cast<float>(i % 2) * 8.0f, 2.0f);
    g.setColour(amber);g.setFont(juce::Font(14.0f,juce::Font::bold));g.drawText("PROCESSAMENTO VOCAL • PARÂMETROS REAIS",344,20,getWidth()-744,29,juce::Justification::centred);
    g.setColour(secondary);g.setFont(juce::Font(10.5f));g.drawText("CONTA/LICENÇA • painel externo não integrado",getWidth()-386,18,370,23,juce::Justification::centredRight);g.setColour(ember.withAlpha(0.7f));g.drawRoundedRectangle(static_cast<float>(getWidth()-392),13.0f,380.0f,34.0f,8.0f,1.0f);
}
void SonivexAudioProcessorEditor::drawNavigation(juce::Graphics& g){g.setColour(juce::Colour(0xff0b0806));g.fillRoundedRectangle(12.0f,84.0f,static_cast<float>(getWidth()-24),60.0f,12.0f);g.setColour(ember.withAlpha(0.35f));g.drawRoundedRectangle(12.0f,84.0f,static_cast<float>(getWidth()-24),60.0f,12.0f,1.0f);}

void SonivexAudioProcessorEditor::drawEqResponse(juce::Graphics& g,juce::Rectangle<int> b) const
{
    auto plot=b.reduced(16,0);plot.setY(b.getY()+45);plot.setHeight(77);
    g.setColour(juce::Colour(0xff080706));g.fillRoundedRectangle(plot.toFloat(),5.0f);g.setColour(juce::Colour(0x66846a54));
    for(int i=1;i<5;++i)g.drawHorizontalLine(plot.getY()+i*plot.getHeight()/5,static_cast<float>(plot.getX()),static_cast<float>(plot.getRight()));
    for(int i=1;i<8;++i)g.drawVerticalLine(plot.getX()+i*plot.getWidth()/8,static_cast<float>(plot.getY()),static_cast<float>(plot.getBottom()));
    const auto lowDb=processor.state.getRawParameterValue("lowGain")->load();
    const auto midDb=processor.state.getRawParameterValue("midGain")->load();
    const auto highDb=processor.state.getRawParameterValue("highGain")->load();
    const auto sampleRate=juce::jmax(8000.0,processor.getCurrentSampleRateForDisplay());
    const auto lowAlpha=1.0-std::exp(-2.0*static_cast<double>(pi)*250.0/sampleRate);
    const auto upperAlpha=1.0-std::exp(-2.0*static_cast<double>(pi)*2800.0/sampleRate);
    const auto eqEnabled=processor.state.getRawParameterValue("eqOn")->load(std::memory_order_relaxed)>0.5f;
    const auto lowGainValue=eqEnabled?std::pow(10.0,static_cast<double>(lowDb)/20.0):1.0;
    const auto midGainValue=eqEnabled?std::pow(10.0,static_cast<double>(midDb)/20.0):1.0;
    const auto highGainValue=eqEnabled?std::pow(10.0,static_cast<double>(highDb)/20.0):1.0;
    juce::Path response,fill;
    for(int i=0;i<=64;++i)
    {
        const auto fraction=static_cast<double>(i)/64.0;
        const auto hz=20.0*std::pow(1000.0,fraction);
        const auto omega=2.0*static_cast<double>(pi)*hz/sampleRate;
        const std::complex<double> zInverse(std::cos(omega),-std::sin(omega));
        const auto low=lowAlpha/(1.0-(1.0-lowAlpha)*zInverse);
        const auto upper=upperAlpha/(1.0-(1.0-upperAlpha)*zInverse);
        const auto transfer=lowGainValue*low+midGainValue*(upper-low)+highGainValue*(1.0-upper);
        const auto db=juce::jlimit(-18.0,18.0,20.0*std::log10(juce::jmax(1.0e-6,std::abs(transfer))));
        const auto px=static_cast<float>(plot.getX())+static_cast<float>(fraction)*static_cast<float>(plot.getWidth());
        const auto py=juce::jlimit(static_cast<float>(plot.getY()),static_cast<float>(plot.getBottom()),static_cast<float>(plot.getCentreY())-static_cast<float>(db)*static_cast<float>(plot.getHeight())/36.0f);
        if(i==0){response.startNewSubPath(px,py);fill.startNewSubPath(px,static_cast<float>(plot.getBottom()));fill.lineTo(px,py);}
        else{response.lineTo(px,py);fill.lineTo(px,py);}
    }
    fill.lineTo(static_cast<float>(plot.getRight()),static_cast<float>(plot.getBottom()));fill.closeSubPath();
    g.setGradientFill(juce::ColourGradient(ember.withAlpha(0.24f),0.0f,static_cast<float>(plot.getY()),ember.withAlpha(0.01f),0.0f,static_cast<float>(plot.getBottom()),false));g.fillPath(fill);
    g.setColour(amber);g.strokePath(response,juce::PathStrokeType(2.2f));
    g.setColour(secondary);g.setFont(juce::Font(9.5f));
    g.drawText("20 Hz",plot.getX(),plot.getBottom()+1,45,14,juce::Justification::centredLeft);g.drawText("250 Hz",plot.getX()+plot.getWidth()/3-26,plot.getBottom()+1,58,14,juce::Justification::centred);g.drawText("2.8 kHz",plot.getX()+plot.getWidth()*2/3-29,plot.getBottom()+1,62,14,juce::Justification::centred);g.drawText("20 kHz",plot.getRight()-51,plot.getBottom()+1,50,14,juce::Justification::centredRight);
}

void SonivexAudioProcessorEditor::drawMeter(juce::Graphics& g,juce::Rectangle<int> b,float level,const juce::String& label) const
{
    g.setColour(secondary);g.setFont(juce::Font(10.5f,juce::Font::bold));g.drawText(label,b.removeFromTop(16),juce::Justification::centredLeft);const auto db=juce::Decibels::gainToDecibels(juce::jmax(level,0.00001f),-90.0f);g.setColour(dim);g.setFont(juce::Font(9.5f));g.drawText(juce::String(db,1)+" dBFS",b.removeFromRight(58),juce::Justification::centredRight);
    const auto bar=b.reduced(0,3);g.setColour(juce::Colour(0xff080706));g.fillRoundedRectangle(bar.toFloat(),4.0f);const auto filled=static_cast<int>(std::round(juce::jlimit(0.0f,1.0f,level)*24.0f));const auto gap=2,segment=juce::jmax(2,(bar.getWidth()-gap*23)/24);
    for(int i=0;i<24;++i){const auto bx=bar.getX()+i*(segment+gap);const auto colour=i>20?ember:(i>16?amber:juce::Colour(0xffa7c62d));g.setColour(i<filled?colour:juce::Colour(0xff29221b));g.fillRoundedRectangle(static_cast<float>(bx),static_cast<float>(bar.getY()),static_cast<float>(segment),static_cast<float>(bar.getHeight()),2.0f);}
}
void SonivexAudioProcessorEditor::drawMixPage(juce::Graphics& g,const Layout& l)
{
    drawPanel(g,l.eq,"EQUALIZADOR","RESPOSTA CALCULADA DO SPLIT REAL • 250 Hz / 2,8 kHz");drawEqResponse(g,l.eq);drawPanel(g,l.dynamics,"DINÂMICA","GATE + COMPRESSOR REAIS");drawPanel(g,l.gain,"GANHO + SATURAÇÃO","AJUSTES REAIS DO CANAL");drawPanel(g,l.effects,"REVERB & DELAY","PROCESSAMENTO ATIVO • ESTADO SALVO NA DAW");
}
void SonivexAudioProcessorEditor::drawSpatialPage(juce::Graphics& g,const Layout& l,bool adlibs)
{
    drawPanel(g,l.upper,adlibs?"AD-LIBS • EFEITOS PARA O CANAL ATUAL":"REVERB & DELAY • CONTROLES REAIS",adlibs?"Geração e gravação ainda não implementadas":"Ambiência e ecos do motor de áudio");g.setColour(ivory);g.setFont(juce::Font(18.0f,juce::Font::bold));g.drawFittedText(adlibs?"Sem gravação ou vozes geradas nesta build.":"Reverb e delay são processados no fluxo de áudio em mono ou estéreo.",l.upper.reduced(22,72),juce::Justification::centred,2);drawPanel(g,l.lower,adlibs?"EFEITOS PARA O CANAL":"AMBIÊNCIA • PARÂMETROS VINCULADOS","Mix, sala, tempo e feedback alteram o DSP; sem controles decorativos.");
}
void SonivexAudioProcessorEditor::drawVocalFxPage(juce::Graphics& g,const Layout& l)
{
    drawPanel(g,l.upper,"DE-ESSER DINÂMICO","DETECÇÃO DA BANDA AGUDA • REDUÇÃO LIGADA AO SINAL");
    g.setColour(secondary);g.setFont(juce::Font(12.0f));
    g.drawFittedText("O detector acompanha a energia acima da frequência escolhida; o ganho reduz somente a parcela sibilante.",l.upper.reduced(22,106),juce::Justification::centred,3);
    drawPanel(g,l.lower,"COMPRESSOR MULTIBANDA 3 VIAS","SPLIT LOW / MID / HIGH COMPARTILHADO COM O DSP REAL");
    g.setColour(secondary);g.setFont(juce::Font(12.0f));
    g.drawFittedText("Cada banda mantém seu próprio envelope e aplica a mesma curva de limiar/proporção, sem look-ahead nem latência adicionada.",l.lower.reduced(22,106),juce::Justification::centred,3);
}
void SonivexAudioProcessorEditor::drawPresetsPage(juce::Graphics& g,const Layout& l)
{
    drawPanel(g,l.upper,"BIBLIOTECA DE PRESETS","12 CADEIAS DE PARTIDA • PARÂMETROS REAIS DO PROCESSADOR");
    drawPanel(g,l.lower,"ESTADO DA SESSÃO","O APVTS SALVA E RESTAURA OS VALORES NO PROJETO DA DAW");
    g.setColour(secondary);g.setFont(juce::Font(12.0f));
    g.drawFittedText("Estilos: Vocal Limpa • Trap Melódico • Rap Direto • Funk Presença • Pop Brilhante • R&B Suave • Hip-Hop Clássico • Sertanejo Claro • Gospel Aberto • Rock Vocal • Reggaeton • Afrobeat.\n\nOs presets ajustam EQ, gate, compressor, saturação, De-Esser, multibanda, reverb e delay conforme cada cadeia. Eles não incluem AutoTune ou fontes de voz geradas.",l.lower.reduced(22,54),juce::Justification::topLeft,7);
}
void SonivexAudioProcessorEditor::drawUnavailablePage(juce::Graphics& g,const Layout& l)
{
    drawPanel(g,l.upper,pageNames[static_cast<std::size_t>(activePage)].toUpperCase(),moduleDetails(activePage));drawPanel(g,l.lower,"DISPONIBILIDADE DESTA BUILD","ESTRUTURA VISUAL SEM AÇÃO FALSA");g.setColour(ember);g.setFont(juce::Font(25.0f,juce::Font::bold));g.drawText("MÓDULO AINDA NÃO IMPLEMENTADO",l.upper.reduced(22,66),juce::Justification::centred);juce::String detail;
    if(activePage==0||activePage==1)detail="Sem detecção de altura, correção de escala, velocidade de correção, humanização ou formantes. Nenhum gráfico de afinação simulado.";else if(activePage==6)detail="Sem harmonias vocais ou novas vozes. Não há processamento harmônico ativo nesta versão.";else if(activePage==7)detail="Sem melodias, instrumentos, piano, acordes, arpejos, contramelodias, baixos ou exportação MIDI/WAV.";else detail="Esta seção ainda não possui processamento disponível.";
    g.setColour(ivory);g.setFont(juce::Font(16.0f));g.drawFittedText(detail,l.upper.reduced(46,104),juce::Justification::centred,4);g.setColour(secondary);g.setFont(juce::Font(13.0f));g.drawFittedText("Os medidores à direita mostram níveis reais. Comandos sem parâmetro implementado são recusados sem alterar o DSP.",l.lower.reduced(30,52),juce::Justification::centred,3);
}
void SonivexAudioProcessorEditor::drawOperator(juce::Graphics& g,juce::Rectangle<int> b) const
{
    drawPanel(g,b,"OPERADOR SONIVEX","OPERADOR MUSICAL • NÃO É CHATBOT");const auto image=juce::Rectangle<int>(b.getX()+17,b.getY()+49,108,119);
    if(robotMascot.isValid()){g.setColour(juce::Colour(0xff140b07));g.fillRoundedRectangle(image.toFloat().expanded(4.0f),10.0f);g.drawImageWithin(robotMascot,image.getX(),image.getY(),image.getWidth(),image.getHeight(),juce::RectanglePlacement::centred);g.setColour(ember.withAlpha(0.72f));g.drawRoundedRectangle(image.toFloat().expanded(4.0f),10.0f,1.0f);}else{g.setColour(amber);g.setFont(juce::Font(10.0f));g.drawFittedText("Arte original do robô não carregada",image,juce::Justification::centred,3);}
    g.setColour(secondary);g.setFont(juce::Font(9.5f));g.drawText("MASCOTE DA REFERÊNCIA",image.getX()-1,image.getBottom()+5,image.getWidth()+2,15,juce::Justification::centred);const auto textX=b.getX()+136,textY=b.getY()+52,textW=b.getWidth()-151;
    g.setColour(amber);g.setFont(juce::Font(11.5f,juce::Font::bold));g.drawText("MÓDULO SELECIONADO",textX,textY,textW,18,juce::Justification::centredLeft);g.setColour(secondary);g.setFont(juce::Font(10.5f));g.drawFittedText("Comandos locais • parâmetros reais • confirmação explícita",{textX,textY+50,textW,54},juce::Justification::topLeft,4);
    const auto bottom=b.getBottom(),mx=b.getX()+16,mw=b.getWidth()-32;drawMeter(g,{mx,bottom-99,mw,27},processor.getInputPeak(),"ENTRADA");drawMeter(g,{mx,bottom-69,mw,27},processor.getOutputPeak(),"SAÍDA");
}
void SonivexAudioProcessorEditor::drawControlLabels(juce::Graphics& g) const
{
    for(const auto& c:controls){const auto b=c->slider->getBounds();if(b.isEmpty())continue;g.setColour(secondary);g.setFont(juce::Font(9.5f,juce::Font::bold));g.drawFittedText(c->label,b.withHeight(15),juce::Justification::centred,1);}
}
void SonivexAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(ink);g.setGradientFill(juce::ColourGradient(juce::Colour(0xff160c07),0.0f,72.0f,ink,0.0f,static_cast<float>(getHeight()),false));g.fillRect(getLocalBounds());drawHeader(g);drawNavigation(g);const auto l=calculateLayout();
    if(activePage==2)drawMixPage(g,l);
    else if(activePage==3||activePage==5)drawSpatialPage(g,l,activePage==3);
    else if(activePage==4)drawVocalFxPage(g,l);
    else if(activePage==8)drawPresetsPage(g,l);
    else drawUnavailablePage(g,l);
    drawOperator(g,l.operatorPanel);drawControlLabels(g);
    g.setColour(ember.withAlpha(0.42f));g.drawLine(16.0f,static_cast<float>(getHeight()-25),static_cast<float>(getWidth()-16),static_cast<float>(getHeight()-25),1.0f);g.setColour(secondary);g.setFont(juce::Font(10.5f,juce::Font::bold));g.drawText("SONIVEX AUDIO LABS  •  JUCE NATIVO  •  RECURSOS AUSENTES SÃO INDICADOS SEM SIMULAÇÃO",18,getHeight()-21,getWidth()-36,15,juce::Justification::centred);
}
juce::String SonivexAudioProcessorEditor::activeModuleName() const{return pageNames[static_cast<std::size_t>(activePage)];}
float SonivexAudioProcessorEditor::currentValue(const juce::String& id) const{const auto* p=processor.state.getRawParameterValue(id);return p!=nullptr?p->load(std::memory_order_relaxed):0.0f;}
void SonivexAudioProcessorEditor::setValue(const juce::String& id,float value){if(auto* p=processor.state.getParameter(id)){const auto range=p->getNormalisableRange();p->beginChangeGesture();p->setValueNotifyingHost(range.convertTo0to1(range.snapToLegalValue(value)));p->endChangeGesture();}}
void SonivexAudioProcessorEditor::setCommandText(const juce::String& text){command.setText(text,true);command.grabKeyboardFocus();}
void SonivexAudioProcessorEditor::log(const juce::String& line){auto lines=juce::StringArray::fromLines(history.getText());lines.add(line);while(lines.size()>7)lines.remove(0);history.setText(lines.joinIntoString("\n"),false);history.moveCaretToEnd();}
void SonivexAudioProcessorEditor::submitCommand()
{
    const auto text=command.getText().trim();if(text.isEmpty())return;pending.clear();applyButton.setEnabled(false);const auto lower=text.toLowerCase();
    const auto add=[this](const juce::String& id,const juce::String& label,float value){const auto* p=processor.state.getParameter(id);if(p==nullptr)return;const auto range=p->getNormalisableRange();pending.push_back({id,label,currentValue(id),range.snapToLegalValue(value)});};
    const auto parseNumber=[&lower](float fallback){juce::String digits;bool started=false;for(int i=0;i<lower.length();++i){const auto c=lower[i];if(juce::CharacterFunctions::isDigit(c)||c=='.'||c==','){digits+=c==','?'.':c;started=true;}else if(!started&&(c=='-'||c=='+')&&i+1<lower.length()&&juce::CharacterFunctions::isDigit(lower[i+1])){digits+=c;started=true;}else if(started)break;}return digits.isNotEmpty()?digits.getFloatValue():fallback;};
    const auto wantsTune=lower.contains("autotune")||lower.contains("autopitch")||lower.contains("afina"),wantsMelody=lower.contains("melodia")||lower.contains("melody")||lower.contains("harmon"),wantsAdlib=lower.contains("ad-lib")||lower.contains("adlib"),tetoRecipe=lower.contains("teto")&&lower.contains("preset");
    if(tetoRecipe){add("lowGain","Graves dB",2.0f);add("midGain","Médios dB",-1.0f);add("highGain","Agudos dB",1.0f);add("compThreshold","Limiar dB",-20.0f);add("compRatio","Proporção",4.0f);add("saturation","Saturação %",18.0f);add("reverbMix","Mix reverb %",18.0f);add("delayMix","Mix delay %",12.0f);add("compressorOn","Compressor",1.0f);add("reverbOn","Reverb",1.0f);add("delayOn","Delay",1.0f);status="Prévia de cadeia trap melódica genérica; não é preset oficial nem reproduz a voz do artista.";}
    else
    {
        if(lower.contains("reverb")||lower.contains("reverber")){const auto fallback=lower.contains("muito")||lower.contains("bastante")||lower.contains("pesado")?72.0f:45.0f;add("reverbMix","Reverb %",parseNumber(fallback));add("reverbOn","Reverb",1.0f);}
        if(lower.contains("delay")){const auto fallback=lower.contains("muito")||lower.contains("bastante")?45.0f:30.0f;add("delayMix","Delay %",parseNumber(fallback));add("delayOn","Delay",1.0f);}
        if(lower.contains("satur")||lower.contains("drive")||lower.contains("distor"))add("saturation","Drive %",parseNumber(lower.contains("muito")||lower.contains("pesado")?55.0f:25.0f));
        if(lower.contains("gate")||lower.contains("ruído")||lower.contains("ruido")){add("gateOn","Gate",1.0f);if(text.containsChar('-'))add("gateThreshold","Gate dB",parseNumber(-55.0f));}
        if(lower.contains("compress")){add("compressorOn","Compressor",1.0f);if(lower.contains("pesado")||lower.contains("forte"))add("compRatio","Proporção",6.0f);}
        if(lower.contains("de-esser")||lower.contains("deesser")||lower.contains("sibil")){add("deEsserOn","De-Esser",1.0f);if(lower.contains("forte")||lower.contains("mais"))add("deEssAmount","Redução %",70.0f);}
        if(lower.contains("multibanda")||lower.contains("multiband")){add("multibandOn","Multibanda",1.0f);if(lower.contains("forte")||lower.contains("pesad"))add("multibandRatio","Proporção",4.0f);}
        if(lower.contains("soft clip")||lower.contains("clipper")||lower.contains("limitador"))add("clipperOn","Clip suave",1.0f);
        if(lower.contains("entrada")&&lower.contains("ganho")) add("inputGain","Entrada dB",parseNumber(3.0f));
        if(lower.contains("saída")||lower.contains("saida")) add("outputGain","Saída dB",parseNumber(-1.0f));
        if(pending.empty()){status="Bloqueado sem alteração: não identifiquei um controle implementado.";if(wantsTune)status+=" AutoTune/AutoPitch indisponível.";if(wantsMelody)status+=" Melodias/harmonias indisponíveis.";if(wantsAdlib)status+=" Geração de ad-libs indisponível.";}
        else{status="Prévia operacional. Nada muda até confirmar Aplicar.";if(wantsTune)status+=" AutoTune indisponível.";if(wantsMelody)status+=" Geração musical indisponível.";if(wantsAdlib)status+=" Efeitos apenas no áudio de entrada; sem voz/ad-lib gerado.";}
    }
    if(!pending.empty()){juce::StringArray changes;for(const auto& c:pending){const auto toggle=c.id.endsWith("On");const juce::String before=toggle?(c.before>0.5f?"ON":"OFF"):juce::String(c.before,1);const juce::String after=toggle?(c.after>0.5f?"ON":"OFF"):juce::String(c.after,1);changes.add(c.label+" "+before+" → "+after);}status+="\n"+changes.joinIntoString("  •  ");operatorState=OperatorState::previewReady;activityLabel.setText("PRÉVIA • AGUARDANDO CONFIRMAÇÃO",juce::dontSendNotification);operationResult.setColour(juce::TextEditor::textColourId,amber);applyButton.setEnabled(true);}
    else{operatorState=OperatorState::rejected;activityLabel.setText("SEM AÇÃO • MÓDULO INDISPONÍVEL",juce::dontSendNotification);operationResult.setColour(juce::TextEditor::textColourId,ember);}
    operationResult.setText(status,false);log("COMANDO • "+text+"\n"+status);repaint();
}
void SonivexAudioProcessorEditor::timerCallback()
{
    const auto program = processor.getCurrentProgram();
    if (program != displayedProgram)
    {
        displayedProgram = program;
        presetSelector.setSelectedId(program + 1, juce::dontSendNotification);
    }
    repaint(calculateLayout().operatorPanel.removeFromBottom(112));
}
