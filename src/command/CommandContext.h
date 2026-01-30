#pragma once
#include <QString>
#include <QJsonObject>

/**
 * 指令上下文 - 携带指令执行所需的所有信息
 * 
 * 为什么需要这个：
 * 1. Handler 需要知道从哪个连接来的（用于回复）
 * 2. 需要携带原始 JSON（用于日志和审计）
 * 3. 后续可扩展：用户身份、权限、时间戳等
 * 
 * 设计理由：
 * - 使用 struct 而不是 class（纯数据容器）
 * - 提供辅助方法简化响应构建
 */
struct CommandContext {
    QString connectionId;      // 来源连接
    QJsonObject request;       // 原始请求
    QString commandType;       // 指令类型（从 JSON 提取）
    QJsonObject params;        // 参数（从 JSON 提取）
    
    // 响应构建辅助方法
    QJsonObject createResponse(bool success, const QString &message = QString()) const {
        QJsonObject resp;
        resp["success"] = success;
        resp["message"] = message;
        resp["command"] = commandType;
        return resp;
    }
    
    // 带数据的响应
    QJsonObject createResponse(bool success, const QString &message, const QJsonObject &data) const {
        QJsonObject resp = createResponse(success, message);
        resp["data"] = data;
        return resp;
    }
};

