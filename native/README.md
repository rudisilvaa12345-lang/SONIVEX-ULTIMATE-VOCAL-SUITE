# SONIVEX — VST3 nativo JUCE

Implementação C++/JUCE existente do SONIVEX, preservada no repositório oficial. Não é um mockup e ainda não representa uma suíte vocal completa de produção.

## Funcionalidades implementadas nesta revisão

- Interface SONIVEX escura/âmbar com nove seções, controles rotativos vinculados ao APVTS, medidores de pico reais, comandos locais com prévia/aplicar/desfazer e módulos indisponíveis identificados sem gráficos falsos.
- EQ de três bandas com curva calculada a partir da resposta do mesmo split de 1ª ordem usado no DSP, considerando a taxa de amostragem ativa.
- Ganho de entrada/saída, gate, compressor de banda completa, saturação, soft clip, reverb e delay preservados.
- De-Esser dinâmico: detector passa-altas, envelope de ataque/relaxamento e atenuação da componente sibilante; frequência, limiar, intensidade e bypass são parâmetros host/APVTS.
- Compressor multibanda de 3 vias sobre o split real de 250 Hz / 2,8 kHz, com envelope por banda, limiar e proporção compartilhados.
- Doze programas VST para Vocal Limpa, Trap, Rap, Funk, Pop, R&B, Hip-Hop, Sertanejo, Gospel, Rock, Reggaeton e Afrobeat; selecionar/carregar modifica valores reais dos processadores disponíveis.
- Salvar e restaurar uma configuração pessoal em arquivo XML dentro de `File::userApplicationDataDirectory/SONIVEX/Presets`, além do estado normal da sessão da DAW.
- UTF-8 declarado para MSVC. Medidor de entrada lê antes do ganho; medidor de saída lê após o processamento. A queda de pico usa uma constante de tempo em segundos, independente do tamanho de bloco.

O caminho de áudio não cria buffers ou alocações explícitas por amostra; os buffers de delay são preparados em `prepareToPlay`. Não foram medidos CPU, latência de plugins externos nem uso por sessões longas.

## Compilar e verificar

No Windows, use PowerShell com Visual Studio 2022 (x64), CMake e o workload Desktop C++. Execute `native/scripts/build-windows.ps1`; ele compila Release, executa os smoke tests e empacota o bundle VST3. A receita ainda precisa ser executada em Windows antes de afirmar compatibilidade Windows/FL Studio.

No Linux, o CMake gera `SONIVEXPlugin_VST3` e `SONIVEXNativeTests`. O JUCE 8.0.6 está travado no `native/CMakeLists.txt` e é obtido por FetchContent, salvo quando se fornece uma árvore JUCE local.

## Limitações explícitas

AutoPitch/AutoTune e correção de F0, pitch shifting/formantes, visualização de notas, escala/tom musical, geração/gravação de ad-libs, harmonias, instrumentos/piano, Melodia IA, MIDI/WAV, limiter, exciter e os efeitos vocais avançados continuam não implementados. Não há serviço de IA nem contrato de integração para isso no repositório. Nenhum desses recursos aparece como ativo no DSP. O painel externo de licença continua sem conexão; não foi criado licenciamento local.

Veja `docs/STATUS-AND-VALIDATION.md` para evidências e itens que ainda exigem Windows e uma DAW real.
