#include <QCoreApplication>
#include <QTcpServer>
#include <QTcpSocket>
#include <QDebug>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    
    QTcpServer server;
    
    QObject::connect(&server, &QTcpServer::newConnection, [&]() {
        qInfo() << "New connection!";
        QTcpSocket *socket = server.nextPendingConnection();
        
        QObject::connect(socket, &QTcpSocket::readyRead, [socket]() {
            QByteArray data = socket->readAll();
            qInfo() << "Received:" << data;
            
            // 回显
            socket->write("Echo: " + data);
            socket->flush();
        });
        
        QObject::connect(socket, &QTcpSocket::disconnected, [socket]() {
            qInfo() << "Client disconnected";
            socket->deleteLater();
        });
    });
    
    if (!server.listen(QHostAddress::Any, 9999)) {
        qCritical() << "Failed to listen:" << server.errorString();
        return -1;
    }
    
    qInfo() << "Simple echo server listening on port 9999";
    qInfo() << "Press Ctrl+C to stop";
    
    return app.exec();
}

