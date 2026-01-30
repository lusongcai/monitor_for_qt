#pragma once
#include <QObject>
#include "CommandContext.h"

/**
 * 指令处理器接口
 * 
 * 每个 Handler 负责一类指令（设备控制、配置、查询等）
 * 
 * 为什么用接口：
 * 1. 方便单元测试（Mock Handler）
 * 2. 方便扩展新指令类型（开闭原则）
 * 3. 强制每个 Handler 职责单一
 * 
 * 设计模式：
 * - 责任链模式（Chain of Responsibility）
 * - 每个 Handler 判断是否能处理，不能则传递给下一个
 */
class ICommandHandler : public QObject {
    Q_OBJECT
public:
    explicit ICommandHandler(QObject *parent = nullptr) : QObject(parent) {}
    virtual ~ICommandHandler() = default;

    // 判断是否能处理该指令
    virtual bool canHandle(const QString &commandType) const = 0;
    
    // 处理指令（异步）
    // 注意：不要在这里阻塞，如果需要耗时操作，使用 QtConcurrent 或 QThread
    virtual void handle(const CommandContext &context) = 0;

signals:
    // 处理完成（发送响应）
    void responseReady(const QString &connectionId, const QJsonObject &response);
    
    // 处理失败
    void handleError(const QString &connectionId, const QString &error);
};

