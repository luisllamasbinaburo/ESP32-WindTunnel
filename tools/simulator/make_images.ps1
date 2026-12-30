$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
Push-Location $root
try {
cmake -S . -B build
if ($LASTEXITCODE) {throw 'Configuration failed'}
cmake --build build --config Release
if ($LASTEXITCODE) {throw 'Build failed'}
ctest --test-dir build -C Release --output-on-failure
if ($LASTEXITCODE) {throw 'Test failed'}
$exe='build/Release/preview.exe'
if (!(Test-Path $exe)) {$exe='build/preview.exe'}
& $exe build/frames
if ($LASTEXITCODE) {throw 'Simulation failed'}
./tools/simulator/encode.ps1
} finally {Pop-Location}
