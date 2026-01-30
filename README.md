# MonitorX3 - 跨平台设备监控服务

## 项目简介

MonitorX3 是一个基于 Qt/C++ 的跨平台设备监控服务，支持 Windows、Linux ARM 和 Android。

核心特性：
- **无界面后台服务** - 基于 QCoreApplication
- **TCP 指令控制** - 通过 JSON 格式指令控制设备
- **模块化架构** - 清晰的分层设计，易于扩展和维护
- **跨平台支持** - 同一套代码运行在多个平台
- **设备抽象** - 统一的设备接口，支持串口、Modbus、CAN 等

## 架构设计

```
┌─────────────────────────────────────────────────────────┐
│                     Application                          │
│  (main.cpp / QCoreApplication)                          │
└────────────────────┬────────────────────────────────────┘
                     │
         ┌───────────┴───────────┐
         │   ServiceManager      │  ← 生命周期管理
         │  (依赖注入容器)        │
         └───────────┬───────────┘
                     │
    ┌────────────────┼────────────────┐
    │                │                │
┌───▼────┐    ┌─────▼──────┐   ┌────▼─────┐
│ TCP    │    │  Command   │   │ Device   │
│ Server │───▶│  Dispatcher│──▶│ Manager  │
└────────┘    └────────────┘   └──────┬───┘
                                       │
                          ┌────────────┼────────────┐
                          │            │            │
                     ┌────▼───┐  ┌────▼───┐  ┌────▼───┐
                     │ Serial │  │ Modbus │  │  CAN   │
                     │ Device │  │ Device │  │ Device │
                     └────────┘  └────────┘  └────────┘
```

### 核心设计原则

1. **通信层不知道业务** - TcpServer 只管收发字节流
2. **业务层不知道通信协议** - CommandDispatcher 只管 JSON 对象
3. **设备层不知道指令来源** - DeviceManager 只管设备操作
4. **每层都可独立测试** - Mock 任意一层不影响其他层

## 目录结构

```
monitorx3/
├── src/
│   ├── main.cpp                      # 主程序入口
│   ├── core/                         # 核心服务
│   │   ├── IService.h                # 服务接口
│   │   ├── ServiceManager.h/cpp      # 服务管理器
│   ├── network/                      # 网络层
│   │   ├── TcpServer.h/cpp           # TCP 服务器
│   │   ├── TcpConnection.h/cpp       # TCP 连接封装
│   ├── command/                      # 指令层
│   │   ├── CommandDispatcher.h/cpp   # 指令分发器
│   │   ├── CommandContext.h          # 指令上下文
│   │   ├── ICommandHandler.h         # 指令处理器接口
│   │   └── handlers/                 # 具体处理器
│   │       └── DeviceControlHandler.h/cpp
│   ├── device/                       # 设备层
│   │   ├── IDevice.h                 # 设备接口
│   │   ├── DeviceManager.h/cpp       # 设备管理器
│   │   ├── serial/                   # 串口设备
│   │   │   └── SerialDevice.h/cpp
│   │   ├── modbus/                   # Modbus 设备（待实现）
│   │   └── can/                      # CAN 设备（待实现）
├── tests/                            # 测试代码
├── CMakeLists.txt                    # CMake 构建文件
└── README.md                         # 本文件
```

## 编译构建

### 依赖

- Qt 5.15+ 或 Qt 6.x
- CMake 3.16+
- C++17 编译器

### Windows

```bash
mkdir build
cd build
cmake .. -G "Visual Studio 16 2019" -A x64
cmake --build . --config Release
```

### Linux

```bash
mkdir build
cd build
cmake ..
make -j4
```

### Android

```bash
# 需要配置 Android NDK 和 Qt for Android
mkdir build-android
cd build-android
cmake .. -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK/build/cmake/android.toolchain.cmake \
         -DANDROID_ABI=arm64-v8a \
         -DANDROID_PLATFORM=android-21
make -j4
```

## 使用说明

### 启动服务

```bash
# 默认端口 8888
./monitorx3

# 指定端口
./monitorx3 --port 9999
```

### 指令格式

所有指令使用 JSON 格式，通过 TCP 发送，以 `\n` 结尾。

