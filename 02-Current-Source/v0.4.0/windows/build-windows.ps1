[CmdletBinding()]
param(
    [ValidateSet("Debug", "Release")]
    [string]$Configuration = "Release",
    [string]$BuildDirectory = (Join-Path $PSScriptRoot "build")
)

$ErrorActionPreference = "Stop"
$source = $PSScriptRoot
$build = [System.IO.Path]::GetFullPath($BuildDirectory)
$package = Join-Path $build "package"

cmake --version
if ($LASTEXITCODE -ne 0) { throw "CMake is required." }

cmake -S $source -B $build -A x64 -DBUILD_TESTING=ON
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed." }

cmake --build $build --config $Configuration --parallel
if ($LASTEXITCODE -ne 0) { throw "Windows game build failed." }

ctest --test-dir $build -C $Configuration --output-on-failure
if ($LASTEXITCODE -ne 0) { throw "One or more tests failed." }

if (Test-Path $package) { Remove-Item -Recurse -Force $package }
cmake --install $build --config $Configuration --prefix $package
if ($LASTEXITCODE -ne 0) { throw "Windows package install failed." }

Write-Host ""
Write-Host "Potreby Windows build and tests completed."
Write-Host "Executable: $package\Potreby.exe"
