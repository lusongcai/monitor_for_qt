#pragma once
#include <QObject>
#include <QTcpSocket>
#include <QByteArray>
#include <QHostAddress>

/**
 * 单个 TCP 连接封装
 * 
 * 职责：
 * 1. 管理 socket 生命周期
 * 2. 处理粘包/半包（基于 \n 分隔符）
 * 3. 发送响应
 * 
 * 不做：
 * - 不解析 JSON（交给上层）
 * - 不处理业务逻辑（交给 CommandDispatcher）
 * 
 * 粘包处理：
 * TCP 是流式协议，一次 readyRead 可能收到多条消息，也可能只收到半条
 * 使用 \n 作为消息分隔符，缓冲区保存未完成的消息
 */
class TcpConnection : public QObject {
    Q_OBJECT
public:
    explicit TcpConnection(QTcpSocket *socket, QObject *parent = nullptr);
    ~TcpConnection();

    // 发送数据（自动添加 \n 分隔符）
    void sendData(const QByteArray &data);
    
    // 获取连接 ID（用于日志和追踪）
    QString connectionId() const { return m_connectionId; }
    
    // 获取远程地址
    QString peerAddress() const;
    
    // 是否已连接
    bool isConnected() const;

signals:
    // 收到完整消息（已处理粘包）
    void messageReceived(const QByteArray &message);
    
    // 连接断开
    void disconnected();
    
    // 错误
    void errorOccurred(const QString &error);

private slots:
    void onReadyRead();
    void onDisconnected();
    void onError(QAbstractSocket::SocketError socketError);

private:
    QTcpSocket *m_socket;
    QByteArray m_buffer;  // 粘包缓冲区
    QString m_connectionId;
    
    // 从缓冲区提取完整消息（按 \n 分割）
    QList<QByteArray> extractMessages();
};

