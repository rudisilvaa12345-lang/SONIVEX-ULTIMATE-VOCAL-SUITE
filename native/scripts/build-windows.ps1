$ErrorActionPreference = 'Stop'

$nativeDir = Split-Path -Parent $PSScriptRoot
$buildDir = Join-Path $nativeDir 'build'
$parallelism = [Environment]::ProcessorCount

cmake -S $nativeDir -B $buildDir -G 'Visual Studio 17 2022' -A x64 -DSONIVEX_FETCH_JUCE=ON -DSONIVEX_BUILD_TESTS=ON
if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed.' }

cmake --build $buildDir --config Release --target SONIVEXPlugin_VST3 --parallel $parallelism
if ($LASTEXITCODE -ne 0) { throw 'Release VST3 build failed.' }

cmake --build $buildDir --config Release --target SONIVEXNativeTests --parallel $parallelism
if ($LASTEXITCODE -ne 0) { throw 'Native smoke-test build failed.' }

ctest --test-dir $buildDir -C Release --output-on-failure
if ($LASTEXITCODE -ne 0) { throw 'Native smoke tests failed.' }

$bundle = Get-ChildItem -Path $buildDir -Directory -Filter 'SONIVEX.vst3' -Recurse | Select-Object -First 1
if ($null -eq $bundle) { throw 'The JUCE VST3 bundle was not generated.' }
$binary = Get-ChildItem -Path $bundle.FullName -File -Recurse | Where-Object { $_.Name -eq 'SONIVEX.vst3' } | Select-Object -First 1
if ($null -eq $binary) { throw 'The Windows VST3 module is missing from the bundle.' }

$packageDir = Join-Path $buildDir 'package'
if (Test-Path $packageDir) { Remove-Item $packageDir -Recurse -Force }
New-Item -ItemType Directory -Path $packageDir | Out-Null
Copy-Item -Path $bundle.FullName -Destination $packageDir -Recurse
$archive = Join-Path $buildDir 'SONIVEX-Windows-x64-VST3.zip'
if (Test-Path $archive) { Remove-Item $archive -Force }
Compress-Archive -Path (Join-Path $packageDir $bundle.Name) -DestinationPath $archive -CompressionLevel Optimal

Write-Host "Verified VST3 module: $($binary.FullName)"
Write-Host "Installable VST3 bundle ZIP: $archive"
Get-FileHash -Algorithm SHA256 $binary.FullName
Get-FileHash -Algorithm SHA256 $archive
Write-Host 'This validates the Windows build and native smoke tests only; FL Studio loading still requires a host test.'
