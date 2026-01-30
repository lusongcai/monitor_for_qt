@echo off
REM MonitorX3 构建脚本 - Windows

echo ===================================================
echo MonitorX3 Build Script for Windows
echo ===================================================

REM 检查 CMake
where cmake >nul 2>nul
if %ERRORLEVEL% NEQ 0 (
    echo Error: CMake not found. Please install CMake 3.16+
    exit /b 1
)

REM 创建构建目录
set BUILD_DIR=build-windows
if exist %BUILD_DIR% (
    echo Cleaning existing build directory...
    rmdir /s /q %BUILD_DIR%
)

mkdir %BUILD_DIR%
cd %BUILD_DIR%

REM CMake 配置
echo Configuring with CMake...
cmake .. -G "Visual Studio 16 2019" -A x64

REM 编译
echo Building...
cmake --build . --config Release

echo ===================================================
echo Build completed successfully!
echo Executable: %BUILD_DIR%\Release\monitorx3.exe
echo ===================================================
echo.
echo To run:
echo   cd %BUILD_DIR%\Release
echo   monitorx3.exe

cd ..

