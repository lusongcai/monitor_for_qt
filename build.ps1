# MonitorX3 构建脚本 - PowerShell (使用 qmake)

Write-Host "===================================================" -ForegroundColor Cyan
Write-Host "MonitorX3 Build Script for Windows (qmake)" -ForegroundColor Cyan
Write-Host "===================================================" -ForegroundColor Cyan
Write-Host ""

# 常见的 Qt 安装路径
$qtPaths = @(
    "C:\Qt\6.5.0\mingw_64\bin",
    "C:\Qt\6.4.0\mingw_64\bin",
    "C:\Qt\6.3.0\mingw_64\bin",
    "C:\Qt\5.15.2\mingw81_64\bin",
    "C:\Qt\5.15.0\mingw81_64\bin",
    "C:\Qt\5.14.0\mingw73_64\bin",
    "C:\Qt\5.12.0\mingw73_64\bin"
)

# 查找 qmake
$qmakePath = $null
foreach ($path in $qtPaths) {
    if (Test-Path "$path\qmake.exe") {
        $qmakePath = "$path\qmake.exe"
        $qtBinPath = $path
        Write-Host "Found Qt at: $path" -ForegroundColor Green
        break
    }
}

if (-not $qmakePath) {
    Write-Host "Error: Qt not found in standard locations." -ForegroundColor Red
    Write-Host ""
    Write-Host "Please specify your Qt installation path:" -ForegroundColor Yellow
    Write-Host "Example: C:\Qt\6.5.0\mingw_64\bin" -ForegroundColor Yellow
    Write-Host ""
    $customPath = Read-Host "Enter Qt bin path (or press Enter to exit)"
    
    if ($customPath -and (Test-Path "$customPath\qmake.exe")) {
        $qmakePath = "$customPath\qmake.exe"
        $qtBinPath = $customPath
        Write-Host "Using Qt at: $customPath" -ForegroundColor Green
    } else {
        Write-Host "Qt not found. Exiting..." -ForegroundColor Red
        exit 1
    }
}

# 添加 Qt 到 PATH
$env:PATH = "$qtBinPath;$env:PATH"

# 创建构建目录
$buildDir = "build-qmake"
if (Test-Path $buildDir) {
    Write-Host "Cleaning existing build directory..." -ForegroundColor Yellow
    Remove-Item -Recurse -Force $buildDir
}

New-Item -ItemType Directory -Path $buildDir | Out-Null
Set-Location $buildDir

# 运行 qmake
Write-Host ""
Write-Host "Running qmake..." -ForegroundColor Cyan
& $qmakePath ..\monitorx3.pro

if ($LASTEXITCODE -ne 0) {
    Write-Host "Error: qmake failed" -ForegroundColor Red
    Set-Location ..
    exit 1
}

# 编译
Write-Host ""
Write-Host "Building..." -ForegroundColor Cyan

# 检查是否有 mingw32-make 或 make
$makeTool = $null
if (Test-Path "$qtBinPath\mingw32-make.exe") {
    $makeTool = "$qtBinPath\mingw32-make.exe"
} elseif (Get-Command "mingw32-make" -ErrorAction SilentlyContinue) {
    $makeTool = "mingw32-make"
} elseif (Get-Command "make" -ErrorAction SilentlyContinue) {
    $makeTool = "make"
} else {
    Write-Host "Error: No make tool found (mingw32-make or make)" -ForegroundColor Red
    Set-Location ..
    exit 1
}

Write-Host "Using make tool: $makeTool" -ForegroundColor Green
& $makeTool -j4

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
Write-Host "Executable: bin\monitorx3.exe" -ForegroundColor Green
Write-Host "===================================================" -ForegroundColor Green
Write-Host ""
Write-Host "To run:" -ForegroundColor Yellow
Write-Host "  cd bin" -ForegroundColor Yellow
Write-Host "  .\monitorx3.exe" -ForegroundColor Yellow
Write-Host ""
Write-Host "Or with custom port:" -ForegroundColor Yellow
Write-Host "  .\monitorx3.exe --port 9999" -ForegroundColor Yellow

