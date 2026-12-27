# SONIVEX — Ultimate Vocal Suite

Native Windows/FL Studio VST3 development in C++ with JUCE. This is the existing SONIVEX repository, separate from Virtual Studio.

The JUCE source includes the reference-led editor, original embedded robot artwork, parameter-linked mixing controls, and implemented DSP. CMake/Ninja Release compilation and 46 native smoke assertions have been completed for Linux x86_64; that does not establish a Windows build, FL Studio load, audio quality, or production readiness.

The Windows PowerShell build script is native/scripts/build-windows.ps1. A Windows GitHub Actions run and an FL Studio host test remain outstanding. AutoTune/pitch correction, generated Ad-libs, Harmonizer, melody/MIDI/WAV generation, a real preset library, and integration to the external license panel remain pending. See native/docs/STATUS-AND-VALIDATION.md before distribution.
