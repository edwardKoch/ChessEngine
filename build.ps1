<#
.SYNOPSIS
    Build script for ChessEngine using CMake and vcpkg.
.DESCRIPTION
    Configures and builds ChessEngine in Release configuration.
#>

param(
    [string]$Configuration = "Release",
    [switch]$Clean,
    [switch]$CleanApp
)

$ErrorActionPreference = "Stop"

# Terminate lingering instances if running
Get-Process -Name "*ChessEngine*" -ErrorAction SilentlyContinue | Stop-Process -Force

if ($Clean -and (Test-Path "build")) {
    Write-Host "Cleaning build directory completely..." -ForegroundColor Cyan
    Remove-Item -LiteralPath "build" -Recurse -Force
}

# Locate MSVC CMake
$CMakePath = "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if (-not (Test-Path $CMakePath)) {
    $CMakePath = "cmake"
}

# Check for vcpkg toolchain if VCPKG_ROOT environment variable is set
$CMakeArgs = @("-B", "build", "-S", ".", "-DCMAKE_BUILD_TYPE=$Configuration")
if ($env:VCPKG_ROOT) {
    $ToolchainPath = "$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
    Write-Host "Using vcpkg toolchain from VCPKG_ROOT: $ToolchainPath" -ForegroundColor Green
    $CMakeArgs += "-DCMAKE_TOOLCHAIN_FILE=$ToolchainPath"
} elseif (Test-Path "C:/vcpkg/scripts/buildsystems/vcpkg.cmake") {
    $ToolchainPath = "C:/vcpkg/scripts/buildsystems/vcpkg.cmake"
    Write-Host "Using vcpkg toolchain from C:/vcpkg: $ToolchainPath" -ForegroundColor Green
    $CMakeArgs += "-DCMAKE_TOOLCHAIN_FILE=$ToolchainPath"
} else {
    Write-Warning "VCPKG_ROOT not found. CMake will attempt to find SFML on system paths or via Visual Studio."
}

Write-Host "Configuring CMake..." -ForegroundColor Cyan
& $CMakePath @CMakeArgs
if ($LASTEXITCODE -ne 0) { Write-Error "CMake configuration failed with exit code $LASTEXITCODE"; exit $LASTEXITCODE }

if ($CleanApp) {
    Write-Host "Cleaning application targets (ChessEngine & ChessEngineTests)..." -ForegroundColor Cyan
    if (Test-Path "build/ChessEngine.dir") { Remove-Item -LiteralPath "build/ChessEngine.dir" -Recurse -Force -ErrorAction SilentlyContinue }
    if (Test-Path "build/ChessEngineTests.dir") { Remove-Item -LiteralPath "build/ChessEngineTests.dir" -Recurse -Force -ErrorAction SilentlyContinue }
    if (Test-Path "build/Release/ChessEngine.exe") { Remove-Item -LiteralPath "build/Release/ChessEngine.exe" -Force -ErrorAction SilentlyContinue }
    if (Test-Path "build/Release/ChessEngineTests.exe") { Remove-Item -LiteralPath "build/Release/ChessEngineTests.exe" -Force -ErrorAction SilentlyContinue }
}

Write-Host "Building ChessEngine ($Configuration)..." -ForegroundColor Cyan
& $CMakePath --build build --config $Configuration
if ($LASTEXITCODE -ne 0) { Write-Error "Build failed with exit code $LASTEXITCODE"; exit $LASTEXITCODE }

Write-Host "Build complete! Executable located at: build/$Configuration/ChessEngine.exe" -ForegroundColor Green
