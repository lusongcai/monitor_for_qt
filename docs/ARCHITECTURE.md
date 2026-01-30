# MonitorX3 开发文档

## 架构详解

### 1. 核心服务层 (Core)

#### IService 接口

所有服务的基类，定义统一的生命周期：

```cpp
initialize() -> start() -> [运行] -> stop() -> cleanup()
```

**为什么这样设计：**
- `initialize()`: 分配资源，但不启动（如创建 QTcpServer 但不 listen）
- `start()`: 真正启动服务（如调用 listen）
- `stop()`: 停止服务但保留资源（可以重新 start）
- `cleanup()`: 释放所有资源

这样设计的好处：
1. 可以预先初始化所有服务，再统一启动（避免启动顺序问题）
2. 可以停止后重启（不需要重新创建对象）
3. 测试时可以只 initialize 不 start

#### ServiceManager

服务容器，管理所有服务的生命周期。

**关键点：**
- 按注册顺序启动
- 按注册逆序停止（先启动的后停止，避免依赖问题）
- 使用 `shared_ptr` 管理所有权

**常见错误：**
❌ 到处用全局单例
```cpp
// 不要这样做
class DeviceManager {
    static DeviceManager& instance();
};
```

✅ 使用服务容器
```cpp
// 正确做法
ServiceManager::instance().getService<DeviceManager>("DeviceManager");
```

### 2. 网络层 (Network)

#### TcpConnection

**职责：**
- 管理单个 TCP 连接
- 处理粘包/半包

**粘包处理原理：**

TCP 是流式协议，发送 3 条消息：
```
{"command":"A"}\n
{"command":"B"}\n
{"command":"C"}\n
```

可能一次 `readyRead` 收到：
```
{"command":"A"}\n{"command":"B"}\n{"co
```

也可能收到：
```
mmand":"C"}\n
```

解决方案：
1. 使用缓冲区 `m_buffer` 保存未完成的消息
2. 按 `\n` 分割完整消息
3. 剩余部分留在缓冲区等待下次数据

**常见错误：**
❌ 直接处理 readyRead 的数据
```cpp
void onReadyRead() {
    QByteArray data = socket->readAll();
    processJson(data);  // 可能不完整！
}
```

✅ 使用缓冲区
```cpp
void onReadyRead() {
    m_buffer.append(socket->readAll());
    // 提取完整消息
}
```

#### TcpServer

**职责：**
- 监听端口
- 管理所有连接
- 转发消息到上层

**不做：**
- 不解析 JSON
- 不处理业务逻辑

### 3. 指令层 (Command)

#### CommandContext

携带指令执行所需的所有信息。

**为什么需要这个：**
- Handler 需要知道从哪个连接来的（用于回复）
- 需要携带原始 JSON（用于日志和审计）
- 后续可扩展：用户身份、权限、时间戳等

**设计模式：** 上下文对象模式（Context Object Pattern）

#### CommandDispatcher

**职责：**
1. 解析 JSON
2. 构建 CommandContext
3. 找到对应的 Handler
4. 转发响应

**责任链模式：**
```
Dispatcher -> Handler1.canHandle() -> No
           -> Handler2.canHandle() -> Yes -> Handler2.handle()
```

**常见错误：**
❌ 用 if-else 处理所有指令
```cpp
void processMessage(const QByteArray &msg) {
    if (command == "device.open") {
        // 100 行代码
    } else if (command == "device.write") {
        // 100 行代码
    } else if ...
}
```

✅ 使用 Handler 模式
```cpp
for (auto *handler : m_handlers) {
    if (handler->canHandle(command)) {
        handler->handle(context);
        return;
    }
}
```

#### ICommandHandler

**设计理由：**
- 每个 Handler 负责一类指令（单一职责原则）
- 方便单元测试（Mock Handler）
- 方便扩展新指令类型（开闭原则）

**异步处理：**
Handler 不应该阻塞，如果需要耗时操作：

