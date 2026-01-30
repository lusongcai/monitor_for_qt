#pragma once
#include "../IDevice.h"
#include <QSerialPort>

/**
 * 串口设备实现
 * 
 * 封装 QSerialPort，提供统一的设备接口
 * 
 * 参数支持：
 * - "portName": 串口名称（如 "COM1" 或 "/dev/ttyUSB0"）
 * - "baudRate": 波特率（如 9600, 115200）
 * - "dataBits": 数据位（5, 6, 7, 8）
 * - "parity": 校验位（0=None, 2=Even, 3=Odd）
 * - "stopBits": 停止位（1, 2）
 * - "flowControl": 流控（0=None, 1=Hardware, 2=Software）
 */
class SerialDevice : public IDevice {
    Q_OBJECT
public:
    explicit SerialDevice(const QString &deviceId, const QString &portName, QObject *parent = nullptr);
    ~SerialDevice() override;

    QString deviceId() const override { return m_deviceId; }
    DeviceType deviceType() const override { return DeviceType::Serial; }

    bool open() override;
    void close() override;
    bool isOpen() const override;

    bool write(const QByteArray &data) override;
    QByteArray read(int maxSize = -1) override;

    bool setParameter(const QString &key, const QVariant &value) override;
    QVariant getParameter(const QString &key) const override;

private slots:
    void onReadyRead();
    void onErrorOccurred(QSerialPort::SerialPortError error);

private:
    QString m_deviceId;
    QSerialPort *m_serialPort;
    
    // 默认参数
    qint32 m_baudRate = 9600;
    QSerialPort::DataBits m_dataBits = QSerialPort::Data8;
    QSerialPort::Parity m_parity = QSerialPort::NoParity;
    QSerialPort::StopBits m_stopBits = QSerialPort::OneStop;
    QSerialPort::FlowControl m_flowControl = QSerialPort::NoFlowControl;
};

