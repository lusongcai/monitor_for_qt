#include "TcpConnection.h"
#include <QUuid>
#include <QDebug>
#include <QHostAddress>

TcpConnection::TcpConnection(QTcpSocket *socket, QObject *parent)
    : QObject(parent)
    , m_socket(socket)
    , m_connectionId(QUuid::createUuid().toString().remove('{').remove('}').left(8))
{
    // 设置 socket 的父对象为当前对象，这样 socket 会随 TcpConnection 一起销毁
    m_socket->setParent(this);

    connect(m_socket, &QTcpSocket::readyRead, this, &TcpConnection::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &TcpConnection::onDisconnected);
    // Qt 5.9 使用 error 信号而不是 errorOccurred
    connect(m_socket, static_cast<void(QTcpSocket::*)(QAbstractSocket::SocketError)>(&QTcpSocket::error),
            this, &TcpConnection::onError);
    
    qInfo() << "[TcpConnection]" << m_connectionId << "Created from" << peerAddress();
}

TcpConnection::~TcpConnection() {
    if (m_socket->state() == QAbstractSocket::ConnectedState) {
        m_socket->disconnectFromHost();
    }
    qInfo() << "[TcpConnection]" << m_connectionId << "Destroyed";
}

void TcpConnection::sendData(const QByteArray &data) {
    if (m_socket->state() != QAbstractSocket::ConnectedState) {
        qWarning() << "[TcpConnection]" << m_connectionId << "Socket not connected";
        emit errorOccurred("Socket not connected");
        return;
    }
    
    // 添加分隔符并发送
    QByteArray packet = data + "\n";
    qint64 written = m_socket->write(packet);
    
    if (written == -1) {
        qWarning() << "[TcpConnection]" << m_connectionId << "Write failed:" << m_socket->errorString();
        emit errorOccurred("Write failed: " + m_socket->errorString());
        return;
    }
    
    m_socket->flush();
    qDebug() << "[TcpConnection]" << m_connectionId << "Sent" << written << "bytes";
}

QString TcpConnection::peerAddress() const {
    return QString("%1:%2")
        .arg(m_socket->peerAddress().toString())
        .arg(m_socket->peerPort());
}

bool TcpConnection::isConnected() const {
    return m_socket->state() == QAbstractSocket::ConnectedState;
}

void TcpConnection::onReadyRead() {
    // 读取所有可用数据到缓冲区
    m_buffer.append(m_socket->readAll());
    
    // 提取完整消息
    QList<QByteArray> messages = extractMessages();
    for (const auto &msg : messages) {
        qDebug() << "[TcpConnection]" << m_connectionId << "Received message:" << msg.left(100);
        emit messageReceived(msg);
    }
}

void TcpConnection::onDisconnected() {
    qInfo() << "[TcpConnection]" << m_connectionId << "Disconnected";
    emit disconnected();
}

void TcpConnection::onError(QAbstractSocket::SocketError socketError) {
    Q_UNUSED(socketError);
    QString errorMsg = m_socket->errorString();
    qWarning() << "[TcpConnection]" << m_connectionId << "Error:" << errorMsg;
    emit errorOccurred(errorMsg);
}

QList<QByteArray> TcpConnection::extractMessages() {
    QList<QByteArray> messages;
    int pos;
    
    // 按 \n 分割消息
    while ((pos = m_buffer.indexOf('\n')) != -1) {
        QByteArray message = m_buffer.left(pos);
        m_buffer.remove(0, pos + 1);
        
        // 去除可能的 \r（Windows 风格的 \r\n）
        if (message.endsWith('\r')) {
            message.chop(1);
        }
        
        if (!message.isEmpty()) {
            messages.append(message);
        }
    }
    
    // 防止缓冲区无限增长（恶意客户端不发 \n）
    if (m_buffer.size() > 1024 * 1024) {  // 1MB
        qWarning() << "[TcpConnection]" << m_connectionId << "Buffer overflow - clearing";
        m_buffer.clear();
        emit errorOccurred("Buffer overflow - clearing");
    }
    
    return messages;
}

