# Status, blockers, and acceptance tests

## Interface revision (2026-12-26)

PluginEditor.cpp/.h now contain a reference-led native JUCE navigation and dark/amber panel layout. The unchanged reference screenshot in Assets/Reference is included through juce_add_binary_data; the editor extracts the robot crop directly from it. The previous processor/DSP implementation and APVTS parameter definitions were not rewritten in this interface update.

The interface includes custom rotary and switch drawing, nine navigation pages, a parameter-derived EQ response view, 14 APVTS slider attachments, six APVTS switch attachments, input/output meters, Portuguese operation commands, bounded history, module context, preview/apply/undo and explicit unavailable states. License wording is informational; no credentials, login flow or replacement license system is introduced.

The mascot image is loaded/cropped once when an editor is constructed. Timer-driven meter repaint is 12 Hz and restricted to the meter region. No graphics, image loading or editor callback is called from processBlock.

## Capability boundaries

- Existing attached controls: EQ, gate, compressor, input/output gains, saturation, soft clip, reverb/room, delay/time/feedback.
- Still unavailable: AutoTune, generated/recorded Ad-libs, harmonizer, melody generation, instruments, MIDI/WAV export and a real preset library. Those pages do not show fake controls.
- The operator is local phrase matching, not conversational AI. It changes only supported processor parameters and requires explicit confirmation.
- Visual layout uses the reference composition and exact robot source image, but pixel-perfect output still needs comparison in a running plugin at multiple sizes.

## Verification matrix

| Check | Result | Evidence / next step |
|---|---|---|
| Pre-change backup | PASS | backup/pre-sonivex-ui-2026-12-26-1927 preserves the exact main commit before this UI edit. |
| Source/CMake link review | PARTIAL | Binary-data target references existing JPEG and editor is linked; static inspection is not compilation. |
| Reference/mascot source | PASS (source-level) | Existing screenshot is embedded and a crop is drawn in the operator; runtime crop appearance remains unverified. |
| Linux CMake/JUCE compile | BLOCKED | This environment has no cmake or c++ compiler. |
| Windows x64 VST3 build | NOT RUN | Requires Windows x64, Visual Studio 2022 C++ tools and CMake. |
| FL Studio scan/load/resizing | NOT RUN | Requires a compiled VST3 and the host. |
| Parameter interaction and meters | NOT RUN | Attachments and peak values are wired in source; host playback verification is pending. |
| Navigation/operator preview/apply/undo | NOT RUN | Implemented in source; needs runtime UI tests. |
| GUI CPU/audio-thread safety | STATIC REVIEW ONLY | Repaint is scoped to meters; artwork is editor-side. Runtime measurements and stability checks remain. |
| AutoTune/melody/presets/ad-libs/license service | NOT IMPLEMENTED / BLOCKED | No fake feature claims; existing license-panel API contract is absent. |

Do not describe the UI as compiled or FL Studio tested until those checks run on Windows and their outputs are recorded.
