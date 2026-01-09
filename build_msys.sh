#!/usr/bin/env bash

set -e

BUILD_DIR="build/msys"
CMAKE_GENERATOR="Ninja"

export CC=gcc
export CXX=g++

echo "==== Running CMake ===="
cmake -G "${CMAKE_GENERATOR}" \
  -DCMAKE_VERBOSE_MAKEFILE=ON \
  -DCMAKE_BUILD_TYPE="${1:-Debug}" \
  --debug-find \
  -S . \
  -B "${BUILD_DIR}"

echo "==== Building ===="
cmake --build "${BUILD_DIR}" -j$(nproc)

echo "==== Build finished ===="
echo "Built into ${BUILD_DIR}"
