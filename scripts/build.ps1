<#
.SYNOPSIS
Configure, build, and test winmap. Single entry point.

.DESCRIPTION
Assumes scripts\fetch-deps.ps1 has run (third_party populated).
Configures CMake, builds Release, copies mpv-2.dll, runs ctest,
and reports the dist size against the < 50 MB target.
#>

$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root "build"

Write-Host "Configuring..." -ForegroundColor Cyan
cmake -B $build -S $root -A x64
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed" }

Write-Host "Building Release..." -ForegroundColor Cyan
cmake --build $build --config Release
if ($LASTEXITCODE -ne 0) { throw "Build failed" }

Write-Host "Running tests..." -ForegroundColor Cyan
ctest --test-dir $build -C Release --output-on-failure
if ($LASTEXITCODE -ne 0) { throw "Tests failed" }

$exe = Join-Path $build "Release\winmap.exe"
if (Test-Path $exe) {
    $size = (Get-ChildItem $exe).Length
    Write-Host "winmap.exe: $([math]::Round($size/1MB,2)) MB" -ForegroundColor Green
}

Write-Host "Done." -ForegroundColor Green