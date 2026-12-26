# Status, blockers, and acceptance tests

## Current state (2026-12-26)

**Not a completed plugin. No VST3 has been compiled or tested.** The repository had no SONIVEX app/source, native C++ code, licensing service implementation, or license API contract. It has Zite workspace scaffolding, shared web components, and npm dependencies for the web workspace. Those files are not native audio dependencies.

The added `native/` folder is a foundation only. Its processor is an empty transparent audio/MIDI shell with no editor, parameters, audio correction, effects, presets, operator, license checks, melody generator, or export. It must not be described as production-ready, installed as a useful plugin, or used to claim any requested feature passed testing.

## External dependencies and missing inputs

- **Windows build/test host:** a Windows x64 machine with Visual Studio 2022 C++ workload and CMake is required. This Zite workspace cannot produce or validate the Windows VST3 binary or run FL Studio.
- **GitHub repository:** the requested public project repository is `https://github.com/rudisilvaa12345-lang/SONIVEX-ULTIMATE-VOCAL-SUITE`. It is separate from the Zite-managed Git `origin` (`https://zite.code.storage/zite-proj-965558-eccf1a3bd1f275de.git`); do not replace or redirect the Zite origin.
- **Licensing:** there is no existing panel implementation or API contract in these files. The connected GitHub account does not establish a license-panel endpoint. Do not create an alternative licensing/authentication system. Obtain the existing panel's documented login, validation, revocation, session, and token contract before integrating.
- **Visual mascot:** the supplied full-screen image is a reference, but the repository contains no separate high-resolution/layered mascot asset. Exact character reproduction cannot be guaranteed from the small embedded robot in the screenshot alone.
- **Piano/sample content:** no instrument samples or redistribution permissions are present. Do not bundle commercial recordings or unauthorized voice samples.
- **JUCE terms:** JUCE is pinned to upstream tag 8.0.6 in the native CMake project and fetched only at native configure time. Review the applicable JUCE licensing requirements before distribution.

## Required test matrix — all pending

| Area | Acceptance check | Current result |
|---|---|---|
| Windows compilation | Release x64 VST3 builds reproducibly with pinned JUCE and clean checkout | NOT RUN |
| FL Studio discovery | Install to standard VST3 path, rescan, load, reopen project | NOT RUN |
| Host audio | Mono/stereo routing, transport, sample rates, variable buffers, no clicks/crashes | NOT RUN |
| Login | Gmail + password works through the existing panel's real contract | BLOCKED: contract unavailable |
| License/revocation | Active access works; revoked buyer loses access on required next validation | BLOCKED: contract unavailable |
| AutoTune | Tracking accuracy, retune/humanize/flex/formant behavior, latency and vocal A/B | NOT IMPLEMENTED |
| Mixing Studio | Each processor changes audio, stable reordering, bypass, saved state, CPU | NOT IMPLEMENTED |
| Presets/ad-libs | Distinct parameter snapshots, search/favorite/edit/duplicate/apply | NOT IMPLEMENTED |
| Robot/operator | Portuguese intent tests only trigger implemented actions; preview/apply/undo verified | NOT IMPLEMENTED |
| Melody generator | Key/scale correctness, three distinct seeded variations, note editing/playback | NOT IMPLEMENTED |
| MIDI/WAV export | Import MIDI into FL Studio; WAV length/sample-rate/level verified | NOT IMPLEMENTED |
| Performance | CPU measured under fixed session, no unbounded allocations, glitches or host instability | NOT RUN |
| UI/mascot | Reference comparison at practical plugin sizes; exact mascot asset and rights verified | BLOCKED: source asset unavailable |

No result may be changed to PASS without recorded test environment, version/build artifact, steps, and observed outcome.
