#!/usr/bin/env bash
set -e

BUILD_TYPE="Release"
CLEAN=false
CLEAN_APP=false

while [[ "$#" -gt 0 ]]; do
    case $1 in
        --clean) CLEAN=true ;;
        --clean-app) CLEAN_APP=true ;;
        --debug) BUILD_TYPE="Debug" ;;
        *) echo "Unknown parameter passed: $1"; exit 1 ;;
    esac
    shift
done

if [ "$CLEAN" = true ] && [ -d "build" ]; then
    echo "Cleaning build directory completely..."
    rm -rf build
fi

CMAKE_ARGS="-B build -S . -DCMAKE_BUILD_TYPE=$BUILD_TYPE"

if [ -n "$VCPKG_ROOT" ]; then
    echo "Using vcpkg toolchain from VCPKG_ROOT: $VCPKG_ROOT"
    CMAKE_ARGS="$CMAKE_ARGS -DCMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
fi

echo "Configuring CMake..."
cmake $CMAKE_ARGS

if [ "$CLEAN_APP" = true ]; then
    echo "Cleaning application targets (ChessEngine & ChessEngineTests)..."
    cmake --build build --config $BUILD_TYPE --target clean
fi

echo "Building ChessEngine ($BUILD_TYPE)..."
cmake --build build --config $BUILD_TYPE

echo "Build complete! Executable located at build/ChessEngine"
