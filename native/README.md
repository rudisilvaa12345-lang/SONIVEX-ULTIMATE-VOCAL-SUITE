# SONIVEX — native VST3 development

This directory is the native C++/JUCE implementation **inside the existing SONIVEX repository**. It is not a Zite web app and is not a completed product.

## Implemented in source (not yet compiled here)

- Host parameters and project-state persistence for three-band EQ, input/output gain, noise gate, compressor, saturation, soft clipping, feedback delay, and JUCE reverb.
- Mono/stereo audio routing and input/output peak meters. DSP work is in the audio callback; storage allocation is prepared outside that callback.
- A native dark/amber editor with a command field, history, deterministic Portuguese command parsing, parameter preview, explicit apply, undo, and example commands. Supported commands operate on existing mix parameters; unsupported AutoTune/melody actions are rejected without changes. A genre-inspired batch is explicitly not an official artist preset.

This is an initial working source increment, not a claim of verified audio quality or stability. In particular, the simple gate, compressor, three-band filter, delay, reverb, and saturation need listening tests, parameter tuning, and performance measurements in the intended host.

## Not implemented

No pitch tracking or correction, formant processing, de-esser, multiband processing, exciter, chorus/flanger/phaser/doubler/stereo width, instrument/sampler, melody/harmony/arpeggio/bass generator, MIDI/WAV export, expandable preset/ad-lib library, robot mascot artwork or AI operator, or external licensing-panel integration is included. The supplied reference remains preserved in `Assets/Reference/`. Exact mascot reproduction requires a usable source asset; this code does not redraw or substitute a different character.

## Build attempt and Windows build

A Linux build was attempted from the published source but could not start: this environment has no CMake or C/C++ compiler. No compile result is available. On a Windows x64 host, install Visual Studio 2022 with its Desktop development with C++ workload and CMake, then run from the repository root:

```powershell
.\native\scripts\build-windows.ps1
```

The script configures the VST3 with JUCE 8.0.6; a successful compile must still be followed by FL Studio scan, load, session-reopen, audio, latency, CPU, and stability tests. Review JUCE's applicable licensing terms before distribution.
