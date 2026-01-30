#include "TcpServer.h"
#include <QDebug>

TcpServer::TcpServer(quint16 port, QObject *parent)
    : IService(parent)
    , m_server(nullptr)
    , m_port(port)
{
}

TcpServer::~TcpServer() {
    cleanup();
}

bool TcpServer::initialize() {
    qInfo() << "[TcpServer] Initializing...";
    
    m_server = new QTcpServer(this);
    
    connect(m_server, &QTcpServer::newConnection, this, &TcpServer::onNewConnection);
    
    return true;
}

bool TcpServer::start() {
    qInfo() << "[TcpServer] Starting on port" << m_port;
    
    if (!m_server->listen(QHostAddress::Any, m_port)) {
        qCritical() << "[TcpServer] Failed to listen:" << m_server->errorString();
        emit errorOccurred("Failed to listen: " + m_server->errorString());
        return false;
    }
    
    qInfo() << "[TcpServer] Listening on" << m_server->serverAddress() << ":" << m_server->serverPort();
    return true;
}

void TcpServer::stop() {
    qInfo() << "[TcpServer] Stopping...";
    
    if (m_server && m_server->isListening()) {
        m_server->close();
    }
    
    // 断开所有连接
    for (auto *conn : m_connections) {
        conn->deleteLater();
    }
    m_connections.clear();
    
    qInfo() << "[TcpServer] Stopped";
}

void TcpServer::cleanup() {
    if (m_server) {
        m_server->deleteLater();
        m_server = nullptr;
    }
}

void TcpServer::sendToConnection(const QString &connectionId, const QByteArray &data) {
    auto it = m_connections.find(connectionId);
    if (it != m_connections.end()) {
        it.value()->sendData(data);
    } else {
        qWarning() << "[TcpServer] Connection not found:" << connectionId;
    }
}

void TcpServer::broadcast(const QByteArray &data) {
    qInfo() << "[TcpServer] Broadcasting to" << m_connections.size() << "connections";
    
    for (auto *conn : m_connections) {
        conn->sendData(data);
    }
}

void TcpServer::onNewConnection() {
    while (m_server->hasPendingConnections()) {
        QTcpSocket *socket = m_server->nextPendingConnection();
        
        // 创建连接对象（直接传递 socket 指针，不使用 descriptor）
        auto *conn = new TcpConnection(socket, this);
        
        // 连接信号
        connect(conn, &TcpConnection::messageReceived, this, &TcpServer::onConnectionMessage);
        connect(conn, &TcpConnection::disconnected, this, &TcpServer::onConnectionDisconnected);
        connect(conn, &TcpConnection::errorOccurred, this, &TcpServer::onConnectionError);
        
        // 保存连接
        m_connections[conn->connectionId()] = conn;
        
        qInfo() << "[TcpServer] New connection:" << conn->connectionId() 
                << "from" << conn->peerAddress()
                << "Total:" << m_connections.size();
        
        emit clientConnected(conn->connectionId());
    }
}

void TcpServer::onConnectionDisconnected() {
    auto *conn = qobject_cast<TcpConnection*>(sender());
    if (!conn) {
        return;
    }
    
    QString connId = conn->connectionId();
    
    qInfo() << "[TcpServer] Connection disconnected:" << connId 
            << "Remaining:" << (m_connections.size() - 1);
    
    m_connections.remove(connId);
    emit clientDisconnected(connId);
    
    conn->deleteLater();
}

void TcpServer::onConnectionMessage(const QByteArray &message) {
    auto *conn = qobject_cast<TcpConnection*>(sender());
    if (!conn) {
        return;
    }
    
    emit messageReceived(conn->connectionId(), message);
}

void TcpServer::onConnectionError(const QString &error) {
    auto *conn = qobject_cast<TcpConnection*>(sender());
    if (!conn) {
        return;
    }
    
    qWarning() << "[TcpServer] Connection error:" << conn->connectionId() << error;
}

