# 简单的端口测试

Write-Host "Testing if port 8888 is listening..." -ForegroundColor Yellow

try {
    $client = New-Object System.Net.Sockets.TcpClient
    $client.Connect("localhost", 8888)
    Write-Host "Port 8888 is OPEN - Service is listening" -ForegroundColor Green
    $client.Close()
} catch {
    Write-Host "Port 8888 is CLOSED - Service is NOT running" -ForegroundColor Red
    Write-Host "Error: $($_.Exception.Message)" -ForegroundColor Red
}

