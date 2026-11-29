# Builds DolbySwitch.exe with the Visual Studio C++ tools (Build Tools are enough).
# Usage: .\build.ps1 [-Config Release|Debug] [-BuildDir <short path if the repo path is very long>]
param([ValidateSet('Release', 'Debug')][string]$Config = 'Release', [string]$BuildDir)
$ErrorActionPreference = 'Stop'

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'Visual Studio C++ build tools not found (install "Desktop development with C++").' }

# Load the x64 developer environment into this session.
$envLines = cmd /c "`"$vs\VC\Auxiliary\Build\vcvars64.bat`" >nul && set"
foreach ($line in $envLines) { if ($line -match '^([^=]+)=(.*)$') { Set-Item "env:$($Matches[1])" $Matches[2] } }

$cmake = (Get-Command cmake -ErrorAction SilentlyContinue).Source
if (-not $cmake) { $cmake = "$vs\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" }

$build = if ($BuildDir) { $BuildDir } else { Join-Path $PSScriptRoot "build\$Config" }
& $cmake -S $PSScriptRoot -B $build -G Ninja "-DCMAKE_BUILD_TYPE=$Config"
if ($LASTEXITCODE) { exit $LASTEXITCODE }
& $cmake --build $build
if ($LASTEXITCODE) { exit $LASTEXITCODE }
Write-Host "Built $build\DolbySwitch.exe"
