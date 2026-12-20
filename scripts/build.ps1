<#
.SYNOPSIS
  Configure + build clipshot with CMake + MSVC, locating Visual Studio via
  vswhere so no Developer Prompt / PATH setup is required.

.DESCRIPTION
  This is the project's local verify standard (see .dev-factory/quality.contract.json):
    build.ps1            -> fast verify  (configure + Release build)
    build.ps1 -Tests     -> full verify  (also build + run unit tests)
#>
[CmdletBinding()]
param(
  [switch]$Tests,
  [string]$Config = "Release"
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot   # scripts\ -> project root

function Find-CMake {
  $cmd = Get-Command cmake -ErrorAction SilentlyContinue
  if ($cmd) { return $cmd.Source }
  $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
  if (Test-Path $vswhere) {
    # Without -products *, vswhere skips standalone Build Tools installs.
    $vsRoots = & $vswhere -all -prerelease -products * -property installationPath
    foreach ($vs in $vsRoots) {
      $cm = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
      if (Test-Path $cm) { return $cm }
    }
  }
  throw "cmake not found (neither on PATH nor in a Visual Studio install)."
}

$cmake = Find-CMake
$buildDir = Join-Path $root 'build'
Write-Host "[build] cmake: $cmake"

& $cmake -S $root -B $buildDir -A x64
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed (exit $LASTEXITCODE)." }

& $cmake --build $buildDir --config $Config
if ($LASTEXITCODE -ne 0) { throw "Build failed (exit $LASTEXITCODE)." }

$exe = Join-Path $buildDir "$Config\clipshot.exe"
if (-not (Test-Path $exe)) { throw "Build reported success but clipshot.exe is missing." }
Write-Host "[build] OK: $exe"

if ($Tests) {
  & $cmake --build $buildDir --config $Config --target clipshot_tests
  if ($LASTEXITCODE -ne 0) { throw "Test build failed (exit $LASTEXITCODE)." }

  $ctest = Join-Path (Split-Path $cmake) 'ctest.exe'
  if (Test-Path $ctest) {
    & $ctest --test-dir $buildDir -C $Config --output-on-failure
  } else {
    & (Join-Path $buildDir "$Config\clipshot_tests.exe")
  }
  if ($LASTEXITCODE -ne 0) { throw "Tests failed (exit $LASTEXITCODE)." }
  Write-Host "[build] Tests passed."
}
