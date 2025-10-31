#!/usr/bin/env bash

# Default build type
BUILD_TYPE=${1:-debug}

# Normalize case
BUILD_TYPE_LOWER=$(echo "$BUILD_TYPE" | tr '[:upper:]' '[:lower:]')

# Pick build folder
if [ "$BUILD_TYPE_LOWER" = "debug" ]; then
    BUILD_DIR="build-debug"
    CMAKE_BUILD_TYPE="Debug"
elif [ "$BUILD_TYPE_LOWER" = "release" ]; then
    BUILD_DIR="build-release"
    CMAKE_BUILD_TYPE="Release"
else
    echo "Unknown build type: $BUILD_TYPE"
    echo "Usage: $0 [debug|release]"
    exit 1
fi

# Run CMake configure + build
echo "=== Building in $BUILD_DIR ($CMAKE_BUILD_TYPE mode) ==="
cmake -B "$BUILD_DIR" \
      -DCMAKE_BUILD_TYPE="$CMAKE_BUILD_TYPE" \
      -DCMAKE_C_COMPILER=clang \
      -DCMAKE_CXX_COMPILER=clang++ \
      -DCMAKE_CXX_FLAGS="-stdlib=libc++" || exit 1

cmake --build "$BUILD_DIR" || exit 1

echo "✅ Done! Built in $BUILD_DIR"

