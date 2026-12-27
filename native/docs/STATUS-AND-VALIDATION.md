# Status, blockers, and acceptance tests

## Verified source state (2026-12-26)

A headless JUCE test exposed a real editor crash: the constructor resized the window before creating its toggles, and resized() dereferenced null controls. Initial sizing now happens after all controls and navigation widgets exist. The editor then opened, painted offscreen, rendered the embedded robot crop, exposed all 14 sliders and six switches, propagated control changes to APVTS, and survived minimum and maximum size changes in the Linux test run.

CMake enables C and C++. The prior CXX-only project failed generation with CMAKE_C_COMPILE_OBJECT unset; declaring both languages fixed configuration and generated the JUCE/VST3 targets.

## Implemented DSP and limitations

- Smoke-tested: three-band split EQ, noise gate, compressor, saturation curve, soft clipper, delay, reverb, input/output gain, mono/stereo signal paths, and APVTS state save/restore.
- Test coverage exercises 44.1, 48, 88.2 and 96 kHz and block sizes 1, 32, 128 and 1024; processed output is checked for finite values. This is not a formal CPU, allocator, denormal, audio-quality, or long-duration stress test.
- State is stored in the DAW project through APVTS. There is no usable preset catalog: the program API returns one program while selection/name methods are placeholders. The Teto operator phrase is a generic parameter recipe, not an official artist preset or voice model.
- Not implemented: pitch detection/correction, AutoTune/AutoPitch, Retune Speed, Humanize, Flex Tune, formant, de-esser, multiband compressor, limiter, exciter, stereo width, doubler, chorus, flanger, phaser, pitch shifter, vocal enhancer, generated/recorded ad-libs, melody/harmony/counter-melody/instrument generation, and MIDI/WAV export.
- No licensing endpoint or API contract exists in this repository. The external license panel is not connected; no local keys, admin password, trial, or invented expiration behavior was added.

## Validation matrix

| Check | Result | Evidence / limitation |
|---|---|---|
| Existing UI backup | PASS | backup/pre-sonivex-ui-2026-12-26-1927 remains at the pre-UI commit. |
| CMake configure | PASS (Linux) | CMake 3.31.6, GCC 15.2, JUCE 8.0.6; C and CXX both enabled. |
| Release VST3 compile | PASS (Linux x86_64 only) | SONIVEX.vst3/Contents/x86_64-linux/SONIVEX.so, ELF 64-bit; not a Windows binary. |
| Native smoke tests | PASS | ctest 1/1; 46 assertions including DSP, parameter state, UI creation/render, robot, attachments, resize and variable rates/buffers. |
| Embedded reference artwork | PASS (build/render) | Original 1920×1070 JPEG compiled as JUCE binary data; 130×150 robot crop appears in offscreen editor render. |
| Windows x64 build | NOT RUN | No Windows/Visual Studio host here. A Windows runner workflow still needs to be added and executed in GitHub Actions. |
| FL Studio load, host automation, audio quality, CPU/long sessions | NOT RUN | Requires Windows and FL Studio; no DAW test is claimed. |
| Preset library, AutoTune, advanced effects, license integration | NOT IMPLEMENTED / BLOCKED | Listed above; no simulated capability. |

## Windows build script

Run native/scripts/build-windows.ps1 in PowerShell from a Git checkout on Windows with CMake and the Visual Studio 2022 C++ workload. It configures x64, builds Release, runs the smoke tests, verifies the actual VST3 module, and packages native/build/SONIVEX-Windows-x64-VST3.zip. This recipe has not yet been run on Windows and is not evidence of a Windows artifact.

## Manual FL Studio acceptance

Install the extracted SONIVEX.vst3 bundle under %CommonProgramFiles%\VST3 (normally C:\Program Files\Common Files\VST3), rescan in FL Studio, insert SONIVEX on a vocal mixer channel, open and close the editor, exercise controls and host automation, save/reopen the project, and listen for clicks, clipping, imbalance, unexpected gain, and latency at common sample rates/buffers. No FL Studio test is claimed.
