#!/bin/bash

# MonitorX3 构建脚本 - Linux

set -e

echo "==================================================="
echo "MonitorX3 Build Script for Linux"
echo "==================================================="

# 检查 Qt
if ! command -v qmake &> /dev/null; then
    echo "Error: Qt not found. Please install Qt 5.15+ or Qt 6.x"
    exit 1
fi

# 创建构建目录
BUILD_DIR="build-linux"
if [ -d "$BUILD_DIR" ]; then
    echo "Cleaning existing build directory..."
    rm -rf "$BUILD_DIR"
fi

mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

# CMake 配置
echo "Configuring with CMake..."
cmake .. -DCMAKE_BUILD_TYPE=Release

# 编译
echo "Building..."
make -j$(nproc)

echo "==================================================="
echo "Build completed successfully!"
echo "Executable: $BUILD_DIR/monitorx3"
echo "==================================================="
echo ""
echo "To run:"
echo "  cd $BUILD_DIR"
echo "  ./monitorx3"

