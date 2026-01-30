#include <QCoreApplication>
#include <QDebug>
#include <QCommandLineParser>
#include "core/ServiceManager.h"
#include "network/TcpServer.h"
#include "command/CommandDispatcher.h"
#include "command/handlers/DeviceControlHandler.h"
#include "device/DeviceManager.h"
#include "device/serial/SerialDevice.h"

/**
 * MonitorX3 - 跨平台设备监控服务
 * 
 * 架构说明：
 * 1. ServiceManager 管理所有服务生命周期
 * 2. TcpServer 负责网络通信
 * 3. CommandDispatcher 负责指令分发
 * 4. DeviceManager 负责设备管理
 * 5. 各层通过信号槽解耦
 * 
 * 启动流程：
 * 1. 创建并注册所有服务
 * 2. 注册指令处理器
 * 3. 连接信号槽
 * 4. 启动所有服务
 */

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    app.setApplicationName("MonitorX3");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("MonitorX3");
    
    // 命令行参数解析
    QCommandLineParser parser;
    parser.setApplicationDescription("MonitorX3 - Cross-platform device monitoring service");
    parser.addHelpOption();
    parser.addVersionOption();
    
    QCommandLineOption portOption(QStringList() << "p" << "port",
                                   "TCP server port (default: 8888)",
                                   "port", "8888");
    parser.addOption(portOption);
    
    parser.process(app);
    
    quint16 port = parser.value(portOption).toUShort();
    if (port == 0) {
        qCritical() << "Invalid port number";
        return -1;
    }
    
    qInfo() << "=================================================";
    qInfo() << "MonitorX3 Service Starting...";
    qInfo() << "Version:" << app.applicationVersion();
    qInfo() << "Port:" << port;
    qInfo() << "=================================================";
    
    // 1. 获取服务管理器
    ServiceManager &sm = ServiceManager::instance();
    
    // 2. 创建并注册设备管理器
    auto *deviceManager = new DeviceManager();
    sm.registerService("DeviceManager", deviceManager);
    
    // 3. 注册示例设备（实际使用时从配置文件加载）
    // Windows: COM1, COM2, ...
    // Linux: /dev/ttyUSB0, /dev/ttyS0, ...
    // Android: /dev/ttyS1, /dev/ttyUSB0, ...
#ifdef Q_OS_WIN
    deviceManager->registerDevice("serial0", new SerialDevice("serial0", "COM1"));
#else
    deviceManager->registerDevice("serial0", new SerialDevice("serial0", "/dev/ttyUSB0"));
#endif
    
    // 4. 创建并注册指令分发器
    auto *dispatcher = new CommandDispatcher();
    sm.registerService("CommandDispatcher", dispatcher);
    
    // 5. 注册指令处理器
    dispatcher->registerHandler(new DeviceControlHandler(deviceManager, dispatcher));
    // 后续可以添加更多 Handler：
    // dispatcher->registerHandler(new ConfigHandler(...));
    // dispatcher->registerHandler(new QueryHandler(...));
    
    // 6. 创建并注册 TCP 服务器
    auto *tcpServer = new TcpServer(port);
    sm.registerService("TcpServer", tcpServer);
    
    // 7. 连接信号槽（TCP -> Dispatcher -> TCP）
    QObject::connect(tcpServer, &TcpServer::messageReceived,
                     dispatcher, &CommandDispatcher::processMessage);
    QObject::connect(dispatcher, &CommandDispatcher::sendResponse,
                     [tcpServer](const QString &connId, const QByteArray &data) {
                         tcpServer->sendToConnection(connId, data);
                     });
    
    // 8. 连接客户端连接/断开信号（用于日志）
    QObject::connect(tcpServer, &TcpServer::clientConnected,
                     [](const QString &connId) {
                         qInfo() << "[Main] Client connected:" << connId;
                     });
    QObject::connect(tcpServer, &TcpServer::clientDisconnected,
                     [](const QString &connId) {
                         qInfo() << "[Main] Client disconnected:" << connId;
                     });
    
    // 9. 启动所有服务
    if (!sm.startAll()) {
        qCritical() << "Failed to start services";
        return -1;
    }
    
    qInfo() << "=================================================";
    qInfo() << "MonitorX3 Service Started Successfully";
    qInfo() << "Listening on port:" << port;
    qInfo() << "Press Ctrl+C to stop";
    qInfo() << "=================================================";
    
    // 10. 进入事件循环
    int result = app.exec();
    
    // 11. 停止所有服务
    qInfo() << "Shutting down...";
    sm.stopAll();
    
    qInfo() << "MonitorX3 Service Stopped";
    return result;
}

