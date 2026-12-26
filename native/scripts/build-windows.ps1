$ErrorActionPreference = 'Stop'

$nativeDir = Split-Path -Parent $PSScriptRoot
$buildDir = Join-Path $nativeDir 'build'

cmake -S $nativeDir -B $buildDir `
  -G 'Visual Studio 17 2022' -A x64 `
  -DSONIVEX_FETCH_JUCE=ON

cmake --build $buildDir --config Release --target SONIVEXPlugin_VST3

Write-Host ''
Write-Host 'VST3 target compiled. This does not establish FL Studio compatibility, audio quality, or production readiness.'
Write-Host 'Run the Windows/FL Studio validation matrix in native/docs/STATUS-AND-VALIDATION.md before distribution.'
