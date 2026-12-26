# Status, blockers, and acceptance tests

## Current state (2026-12-26)

**Source increment published; compilation has not been verified.** `main` now has a parameterized native processor, a deterministic mix chain, host state serialization, peak meters, and a JUCE editor with command preview/apply/undo. The existing reference image is unchanged. A backup branch `backup/pre-sonivex-core-2026-12-26` preserves the pre-increment commit `e5e2b16c04e538487bcc6e0a8aa025bdc64959f1`. The implementation commit is `ec20a665f64d5fa90c5ccb8e361133481ed6b701`; a follow-up commit updates the controls and validation record.

The source-level mix processors are EQ (three one-pole split bands), gate, compressor, saturator, feedback delay, JUCE reverb, output gain and soft clipper. These algorithms are not yet validated for sound quality, dynamics behavior, automation edge cases, CPU, latency, or host stability. The operator is a local phrase matcher, not an AI model; it can preview/apply/undo only the implemented parameters.

## Still missing

- **AutoTune:** no pitch detector, note tracking, scale correction, retune, flex, humanize, or formant DSP.
- **Mixing Studio:** no de-esser, multiband, exciter, chorus, flanger, phaser, stereo width, doubler, pitch shifter, or dedicated vocal enhancer.
- **Melody Generator:** no instrument/samples, generation, note editor, harmony/arpeggio/bass creation, MIDI or WAV export.
- **Presets/ad-libs:** no expandable library, audio previews, favorites, or generated/recorded ad-lib content. The local operator's genre-inspired example is not official and is not an artist voice/preset.
- **Robot/interface:** the current editor is dark/amber and organized around implemented mix panels, but does not reproduce the screenshot pixel-for-pixel and has no embedded mascot artwork. The supplied reference image remains preserved in `Assets/Reference/`.
- **Licensing:** no existing panel API contract, Gmail login contract, or validation/revocation contract is present in the repository. No replacement authentication or licensing system has been created.
- **Distribution:** no Windows VST3 binary or installer exists. JUCE licensing must be reviewed for the intended distribution.

## Environment and tests

| Check | Result | Evidence / next step |
|---|---|---|
| Repository backup | PASS | Backup branch points to original `e5e2b16c04e538487bcc6e0a8aa025bdc64959f1`. |
| Static source review | PARTIAL | Source/CMake and declared feature boundaries reviewed; this is not a compiler test. |
| Linux CMake/JUCE compile | BLOCKED | Attempted from downloaded `main`; `cmake` and `c++` are unavailable in the execution environment. |
| Windows x64 VST3 build | NOT RUN | Requires Windows x64, Visual Studio 2022 C++ tools and CMake. |
| FL Studio discovery/load/project reopen | NOT RUN | Requires a compiled VST3 on Windows and a licensed host. |
| DSP listening/accuracy/latency/CPU | NOT RUN | Mix-chain code exists; objective and listening tests remain mandatory. |
| Operator phrase/action/undo tests | NOT RUN | Deterministic local parser exists; needs executable UI verification. |
| AutoTune, melody, MIDI/WAV | NOT IMPLEMENTED | No pass claim. |
| Existing license panel auth/revocation | BLOCKED | API/SDK contract not present. |
| Exact reference/mascot match | NOT IMPLEMENTED | Screenshot preserved; no separately usable mascot source asset. |

Do not advertise the current source as a finished plugin. A PASS requires the build artifact/version, test environment, steps, and observed result.