```cpp
void handle(const CommandContext &context) {
    // 使用 QtConcurrent 在线程池执行
    auto future = QtConcurrent::run([this, context]() {
        // 耗时操作
        return result;
    });
    
    // 使用 QFutureWatcher 监听完成
    auto *watcher = new QFutureWatcher<Result>(this);
    connect(watcher, &QFutureWatcher<Result>::finished, [=]() {
        Result result = watcher->result();
        emit responseReady(context.connectionId, createResponse(result));
        watcher->deleteLater();
    });
    watcher->setFuture(future);
}
```

### 4. 设备层 (Device)

#### IDevice

**设计模式：** 策略模式（Strategy Pattern）

不同设备类型有不同的实现策略：
- SerialDevice: 使用 QSerialPort
- ModbusDevice: 使用 Modbus 协议库
- CanDevice: 使用 SocketCAN

**同步 vs 异步：**
- `write()` / `read()`: 同步操作（立即返回）
- `dataReceived` 信号: 异步通知（数据到达时触发）

使用场景：
- 主动读取：调用 `read()`
- 被动接收：连接 `dataReceived` 信号

#### DeviceManager

**职责：**
- 集中管理所有设备
- 统一生命周期
- 设备查找

**热插拔支持（后续扩展）：**
```cpp
// 监听 USB 设备插入
connect(usbMonitor, &UsbMonitor::devicePlugged, [this](const QString &port) {
    auto *device = new SerialDevice("usb_" + port, port);
    registerDevice(device->deviceId(), device);
});
```

## 信号槽连接图

```
TcpServer::messageReceived(connId, data)
    ↓
CommandDispatcher::processMessage(connId, data)
    ↓
Handler::handle(context)
    ↓
Handler::responseReady(connId, response)
    ↓
CommandDispatcher::onHandlerResponse(connId, response)
    ↓
CommandDispatcher::sendResponse(connId, data)
    ↓
TcpServer::sendToConnection(connId, data)
    ↓
TcpConnection::sendData(data)
```

## 常见陷阱

### 1. 信号槽连接泄漏

❌ 错误：
```cpp
void registerHandler(ICommandHandler *handler) {
    m_handlers.append(handler);
    connect(handler, &ICommandHandler::responseReady, ...);
    // 如果多次调用，会重复连接！
}
```

✅ 正确：
```cpp
void registerHandler(ICommandHandler *handler) {
    if (m_handlers.contains(handler)) {
        return;  // 已注册
    }
    m_handlers.append(handler);
    connect(handler, &ICommandHandler::responseReady, ...);
}
```

### 2. 对象生命周期

❌ 错误：
```cpp
void foo() {
    TcpConnection conn(descriptor);
    // conn 在函数结束时销毁，socket 关闭！
}
```

✅ 正确：
```cpp
void foo() {
    auto *conn = new TcpConnection(descriptor, this);
    // 由 parent 管理生命周期
}
```

### 3. 跨线程信号槽

Qt 的信号槽默认是 `Qt::AutoConnection`：
- 同线程：直接调用（同步）
- 跨线程：队列调用（异步）

**注意：** 跨线程传递的参数必须注册到 Qt 元对象系统：
```cpp
Q_DECLARE_METATYPE(MyCustomType)
qRegisterMetaType<MyCustomType>("MyCustomType");
```

### 4. JSON 解析错误处理

❌ 错误：
```cpp
QJsonDocument doc = QJsonDocument::fromJson(data);
QString command = doc["command"].toString();  // 可能崩溃！
```

✅ 正确：
```cpp
QJsonParseError error;
QJsonDocument doc = QJsonDocument::fromJson(data, &error);
if (error.error != QJsonParseError::NoError) {
    // 处理错误
}
if (!doc.isObject()) {
    // 处理错误
}
QJsonObject obj = doc.object();
if (!obj.contains("command")) {
    // 处理错误
}
```

## 性能优化建议

### 1. 避免频繁的 JSON 序列化

❌ 低效：
```cpp
for (int i = 0; i < 1000; i++) {
    QJsonObject obj;
    obj["index"] = i;
    QByteArray data = QJsonDocument(obj).toJson();
    send(data);
}
```