#### 1. 打开设备

```json
{
  "command": "device.open",
  "params": {
    "deviceId": "serial0"
  }
}
```

响应：
```json
{
  "success": true,
  "message": "Device opened",
  "command": "device.open"
}
```

#### 2. 写入数据

```json
{
  "command": "device.write",
  "params": {
    "deviceId": "serial0",
    "data": "01 03 00 00 00 0A"
  }
}
```

响应：
```json
{
  "success": true,
  "message": "Write successful",
  "command": "device.write",
  "bytesWritten": 6
}
```

#### 3. 读取数据

```json
{
  "command": "device.read",
  "params": {
    "deviceId": "serial0",
    "maxSize": 1024
  }
}
```

响应：
```json
{
  "success": true,
  "message": "Read successful",
  "command": "device.read",
  "data": "01 03 14 00 00 00 01",
  "bytesRead": 7
}
```

#### 4. 关闭设备

```json
{
  "command": "device.close",
  "params": {
    "deviceId": "serial0"
  }
}
```

#### 5. 列出所有设备

```json
{
  "command": "device.list",
  "params": {}
}
```

响应：
```json
{
  "success": true,
  "message": "Device list retrieved",
  "command": "device.list",
  "devices": [
    {
      "deviceId": "serial0",
      "isOpen": true,
      "type": 0
    }
  ],
  "count": 1
}
```

### 测试工具

使用 `telnet` 或 `nc` 测试：

```bash
# Linux/Mac
echo '{"command":"device.list","params":{}}' | nc localhost 8888

# Windows PowerShell
$client = New-Object System.Net.Sockets.TcpClient("localhost", 8888)
$stream = $client.GetStream()
$writer = New-Object System.IO.StreamWriter($stream)
$writer.WriteLine('{"command":"device.list","params":{}}')
$writer.Flush()
```

## 扩展开发

### 添加新的指令处理器

1. 创建新的 Handler 类继承 `ICommandHandler`
2. 实现 `canHandle()` 和 `handle()` 方法
3. 在 `main.cpp` 中注册

```cpp
// command/handlers/ConfigHandler.h
class ConfigHandler : public ICommandHandler {
    Q_OBJECT
public:
    bool canHandle(const QString &commandType) const override {
        return commandType.startsWith("config.");
    }
    
    void handle(const CommandContext &context) override {
        // 处理配置相关指令
    }
};

// main.cpp
dispatcher->registerHandler(new ConfigHandler(dispatcher));
```

### 添加新的设备类型

1. 创建新的设备类继承 `IDevice`
2. 实现所有虚函数
3. 在 `DeviceManager` 中注册

```cpp
// device/modbus/ModbusDevice.h
class ModbusDevice : public IDevice {
    Q_OBJECT
public:
    DeviceType deviceType() const override { 
        return DeviceType::Modbus; 
    }
    // ... 实现其他方法
};

// main.cpp
deviceManager->registerDevice("modbus0", new ModbusDevice("modbus0", "192.168.1.100"));
```

## 常见问题

### Q: 为什么不直接在 TcpServer 里处理业务逻辑？

A: 这是典型的"为了简单直接写在回调里"的反模式。问题：
- 无法单元测试业务逻辑（必须启动 TCP 服务器）
- 无法支持其他传输层（WebSocket、MQTT）
- 代码耦合严重，难以维护

### Q: 为什么使用信号槽而不是直接调用？

A: 信号槽提供了松耦合：
- 发送者不需要知道接收者是谁
- 可以动态连接/断开
- 支持跨线程通信
- 方便测试（可以 Mock 信号）

### Q: 为什么需要 ServiceManager？

A: 避免全局单例满天飞：
- 统一生命周期管理
- 明确初始化顺序
- 方便测试时替换实现（依赖注入）

### Q: 如何处理耗时操作？

A: 不要在 Handler 中阻塞：
- 使用 `QtConcurrent::run()` 在线程池执行
- 使用 `QThread` 创建工作线程
- 使用异步 I/O（QSerialPort 已经是异步的）

## 许可证

MIT License

## 作者

MonitorX3 Team

