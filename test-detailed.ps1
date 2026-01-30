# MonitorX3 详细测试脚本

Write-Host "===================================================" -ForegroundColor Cyan
Write-Host "MonitorX3 Detailed Test Client" -ForegroundColor Cyan
Write-Host "===================================================" -ForegroundColor Cyan
Write-Host ""

try {
    # 连接到服务器
    Write-Host "[1] Connecting to localhost:8888..." -ForegroundColor Yellow
    $client = New-Object System.Net.Sockets.TcpClient
    $client.ReceiveTimeout = 5000
    $client.SendTimeout = 5000
    $client.Connect("localhost", 8888)
    Write-Host "[1] Connected successfully!" -ForegroundColor Green
    
    $stream = $client.GetStream()
    $encoding = [System.Text.Encoding]::UTF8
    
    # 发送指令
    Write-Host ""
    Write-Host "[2] Sending command: device.list" -ForegroundColor Yellow
    $command = '{"command":"device.list","params":{}}'
    $bytes = $encoding.GetBytes($command + "`n")
    $stream.Write($bytes, 0, $bytes.Length)
    $stream.Flush()
    Write-Host "[2] Command sent ($($bytes.Length) bytes)" -ForegroundColor Green
    
    # 等待响应
    Write-Host ""
    Write-Host "[3] Waiting for response..." -ForegroundColor Yellow
    
    $buffer = New-Object byte[] 4096
    $responseBuilder = New-Object System.Text.StringBuilder
    
    $startTime = Get-Date
    $timeout = 5
    
    while (((Get-Date) - $startTime).TotalSeconds -lt $timeout) {
        if ($stream.DataAvailable) {
            $bytesRead = $stream.Read($buffer, 0, $buffer.Length)
            if ($bytesRead -gt 0) {
                $responseBuilder.Append($encoding.GetString($buffer, 0, $bytesRead)) | Out-Null
                Write-Host "[3] Received $bytesRead bytes" -ForegroundColor Green
                
                # 检查是否收到完整消息（以换行符结束）
                if ($responseBuilder.ToString().Contains("`n")) {
                    break
                }
            }
        }
        Start-Sleep -Milliseconds 100
    }
    
    $response = $responseBuilder.ToString().Trim()
    
    if ($response) {
        Write-Host ""
        Write-Host "[4] Response received:" -ForegroundColor Green
        Write-Host $response -ForegroundColor White
        
        # 尝试解析 JSON
        try {
            $json = $response | ConvertFrom-Json
            Write-Host ""
            Write-Host "[5] Parsed JSON:" -ForegroundColor Cyan
            Write-Host "  Success: $($json.success)" -ForegroundColor White
            Write-Host "  Message: $($json.message)" -ForegroundColor White
            if ($json.devices) {
                Write-Host "  Devices: $($json.devices.Count)" -ForegroundColor White
            }
        } catch {
            Write-Host ""
            Write-Host "[5] Failed to parse JSON: $_" -ForegroundColor Red
        }
    } else {
        Write-Host ""
        Write-Host "[4] No response received within timeout" -ForegroundColor Red
    }
    
    # 关闭连接
    $client.Close()
    Write-Host ""
    Write-Host "[6] Connection closed" -ForegroundColor Yellow
    
} catch {
    Write-Host ""
    Write-Host "Error occurred:" -ForegroundColor Red
    Write-Host $_.Exception.Message -ForegroundColor Red
    Write-Host $_.Exception.StackTrace -ForegroundColor DarkRed
}

Write-Host ""
Write-Host "===================================================" -ForegroundColor Cyan

