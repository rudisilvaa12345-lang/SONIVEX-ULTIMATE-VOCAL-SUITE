# Status, blockers, and acceptance tests

## Interface revision (2026-12-26)

PluginEditor.cpp/.h now contain native JUCE module navigation and reference-led dark/amber panels. The unchanged image in Assets/Reference is included through juce_add_binary_data; the editor extracts the robot crop directly from it. The processor/DSP source and APVTS parameter definitions were not rewritten for this interface update.

The interface includes custom rotary/switch drawing, nine navigation pages, a parameter-derived EQ view, 14 APVTS slider attachments, six APVTS switch attachments, input/output meters, Portuguese operation commands, bounded history, module context, preview/apply/undo and explicit unavailable states. License wording is informational; no credentials or replacement login system is introduced.

Artwork is loaded/cropped when the editor is constructed. Meter repaint is 12 Hz and restricted to its panel. No graphics, image work or editor timer runs from processBlock.

## Capability boundaries

- Existing attached controls: EQ, gate, compressor, input/output gains, saturation, soft clip, reverb/room, delay/time/feedback.
- Still unavailable: AutoTune, generated/recorded Ad-libs, harmonizer, melody generation, instruments, MIDI/WAV export and a real preset library. Their pages do not show fake controls.
- The operator is deterministic local phrase matching, not conversational AI. It only changes supported processor parameters after explicit confirmation.
- The UI follows the reference palette, panel layout and robot source image, but pixel-perfect fidelity still requires comparison in a running plugin at multiple sizes.

## Verification matrix

| Check | Result | Evidence / next step |
|---|---|---|
| Pre-change backup | PASS | backup/pre-sonivex-ui-2026-12-26-1927 preserves the exact main commit before this UI edit. |
| Source/CMake link review | PARTIAL | Binary-data target references existing JPEG; editor source is linked. Static review is not compilation. |
| Reference/mascot source | PASS (source-level) | Existing screenshot is embedded and a crop is drawn in the operator; runtime appearance remains unverified. |
| Linux CMake/JUCE compile | BLOCKED | No cmake or c++ compiler is installed in the available environment. |
| Windows x64 VST3 build | NOT RUN | Requires Windows x64, Visual Studio 2022 C++ tools and CMake. |
| FL Studio scan/load/resizing | NOT RUN | Requires compiled VST3 and the host. |
| Parameter interaction/meters | NOT RUN | Attachments and peak values are wired in source; host playback verification is pending. |
| Navigation/operator preview/apply/undo | NOT RUN | Implemented in source; needs runtime UI testing. |
| GUI CPU/audio-thread safety | STATIC REVIEW ONLY | Meter repaint is scoped; artwork is editor-side. Runtime CPU/stability checks remain. |
| AutoTune/melody/presets/ad-libs/license service | NOT IMPLEMENTED / BLOCKED | No fake feature claims; existing license-panel API contract is absent. |

Do not describe this UI as compiled or FL Studio tested until those checks run on Windows and their outputs are recorded.
