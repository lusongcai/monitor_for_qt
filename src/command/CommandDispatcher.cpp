#include "CommandDispatcher.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>

CommandDispatcher::CommandDispatcher(QObject *parent)
    : IService(parent)
{
}

CommandDispatcher::~CommandDispatcher() {
    cleanup();
}

bool CommandDispatcher::initialize() {
    qInfo() << "[CommandDispatcher] Initializing...";
    return true;
}

bool CommandDispatcher::start() {
    qInfo() << "[CommandDispatcher] Started with" << m_handlers.size() << "handlers";
    return true;
}

void CommandDispatcher::stop() {
    qInfo() << "[CommandDispatcher] Stopping...";
}

void CommandDispatcher::cleanup() {
    m_handlers.clear();
}

void CommandDispatcher::registerHandler(ICommandHandler *handler) {
    if (!handler) {
        qWarning() << "[CommandDispatcher] Attempted to register null handler";
        return;
    }
    
    m_handlers.append(handler);
    
    // 连接 Handler 的信号
    connect(handler, &ICommandHandler::responseReady,
            this, &CommandDispatcher::onHandlerResponse);
    connect(handler, &ICommandHandler::handleError,
            this, &CommandDispatcher::onHandlerError);
    
    qInfo() << "[CommandDispatcher] Registered handler:" << handler->metaObject()->className();
}

void CommandDispatcher::removeHandler(ICommandHandler *handler) {
    if (m_handlers.removeOne(handler)) {
        disconnect(handler, nullptr, this, nullptr);
        qInfo() << "[CommandDispatcher] Removed handler:" << handler->metaObject()->className();
    }
}

void CommandDispatcher::processMessage(const QString &connectionId, const QByteArray &message) {
    qDebug() << "[CommandDispatcher] Processing message from" << connectionId;
    
    CommandContext context;
    context.connectionId = connectionId;
    
    // 解析 JSON
    if (!parseCommand(message, context)) {
        sendErrorResponse(connectionId, "Invalid JSON format");
        return;
    }
    
    // 验证必要字段
    if (context.commandType.isEmpty()) {
        sendErrorResponse(connectionId, "Missing 'command' field");
        return;
    }
    
    qInfo() << "[CommandDispatcher] Command:" << context.commandType << "from" << connectionId;
    
    // 查找 Handler
    ICommandHandler *handler = nullptr;
    for (auto *h : m_handlers) {
        if (h->canHandle(context.commandType)) {
            handler = h;
            break;
        }
    }
    
    if (!handler) {
        qWarning() << "[CommandDispatcher] No handler for command:" << context.commandType;
        sendErrorResponse(connectionId, "Unknown command type: " + context.commandType, context.commandType);
        return;
    }
    
    // 交给 Handler 处理
    try {
        handler->handle(context);
    } catch (const std::exception &e) {
        qCritical() << "[CommandDispatcher] Handler exception:" << e.what();
        sendErrorResponse(connectionId, "Internal error: " + QString(e.what()), context.commandType);
    }
}

bool CommandDispatcher::parseCommand(const QByteArray &message, CommandContext &context) {
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(message, &error);
    
    if (error.error != QJsonParseError::NoError) {
        qWarning() << "[CommandDispatcher] JSON parse error:" << error.errorString();
        return false;
    }
    
    if (!doc.isObject()) {
        qWarning() << "[CommandDispatcher] JSON is not an object";
        return false;
    }
    
    context.request = doc.object();
    context.commandType = context.request["command"].toString();
    context.params = context.request["params"].toObject();
    
    return true;
}

void CommandDispatcher::sendErrorResponse(const QString &connectionId, const QString &error, const QString &command) {
    QJsonObject errorResp;
    errorResp["success"] = false;
    errorResp["message"] = error;
    if (!command.isEmpty()) {
        errorResp["command"] = command;
    }
    
    QByteArray data = QJsonDocument(errorResp).toJson(QJsonDocument::Compact);
    emit sendResponse(connectionId, data);
}

void CommandDispatcher::onHandlerResponse(const QString &connectionId, const QJsonObject &response) {
    qDebug() << "[CommandDispatcher] Handler response for" << connectionId;
    
    QByteArray data = QJsonDocument(response).toJson(QJsonDocument::Compact);
    emit sendResponse(connectionId, data);
}

void CommandDispatcher::onHandlerError(const QString &connectionId, const QString &error) {
    qWarning() << "[CommandDispatcher] Handler error for" << connectionId << ":" << error;
    sendErrorResponse(connectionId, error);
}

