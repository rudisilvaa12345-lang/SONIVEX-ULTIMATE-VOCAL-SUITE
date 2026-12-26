# SONIVEX — native VST3 development

This is the native C++/JUCE implementation in the existing SONIVEX repository, not a web mockup and not a finished product.

## Interface work in this revision

- A reference-led black/amber JUCE interface with SONIVEX header, module navigation, responsive panel grid, custom rotary controls, neon-style buttons/toggles, an EQ response graph, meters and compact external-license status. No alternate login or licensing system is added.
- The robot is cropped directly from the original image at Assets/Reference/sonivex-ui-reference.jpg and embedded via a JUCE binary-data target. The source screenshot is unchanged; it is decoded/cropped when the editor is constructed, never on the audio thread.
- The operator has Portuguese command input, suggestions, bounded history, module context, truthful result status, parameter preview, explicit apply and undo. It changes only existing APVTS parameters. Unsupported requests are refused or clearly marked.
- Existing DSP controls remain attached: three-band EQ, gate, compressor, input/output gain, saturation, soft clip, reverb/room and delay/time/feedback. The processor engine was not replaced in this UI revision.
- AutoPitch/AutoTune, generated Ad-libs, Harmonizer, melody/export and a real preset library have navigable pages with explicit unavailable states, not decorative controls or simulated results.

The UI resizes within its declared constraints. Meter repaint is limited to the meter area at 12 Hz; artwork and drawing do not run in processBlock.

## Verification status

The available environment has no CMake or native C/C++ compiler. This source has not been compiled, opened in FL Studio or visually validated in a running plugin. See docs/STATUS-AND-VALIDATION.md. CMake pins JUCE 8.0.6 and now embeds the existing reference image. Windows build and host checks remain necessary. Review JUCE licensing before distribution.
