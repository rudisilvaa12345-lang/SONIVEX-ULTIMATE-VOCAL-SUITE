# SONIVEX — Native VST3 foundation

This directory is the native C++/JUCE work area **inside the existing SONIVEX repository**. It is not a Zite web app and it is not a finished product.

## Honest current status

The only processor implemented here is a transparent audio pass-through shell. It has no product UI, no AutoTune, no effects, no presets, no command operator, no licensing client, no melody generator, and no MIDI/WAV export. It establishes an intended JUCE/CMake plugin boundary for later work; the build has not been verified, and this shell must not be advertised as SONIVEX functionality.

The Zite workspace currently contains its web-workspace scaffolding and shared web components, but no SONIVEX application source, no native plugin source, and no licensing-panel implementation or API contract. Those existing files are left unchanged. See [status and validation](docs/STATUS-AND-VALIDATION.md) and the [baseline record](docs/BASELINE.md).

## Layout

- `CMakeLists.txt` — isolated native CMake project; JUCE 8.0.6 is fetched only when configuring a native build.
- `Source/PluginProcessor.*` — minimal VST3 audio processor shell with matched mono/stereo buses and no GUI or DSP controls.
- `scripts/build-windows.ps1` — Windows x64 configure/build commands; not run in this Zite environment.
- `docs/ARCHITECTURE.md` — proposed system boundaries and real-time safety rules.
- `docs/STATUS-AND-VALIDATION.md` — known blockers and the acceptance test matrix.
- `Assets/Reference/` — place for the supplied reference image and future properly licensed/owned assets.

## Native build (not executed here)

On Windows, install Visual Studio 2022 with the Desktop development with C++ workload and CMake, then run PowerShell from the repository root:

```powershell
.\native\scripts\build-windows.ps1
```

The first configure fetches JUCE 8.0.6 from its upstream Git repository. This is not a tested build, and a successful compile would produce only the transparent shell described above—not the requested production plugin. JUCE licensing must be reviewed for the intended distribution before release.

Do not install or distribute the shell as a completed SONIVEX plugin. The VST3, UI, DSP, licensing integration, assets, and host validation remain outstanding.
