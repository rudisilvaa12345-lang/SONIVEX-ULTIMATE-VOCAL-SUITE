# SONIVEX — native VST3 development

This is the existing native C++/JUCE implementation in the official SONIVEX repository, not a web mockup and not a finished product.

- Reference-led black/amber JUCE layout with nine navigation sections, custom rotary controls, six parameter switches, EQ response, meters and operator panel.
- The original robot crop is decoded from Assets/Reference/sonivex-ui-reference.jpg, embedded with juce_add_binary_data, and rendered in the operator panel.
- The operator uses deterministic local phrase matching against implemented parameters; preview/apply/undo changes APVTS values only. Unsupported requests are refused or marked unavailable.
- Implemented processors include three-band split EQ, noise gate, compressor, input/output gain, saturation, soft clip, reverb and delay. APVTS persists the DAW project state.
- The editor constructor now creates controls before the first resize callback. A Linux CMake/Ninja Release build produced an x86_64 Linux VST3, and 46 native smoke assertions passed, including editor rendering and the robot crop. This is not a Windows build or FL Studio compatibility claim.
- Run native/scripts/build-windows.ps1 on Windows with Visual Studio 2022 C++ tools and CMake; it builds Release, runs smoke tests, verifies the VST3 module, and packages a ZIP.

AutoTune/pitch correction, generated ad-libs, harmonies, melody/MIDI/WAV generation, advanced vocal effects, and a real preset library remain unavailable. The external license panel has no API contract in this source. See native/docs/STATUS-AND-VALIDATION.md for the full test matrix and remaining checks.
