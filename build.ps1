<#
.SYNOPSIS
    Build script for ChessEngine using CMake and vcpkg.
.DESCRIPTION
    Configures and builds ChessEngine in Release configuration.
#>

param(
    [string]$Configuration = "Release",
    [switch]$Clean
)

$ErrorActionPreference = "Stop"

# Terminate lingering instances if running
Get-Process -Name "*ChessEngine*" -ErrorAction SilentlyContinue | Stop-Process -Force

if ($Clean -and (Test-Path "build")) {
    Write-Host "Cleaning build directory..." -ForegroundColor Cyan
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

Write-Host "Building ChessEngine ($Configuration)..." -ForegroundColor Cyan
& $CMakePath --build build --config $Configuration

Write-Host "Build complete! Executable located at: build/$Configuration/ChessEngine.exe" -ForegroundColor Green
