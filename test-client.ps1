# MonitorX3 测试脚本

Write-Host "===================================================" -ForegroundColor Cyan
Write-Host "MonitorX3 Test Client" -ForegroundColor Cyan
Write-Host "===================================================" -ForegroundColor Cyan
Write-Host ""

try {
    # 连接到服务器
    Write-Host "Connecting to localhost:8888..." -ForegroundColor Yellow
    $client = New-Object System.Net.Sockets.TcpClient
    $client.Connect("localhost", 8888)
    Write-Host "Connected!" -ForegroundColor Green
    
    $stream = $client.GetStream()
    $writer = New-Object System.IO.StreamWriter($stream)
    $writer.AutoFlush = $true
    $reader = New-Object System.IO.StreamReader($stream)
    
    # 测试 1: device.list
    Write-Host ""
    Write-Host "Test 1: device.list" -ForegroundColor Cyan
    $command = '{"command":"device.list","params":{}}'
    Write-Host "Sending: $command" -ForegroundColor Yellow
    $writer.WriteLine($command)
    
    Start-Sleep -Milliseconds 1000
    
    if ($stream.DataAvailable) {
        $response = $reader.ReadLine()
        Write-Host "Response: $response" -ForegroundColor Green
    } else {
        Write-Host "No response received" -ForegroundColor Red
    }
    
    # 测试 2: device.open
    Write-Host ""
    Write-Host "Test 2: device.open" -ForegroundColor Cyan
    $command = '{"command":"device.open","params":{"deviceId":"serial0"}}'
    Write-Host "Sending: $command" -ForegroundColor Yellow
    $writer.WriteLine($command)
    
    Start-Sleep -Milliseconds 1000
    
    if ($stream.DataAvailable) {
        $response = $reader.ReadLine()
        Write-Host "Response: $response" -ForegroundColor Green
    } else {
        Write-Host "No response received" -ForegroundColor Red
    }
    
    # 关闭连接
    $client.Close()
    Write-Host ""
    Write-Host "Connection closed" -ForegroundColor Yellow
    
} catch {
    Write-Host ""
    Write-Host "Error: $_" -ForegroundColor Red
    Write-Host $_.Exception.Message -ForegroundColor Red
}

Write-Host ""
Write-Host "===================================================" -ForegroundColor Cyan

