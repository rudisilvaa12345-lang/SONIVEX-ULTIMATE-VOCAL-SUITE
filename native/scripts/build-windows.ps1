$ErrorActionPreference = 'Stop'

$nativeDir = Split-Path -Parent $PSScriptRoot
$buildDir = Join-Path $nativeDir 'build'

cmake -S $nativeDir -B $buildDir `
  -G 'Visual Studio 17 2022' -A x64 `
  -DSONIVEX_FETCH_JUCE=ON

cmake --build $buildDir --config Release --target SONIVEXPlugin_VST3

Write-Host ''
Write-Host 'Native shell build finished. This is only a transparent pass-through shell, not the SONIVEX product.'
Write-Host 'Inspect the build output before installing; no FL Studio validation is performed by this script.'
