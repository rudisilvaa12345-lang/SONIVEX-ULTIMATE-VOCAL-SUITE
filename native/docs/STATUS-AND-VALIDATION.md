# Estado, validação e limitações

## Revisão do código

O trabalho foi feito sobre a revisão oficial `fb4bfa8847bb5d239fc281c7cbecdfc865719f71`, sem trocar o projeto JUCE. A UI continua com as nove seções existentes; as páginas que não têm DSP continuam marcadas como indisponíveis.

Nesta revisão foram adicionados De-Esser, compressor multibanda de três bandas, 12 programas VST, snapshot XML de usuário e páginas operacionais de Vocal FX/Presets. A curva do EQ agora usa a transferência complexa dos filtros de 1ª ordem reais do processador, e a taxa de amostragem exibida é lida de uma cópia atômica atualizada em `prepareToPlay`.

O medidor de entrada agora usa o sinal recebido antes do ganho de entrada. O medidor de saída continua lendo depois de efeitos e ganho de saída. Ambos mantêm o pico com liberação temporal de 250 ms, não com um fator fixo por bloco. A thread de áudio usa estados/buffers pré-alocados e nenhum arquivo/GUI é acessado pelo `processBlock`; isso foi revisado no código, não medido por um alocador instrumentado.

O snapshot de usuário salva um XML UTF-8 válido, valida o elemento raiz ao carregar e restaura valores APVTS. Uma falha de serialização encontrada durante os testes (texto DTD solto tornava o XML inválido) foi corrigida usando `XmlElement::writeTo`.

## Matriz de validação executada

| Verificação | Resultado | Evidência/limite |
|---|---|---|
| Configuração CMake Release | PASS (Linux) | Geração CMake/Ninja em diretório de build novo; JUCE 8.0.6 foi fornecido como árvore-fonte local. |
| Compilação do código alterado | PASS (Linux x86_64) | Compilação completa em diretório novo de `SONIVEXNativeTests` e `SONIVEXPlugin_VST3`. Warnings de depreciação do JUCE permanecem; não houve erro de compilação. |
| Bundle VST3 Linux | PASS | `SONIVEX.vst3/Contents/x86_64-linux/SONIVEX.so`, ELF64 x86-64. SHA-256: `fbcad00f497b30cdaaeafaf2a7a3582594f68d5e2d49371652a8f265eaabffce`. Não é um binário Windows. |
| CTest | PASS | 1/1 teste. |
| Smoke test nativo | PASS | 57 asserções: áudio mono/estéreo, EQ, gate, compressor, saturação, clip, reverb/delay, De-Esser, multibanda, medidores, 27 parâmetros, 12 programas, gravação/restauração XML, APVTS, UI/attachments e bounds de controles em 1160×740 e 1920×1080. |
| Tamanhos de bloco/taxas | PASS (limites do smoke test) | 44,1/48/88,2/96 kHz e blocos 1/32/128/1024 foram processados sem amostras não finitas. Não é teste formal de áudio, clipping, CPU ou estabilidade de horas. |
| UTF-8 | Parcialmente verificado | Arquivos C++ são UTF-8 e `/utf-8` foi adicionado para MSVC; não foi possível compilar no MSVC nesta máquina. |
| FL Studio/DAW real | NÃO EXECUTADO | Esta máquina não tem FL Studio, host VST3 de teste ou Windows. Não afirmamos compatibilidade de host ainda. |
| Windows x64 VST3/ZIP | NÃO EXECUTADO/NÃO ENTREGUE | O ambiente atual é Linux; o artefato compilado é ELF x86-64. O script PowerShell não foi executado aqui. |

O smoke test verifica os bounds dos controles visíveis em duas resoluções; não usa screenshot nem `paintEntireComponent`. Isso não substitui inspeção de janela interativa dentro de uma DAW.

## Módulos não implementados

- AutoPitch/AutoTune, F0, correção de escala/notas, retune/humanize/flex-tune e formantes.
- Geração de ad-libs, Harmonizer/pitch shifting, Piano/instrumentos, melodias IA e exportação MIDI/WAV.
- Exciter, limiter, de-esser avançado multibanda, estéreo/chorus/flanger/phaser/doubler e efeitos além do DSP listado acima.
- Biblioteca distribuível de presets nomeados pelo usuário: há 12 programas embutidos e um snapshot de usuário por máquina, além do estado normal da sessão da DAW.
- Benchmark de CPU, medição instrumental de alocações no thread de áudio, teste prolongado, teste de latência e teste de audição profissional.

Não foram simulados detecção, correção, visualização de afinação, vozes geradas ou integração de licença. A interface comunica esses limites.

## Próxima validação necessária no Windows

Execute `native/scripts/build-windows.ps1` em checkout do repositório com Visual Studio 2022 C++ x64 e CMake. Instale o bundle gerado em `%CommonProgramFiles%\VST3`, reescaneie em FL Studio, insira em um canal vocal, teste entrada/saída, automação host, abrir/fechar editor e salvar/reabrir o projeto. Verifique ruído, clipping, ganho, latência e CPU em diferentes taxas e buffers. Até esses passos serem executados, não distribuir como plugin Windows/FL Studio validado.
