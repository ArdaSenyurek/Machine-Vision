#!/usr/bin/env bash
set -euo pipefail

# ============================
# Usage:
#   ./builder.sh [debug|release] [--clang|-c]
# ============================

# Default build type
BUILD_TYPE=${1:-debug}
USE_CLANG=false

# Check for optional second arg
if [[ "${2:-}" == "--clang" || "${2:-}" == "-c" ]]; then
    USE_CLANG=true
fi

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
    echo "Usage: $0 [debug|release] [--clang|-c]"
    exit 1
fi

# Compiler setup
if $USE_CLANG; then
    echo "🔧 Using Clang toolchain"
    CMAKE_COMPILER_FLAGS="-DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS=-stdlib=libc++"
else
    echo "🔧 Using GCC toolchain"
    CMAKE_COMPILER_FLAGS=""
fi

# Run CMake configure + build
echo "=== Building in $BUILD_DIR ($CMAKE_BUILD_TYPE mode) ==="
cmake -B "$BUILD_DIR" -S . \
      -DCMAKE_BUILD_TYPE="$CMAKE_BUILD_TYPE" \
      $CMAKE_COMPILER_FLAGS

cmake --build "$BUILD_DIR" --parallel "$(nproc)"

echo "✅ Done! Built in $BUILD_DIR"