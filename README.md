# SONIVEX — Ultimate Vocal Suite

Projeto nativo C++/JUCE do SONIVEX para VST3. Esta revisão mantém a base original e implementa De-Esser dinâmico, compressor multibanda de três bandas, 12 programas com parâmetros DSP reais, snapshot pessoal em XML, curva de EQ coerente com os filtros e medidores de pico pré/pós-processamento.

A compilação e o smoke test atuais foram executados em Linux x86-64: CTest 1/1 passou e o bundle VST3 ELF64 foi gerado. Isso **não** é um build Windows nem comprova funcionamento no FL Studio. AutoPitch/AutoTune, correção de pitch, geradores de voz/música e exportações MIDI/WAV ainda não estão implementados; a interface não os simula.

Build Windows: `native/scripts/build-windows.ps1`, ainda não executado em Windows. Consulte `native/docs/STATUS-AND-VALIDATION.md` para SHA-256 do VST3 Linux, cobertura e limitações antes de distribuir.
