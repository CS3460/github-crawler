#!/usr/bin/env bash
set -e

BUILD_DIR="build"
BUILD_TYPE="Release"

mkdir -p "$BUILD_DIR"

cmake -S . -B "$BUILD_DIR" \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DCMAKE_CXX_COMPILER=clang++

# Build using all available CPU cores
cmake --build "$BUILD_DIR" --parallel

# Run automated test suite
ctest --test-dir "$BUILD_DIR" --output-on-failure

echo ""
echo "=== Build & Tests Complete ==="
echo "Run target with: ./${BUILD_DIR}/github_crawler"
echo "Re-run tests with: ctest --test-dir ${BUILD_DIR} --output-on-failure"
