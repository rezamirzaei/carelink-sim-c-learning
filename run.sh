#!/bin/bash

# CaréLink Project Build and Run Script (Pure C version)

PROJECT_DIR="/Users/rezami/CLionProjects/untitled"
BUILD_DIR="${PROJECT_DIR}/build"

# Find CMake from CLion installation or system
CMAKE="/Applications/CLion.app/Contents/bin/cmake/mac/x64/bin/cmake"
if [ ! -f "$CMAKE" ]; then
    CMAKE=$(which cmake 2>/dev/null)
fi

if [ -z "$CMAKE" ] || [ ! -f "$CMAKE" ]; then
    echo "Error: CMake not found"
    exit 1
fi

echo "Using CMake: $CMAKE"
echo ""

# Configure if needed (use Unix Makefiles for compatibility)
if [ ! -f "${BUILD_DIR}/Makefile" ]; then
    echo "=== Configuring project ==="
    "$CMAKE" -S "$PROJECT_DIR" -B "$BUILD_DIR"
    if [ $? -ne 0 ]; then
        echo "Error: CMake configuration failed"
        exit 1
    fi
fi

# Build the project
echo "=== Building project ==="
make -C "$BUILD_DIR" -j4 carelink_ui
if [ $? -ne 0 ]; then
    echo "Error: Build failed"
    exit 1
fi

echo ""
echo "=== Running carelink_ui ==="
"${BUILD_DIR}/app/carelink_ui"