✅ 高效：
```cpp
QJsonArray array;
for (int i = 0; i < 1000; i++) {
    array.append(i);
}
QJsonObject obj;
obj["data"] = array;
QByteArray data = QJsonDocument(obj).toJson();
send(data);
```

### 2. 使用对象池

对于频繁创建/销毁的对象（如 CommandContext），可以使用对象池：

```cpp
class ContextPool {
public:
    CommandContext* acquire() {
        if (m_pool.isEmpty()) {
            return new CommandContext();
        }
        return m_pool.takeLast();
    }
    
    void release(CommandContext *ctx) {
        ctx->reset();
        m_pool.append(ctx);
    }
    
private:
    QList<CommandContext*> m_pool;
};
```

### 3. 减少内存拷贝

使用 `const QByteArray&` 而不是 `QByteArray`：

```cpp
// ✅ 好
void processMessage(const QByteArray &data);

// ❌ 差（会拷贝）
void processMessage(QByteArray data);
```

## 测试策略

### 1. 单元测试

测试单个类的功能：

```cpp
// 测试 CommandDispatcher
void TestCommandDispatcher::testParseCommand() {
    CommandDispatcher dispatcher;
    
    QByteArray json = R"({"command":"test","params":{}})";
    
    bool received = false;
    connect(&dispatcher, &CommandDispatcher::sendResponse,
            [&](const QString &, const QByteArray &) {
                received = true;
            });
    
    dispatcher.processMessage("test-conn", json);
    
    QVERIFY(received);
}
```

### 2. 集成测试

测试多个模块协作：

```cpp
void TestIntegration::testTcpToDevice() {
    // 创建所有服务
    DeviceManager deviceManager;
    CommandDispatcher dispatcher;
    TcpServer server(8888);
    
    // 连接信号槽
    connect(&server, &TcpServer::messageReceived,
            &dispatcher, &CommandDispatcher::processMessage);
    
    // 启动服务
    server.start();
    
    // 模拟客户端连接
    QTcpSocket client;
    client.connectToHost("localhost", 8888);
    QVERIFY(client.waitForConnected());
    
    // 发送指令
    client.write(R"({"command":"device.list","params":{}})" "\n");
    client.flush();
    
    // 等待响应
    QVERIFY(client.waitForReadyRead());
    QByteArray response = client.readAll();
    
    // 验证响应
    QJsonDocument doc = QJsonDocument::fromJson(response);
    QVERIFY(doc.object()["success"].toBool());
}
```

### 3. Mock 对象

使用 Mock 对象隔离依赖：

```cpp
class MockDevice : public IDevice {
public:
    MOCK_METHOD(bool, open, (), (override));
    MOCK_METHOD(bool, write, (const QByteArray&), (override));
    // ...
};

void TestDeviceControlHandler::testWrite() {
    MockDevice mockDevice;
    EXPECT_CALL(mockDevice, write(_)).WillOnce(Return(true));
    
    DeviceManager manager;
    manager.registerDevice("mock", &mockDevice);
    
    DeviceControlHandler handler(&manager);
    // 测试 handler...
}
```

## 部署建议

### Windows

1. 使用 `windeployqt` 打包依赖：
```bash
windeployqt.exe monitorx3.exe
```

2. 创建 Windows 服务（可选）：
```cpp
// 使用 QtService 或 NSSM
```

### Linux

1. 创建 systemd 服务：
```ini
[Unit]
Description=MonitorX3 Service
After=network.target

[Service]
Type=simple
ExecStart=/usr/local/bin/monitorx3
Restart=always

[Install]
WantedBy=multi-user.target
```

2. 启用服务：
```bash
sudo systemctl enable monitorx3
sudo systemctl start monitorx3
```

### Android

1. 使用 Android Service：
```java
public class MonitorX3Service extends Service {
    static {
        System.loadLibrary("monitorx3");
    }
    
    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        // 启动 Qt 应用
        return START_STICKY;
    }
}
```

2. 在 AndroidManifest.xml 中声明：
```xml
<service android:name=".MonitorX3Service" />
```

