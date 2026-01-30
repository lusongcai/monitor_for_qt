#pragma once
#include "../core/IService.h"
#include "TcpConnection.h"
#include <QTcpServer>
#include <QMap>

/**
 * TCP 服务器 - 管理所有连接
 * 
 * 职责：
 * 1. 监听端口
 * 2. 接受新连接
 * 3. 管理连接生命周期
 * 4. 转发消息到上层
 * 
 * 不做：
 * - 不解析消息内容
 * - 不处理业务逻辑
 * 
 * 线程模型：
 * - 所有连接在主线程处理（Qt 事件循环）
 * - 如果需要高并发，可以改为每个连接一个线程（QThread）
 */
class TcpServer : public IService {
    Q_OBJECT
public:
    explicit TcpServer(quint16 port, QObject *parent = nullptr);
    ~TcpServer() override;

    bool initialize() override;
    bool start() override;
    void stop() override;
    void cleanup() override;

    // 向指定连接发送数据
    void sendToConnection(const QString &connectionId, const QByteArray &data);
    
    // 广播到所有连接
    void broadcast(const QByteArray &data);
    
    // 获取当前连接数
    int connectionCount() const { return m_connections.size(); }

signals:
    // 收到消息（携带连接 ID）
    void messageReceived(const QString &connectionId, const QByteArray &message);
    
    // 新连接
    void clientConnected(const QString &connectionId);
    
    // 连接断开
    void clientDisconnected(const QString &connectionId);

private slots:
    void onNewConnection();
    void onConnectionDisconnected();
    void onConnectionMessage(const QByteArray &message);
    void onConnectionError(const QString &error);

private:
    QTcpServer *m_server;
    quint16 m_port;
    QMap<QString, TcpConnection*> m_connections;
};

