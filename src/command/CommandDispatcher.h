#pragma once
#include "../core/IService.h"
#include "ICommandHandler.h"
#include <QList>

/**
 * 指令分发器 - 核心业务路由
 * 
 * 职责：
 * 1. 解析 JSON
 * 2. 构建 CommandContext
 * 3. 找到对应的 Handler
 * 4. 转发响应到 TCP 层
 * 
 * 不做：
 * - 不直接操作设备（交给 DeviceManager）
 * - 不管理 TCP 连接（交给 TcpServer）
 * 
 * 设计理由：
 * - 解耦通信层和业务层
 * - 方便测试（可以直接调用 processMessage 而不需要真实 TCP 连接）
 * - 方便扩展（可以支持 WebSocket、MQTT 等其他传输层）
 */
class CommandDispatcher : public IService {
    Q_OBJECT
public:
    explicit CommandDispatcher(QObject *parent = nullptr);
    ~CommandDispatcher() override;

    bool initialize() override;
    bool start() override;
    void stop() override;
    void cleanup() override;

    // 注册 Handler
    void registerHandler(ICommandHandler *handler);
    
    // 移除 Handler
    void removeHandler(ICommandHandler *handler);

public slots:
    // 处理原始消息（从 TCP 层来）
    void processMessage(const QString &connectionId, const QByteArray &message);

signals:
    // 需要发送响应（发给 TCP 层）
    void sendResponse(const QString &connectionId, const QByteArray &response);

private slots:
    void onHandlerResponse(const QString &connectionId, const QJsonObject &response);
    void onHandlerError(const QString &connectionId, const QString &error);

private:
    QList<ICommandHandler*> m_handlers;
    
    // 解析 JSON 并构建上下文
    bool parseCommand(const QByteArray &message, CommandContext &context);
    
    // 发送错误响应
    void sendErrorResponse(const QString &connectionId, const QString &error, const QString &command = QString());
};

