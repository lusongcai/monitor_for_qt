#include "SerialDevice.h"
#include <QDebug>

SerialDevice::SerialDevice(const QString &deviceId, const QString &portName, QObject *parent)
    : IDevice(parent)
    , m_deviceId(deviceId)
    , m_serialPort(new QSerialPort(this))
{
    m_serialPort->setPortName(portName);
    
    connect(m_serialPort, &QSerialPort::readyRead, this, &SerialDevice::onReadyRead);
    // Qt 5.9 使用 error 信号而不是 errorOccurred
    connect(m_serialPort, static_cast<void(QSerialPort::*)(QSerialPort::SerialPortError)>(&QSerialPort::error),
            this, &SerialDevice::onErrorOccurred);
}

SerialDevice::~SerialDevice() {
    if (isOpen()) {
        close();
    }
}

bool SerialDevice::open() {
    if (isOpen()) {
        qWarning() << "[SerialDevice]" << m_deviceId << "Already open";
        return true;
    }
    
    // 设置参数
    m_serialPort->setBaudRate(m_baudRate);
    m_serialPort->setDataBits(m_dataBits);
    m_serialPort->setParity(m_parity);
    m_serialPort->setStopBits(m_stopBits);
    m_serialPort->setFlowControl(m_flowControl);
    
    if (!m_serialPort->open(QIODevice::ReadWrite)) {
        QString error = m_serialPort->errorString();
        qCritical() << "[SerialDevice]" << m_deviceId << "Failed to open:" << error;
        emit errorOccurred("Failed to open: " + error);
        return false;
    }
    
    qInfo() << "[SerialDevice]" << m_deviceId << "Opened" << m_serialPort->portName()
            << "BaudRate:" << m_baudRate;
    
    emit stateChanged(true);
    return true;
}

void SerialDevice::close() {
    if (!isOpen()) {
        return;
    }
    
    m_serialPort->close();
    qInfo() << "[SerialDevice]" << m_deviceId << "Closed";
    emit stateChanged(false);
}

bool SerialDevice::isOpen() const {
    return m_serialPort->isOpen();
}

bool SerialDevice::write(const QByteArray &data) {
    if (!isOpen()) {
        qWarning() << "[SerialDevice]" << m_deviceId << "Not open";
        emit errorOccurred("Device not open");
        return false;
    }
    
    qint64 written = m_serialPort->write(data);
    if (written == -1) {
        QString error = m_serialPort->errorString();
        qWarning() << "[SerialDevice]" << m_deviceId << "Write failed:" << error;
        emit errorOccurred("Write failed: " + error);
        return false;
    }
    
    m_serialPort->flush();
    qDebug() << "[SerialDevice]" << m_deviceId << "Wrote" << written << "bytes:" << data.toHex(' ');
    return true;
}

QByteArray SerialDevice::read(int maxSize) {
    if (!isOpen()) {
        qWarning() << "[SerialDevice]" << m_deviceId << "Not open";
        return QByteArray();
    }
    
    QByteArray data;
    if (maxSize > 0) {
        data = m_serialPort->read(maxSize);
    } else {
        data = m_serialPort->readAll();
    }
    
    if (!data.isEmpty()) {
        qDebug() << "[SerialDevice]" << m_deviceId << "Read" << data.size() << "bytes:" << data.toHex(' ');
    }
    
    return data;
}

bool SerialDevice::setParameter(const QString &key, const QVariant &value) {
    if (key == "baudRate") {
        m_baudRate = value.toInt();
        if (isOpen()) {
            return m_serialPort->setBaudRate(m_baudRate);
        }
        return true;
    } else if (key == "dataBits") {
        m_dataBits = static_cast<QSerialPort::DataBits>(value.toInt());
        if (isOpen()) {
            return m_serialPort->setDataBits(m_dataBits);
        }
        return true;
    } else if (key == "parity") {
        m_parity = static_cast<QSerialPort::Parity>(value.toInt());
        if (isOpen()) {
            return m_serialPort->setParity(m_parity);
        }
        return true;
    } else if (key == "stopBits") {
        m_stopBits = static_cast<QSerialPort::StopBits>(value.toInt());
        if (isOpen()) {
            return m_serialPort->setStopBits(m_stopBits);
        }
        return true;
    } else if (key == "flowControl") {
        m_flowControl = static_cast<QSerialPort::FlowControl>(value.toInt());
        if (isOpen()) {
            return m_serialPort->setFlowControl(m_flowControl);
        }
        return true;
    } else if (key == "portName") {
        if (isOpen()) {
            qWarning() << "[SerialDevice]" << m_deviceId << "Cannot change port name while open";
            return false;
        }
        m_serialPort->setPortName(value.toString());
        return true;
    }
    
    qWarning() << "[SerialDevice]" << m_deviceId << "Unknown parameter:" << key;
    return false;
}

QVariant SerialDevice::getParameter(const QString &key) const {
    if (key == "baudRate") {
        return m_baudRate;
    } else if (key == "dataBits") {
        return static_cast<int>(m_dataBits);
    } else if (key == "parity") {
        return static_cast<int>(m_parity);
    } else if (key == "stopBits") {
        return static_cast<int>(m_stopBits);
    } else if (key == "flowControl") {
        return static_cast<int>(m_flowControl);
    } else if (key == "portName") {
        return m_serialPort->portName();
    }
    
    return QVariant();
}

void SerialDevice::onReadyRead() {
    QByteArray data = m_serialPort->readAll();
    if (!data.isEmpty()) {
        qDebug() << "[SerialDevice]" << m_deviceId << "Received" << data.size() << "bytes:" << data.toHex(' ');
        emit dataReceived(data);
    }
}

void SerialDevice::onErrorOccurred(QSerialPort::SerialPortError error) {
    if (error == QSerialPort::NoError) {
        return;
    }
    
    QString errorMsg = m_serialPort->errorString();
    qWarning() << "[SerialDevice]" << m_deviceId << "Error:" << errorMsg;
    emit errorOccurred(errorMsg);
}

