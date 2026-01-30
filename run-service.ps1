# MonitorX3 启动脚本

Write-Host "===================================================" -ForegroundColor Cyan
Write-Host "Starting MonitorX3 Service" -ForegroundColor Cyan
Write-Host "===================================================" -ForegroundColor Cyan
Write-Host ""

# 设置 Qt 路径
$env:PATH = "D:\Qt\Qt5.9.9\5.9.9\mingw53_32\bin;D:\Qt\Qt5.9.9\Tools\mingw530_32\bin;$env:PATH"

# 进入 bin 目录
Set-Location "h:/code/monitorx3/bin"

Write-Host "Starting service on port 8888..." -ForegroundColor Yellow
Write-Host "Press Ctrl+C to stop" -ForegroundColor Yellow
Write-Host ""

# 启动服务（前台运行）
& ".\monitorx3.exe" --port 8888

