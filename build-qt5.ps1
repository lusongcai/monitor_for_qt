# MonitorX3 构建脚本 - Qt 5.9.9 + MinGW

Write-Host "===================================================" -ForegroundColor Cyan
Write-Host "MonitorX3 Build Script" -ForegroundColor Cyan
Write-Host "Qt 5.9.9 + MinGW 5.3.0" -ForegroundColor Cyan
Write-Host "===================================================" -ForegroundColor Cyan
Write-Host ""

# Qt 路径配置
$QT_PATH = "D:\Qt\Qt5.9.9\5.9.9\mingw53_32"
$MINGW_PATH = "D:\Qt\Qt5.9.9\Tools\mingw530_32"

# 检查路径
if (-not (Test-Path "$QT_PATH\bin\qmake.exe")) {
    Write-Host "Error: qmake not found at $QT_PATH\bin\qmake.exe" -ForegroundColor Red
    exit 1
}

if (-not (Test-Path "$MINGW_PATH\bin\mingw32-make.exe")) {
    Write-Host "Error: mingw32-make not found at $MINGW_PATH\bin\mingw32-make.exe" -ForegroundColor Red
    exit 1
}

Write-Host "Qt Path: $QT_PATH" -ForegroundColor Green
Write-Host "MinGW Path: $MINGW_PATH" -ForegroundColor Green
Write-Host ""

# 设置环境变量
$env:PATH = "$QT_PATH\bin;$MINGW_PATH\bin;$env:PATH"

# 清理旧的构建目录
$buildDir = "build-qmake"
if (Test-Path $buildDir) {
    Write-Host "Cleaning existing build directory..." -ForegroundColor Yellow
    Remove-Item -Recurse -Force $buildDir
}

# 创建构建目录
New-Item -ItemType Directory -Path $buildDir | Out-Null
Set-Location $buildDir

# 运行 qmake
Write-Host "Running qmake..." -ForegroundColor Cyan
& "$QT_PATH\bin\qmake.exe" ..\monitorx3.pro

if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "Error: qmake failed" -ForegroundColor Red
    Set-Location ..
    exit 1
}

Write-Host "qmake completed successfully" -ForegroundColor Green
Write-Host ""

# 编译
Write-Host "Building with mingw32-make..." -ForegroundColor Cyan
& "$MINGW_PATH\bin\mingw32-make.exe" -j4

if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "Error: Build failed" -ForegroundColor Red
    Set-Location ..
    exit 1
}

Set-Location ..

Write-Host ""
Write-Host "===================================================" -ForegroundColor Green
Write-Host "Build completed successfully!" -ForegroundColor Green
Write-Host "===================================================" -ForegroundColor Green
Write-Host ""
Write-Host "Executable location: bin\monitorx3.exe" -ForegroundColor Yellow
Write-Host ""
Write-Host "To run the service:" -ForegroundColor Cyan
Write-Host "  cd bin" -ForegroundColor White
Write-Host "  .\monitorx3.exe" -ForegroundColor White
Write-Host ""
Write-Host "With custom port:" -ForegroundColor Cyan
Write-Host "  .\monitorx3.exe --port 9999" -ForegroundColor White
Write-Host ""

