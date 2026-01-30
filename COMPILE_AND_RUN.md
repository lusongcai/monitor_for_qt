# MonitorX3 编译和运行指南

## ✅ 已完成的工作

### 1. 项目框架生成
- ✅ 完整的分层架构代码
- ✅ 核心服务层（ServiceManager, IService）
- ✅ 网络通信层（TcpServer, TcpConnection）
- ✅ 指令分发层（CommandDispatcher, ICommandHandler）
- ✅ 设备管理层（DeviceManager, IDevice, SerialDevice）
- ✅ 主程序入口（main.cpp）

### 2. 构建系统
- ✅ CMakeLists.txt（支持 CMake 构建）
- ✅ monitorx3.pro（支持 qmake 构建）
- ✅ build-qt5.ps1（Qt 5.9.9 + MinGW 构建脚本）

### 3. 编译成功
- ✅ 使用 Qt 5.9.9 + MinGW 5.3.0 编译通过
- ✅ 修复了 Qt 5.9 兼容性问题：
  - QUuid::WithoutBraces -> remove('{').remove('}')
  - QTcpSocket::errorOccurred -> QTcpSocket::error
  - QSerialPort::errorOccurred -> QSerialPort::error
  - 添加 QHostAddress 头文件
  - 添加 QJsonArray 头文件
- ✅ 生成可执行文件：`bin/monitorx3.exe`
- ✅ 复制必要的 DLL 文件到 bin 目录

### 4. 测试脚本
- ✅ test-port.ps1（端口测试）
- ✅ test-client.ps1（简单客户端测试）
- ✅ test-detailed.ps1（详细测试脚本）
- ✅ run-service.ps1（服务启动脚本）

## 🔧 运行服务

### 方法 1：命令行运行（推荐用于调试）

```powershell
# 进入 bin 目录
cd h:/code/monitorx3/bin

# 运行服务（默认端口 8888）
.\monitorx3.exe

# 或指定端口
.\monitorx3.exe --port 9999
```

### 方法 2：使用启动脚本

```powershell
cd h:/code/monitorx3
powershell -ExecutionPolicy Bypass -File run-service.ps1
```

### 方法 3：在新窗口运行

```powershell
cd h:/code/monitorx3/bin
Start-Process powershell -ArgumentList "-NoExit", "-Command", ".\monitorx3.exe --port 8888"
```

## 🧪 测试服务

### 1. 测试端口是否开放

```powershell
cd h:/code/monitorx3
powershell -ExecutionPolicy Bypass -File test-port.ps1
```

### 2. 测试指令发送

```powershell
cd h:/code/monitorx3
powershell -ExecutionPolicy Bypass -File test-detailed.ps1
```

### 3. 手动测试（PowerShell）

```powershell
# 连接到服务
$client = New-Object System.Net.Sockets.TcpClient
$client.Connect("localhost", 8888)
$stream = $client.GetStream()
$writer = New-Object System.IO.StreamWriter($stream)
$writer.AutoFlush = $true
$reader = New-Object System.IO.StreamReader($stream)

# 发送指令
$writer.WriteLine('{"command":"device.list","params":{}}')

# 读取响应
$response = $reader.ReadLine()
Write-Host $response

# 关闭连接
$client.Close()
```

## 📋 支持的指令

### 1. 列出所有设备
```json
{"command":"device.list","params":{}}
```

### 2. 打开设备
```json
{"command":"device.open","params":{"deviceId":"serial0"}}
```

### 3. 关闭设备
```json
{"command":"device.close","params":{"deviceId":"serial0"}}
```

### 4. 写入数据
```json
{"command":"device.write","params":{"deviceId":"serial0","data":"01 03 00 00 00 0A"}}
```

### 5. 读取数据
```json
{"command":"device.read","params":{"deviceId":"serial0","maxSize":1024}}
```

## ⚠️ 当前状态

### 已验证
- ✅ 编译成功
- ✅ 程序可以启动
- ✅ TCP 服务器监听端口 8888
- ✅ 可以接受客户端连接

### 待验证
- ⏳ 消息处理和响应（连接成功但未收到响应）
- ⏳ 设备操作功能
- ⏳ 串口通信

### 可能的问题

1. **没有收到响应的原因可能是：**
   - 信号槽连接问题
   - Qt 事件循环问题
   - 消息解析问题
   - 日志输出被重定向

2. **调试建议：**
   - 在控制台窗口运行服务，查看日志输出
   - 检查是否有错误信息
   - 使用 Qt Creator 调试器单步调试

## 🔍 调试步骤

### 1. 查看服务日志

在新的 PowerShell 窗口运行：
```powershell
cd h:/code/monitorx3/bin
.\monitorx3.exe --port 8888
```

观察输出，应该看到：
```
=================================================
MonitorX3 Service Starting...
Version: 1.0.0
Port: 8888
=================================================
[DeviceManager] Initializing...
[CommandDispatcher] Initializing...
[TcpServer] Initializing...
...
```

### 2. 在另一个窗口测试

```powershell
cd h:/code/monitorx3
powershell -ExecutionPolicy Bypass -File test-detailed.ps1
```

### 3. 观察服务窗口的日志

应该看到：
```
[TcpServer] New connection: xxxxxxxx from 127.0.0.1:xxxxx
[Main] Client connected: xxxxxxxx
[TcpConnection] xxxxxxxx Received message: ...
[CommandDispatcher] Processing message from xxxxxxxx
...
```

## 📝 下一步工作

1. **调试消息处理流程**
   - 确认 TcpConnection 正确接收消息
   - 确认 CommandDispatcher 正确解析 JSON
   - 确认 Handler 正确处理指令
   - 确认响应正确发送回客户端

2. **完善功能**
   - 添加配置文件支持
   - 添加日志文件输出
   - 添加更多设备类型（Modbus, CAN）
   - 添加更多指令处理器

3. **测试和优化**
   - 单元测试
   - 集成测试
   - 性能测试
   - 跨平台测试（Linux, Android）

## 📚 相关文档

- README.md - 项目说明
- docs/ARCHITECTURE.md - 架构详细文档
- examples/ - JSON 指令示例

## 🛠️ 重新编译

如果修改了代码，重新编译：

```powershell
cd h:/code/monitorx3
powershell -ExecutionPolicy Bypass -File build-qt5.ps1
```

## 💡 提示

1. 确保 COM1 串口存在（或修改 main.cpp 中的串口名称）
2. 如果没有真实串口，SerialDevice 的 open() 会失败，但不影响其他功能测试
3. 可以先测试 device.list 指令，不需要打开串口
4. 使用 Qt Creator 打开 monitorx3.pro 可以更方便地调试

## 📞 故障排除

### 问题：端口被占用
```powershell
# 查找占用端口的进程
netstat -ano | findstr :8888

# 停止进程
Stop-Process -Id <PID> -Force
```

### 问题：找不到 DLL
确保以下 DLL 在 bin 目录：
- Qt5Core.dll
- Qt5Network.dll
- Qt5SerialPort.dll
- libgcc_s_dw2-1.dll
- libstdc++-6.dll
- libwinpthread-1.dll

### 问题：程序崩溃
使用 Qt Creator 的调试器：
1. 打开 monitorx3.pro
2. 设置断点
3. F5 启动调试

