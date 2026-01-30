#pragma once
#include <QObject>
#include <QVariant>

/**
 * 设备抽象接口
 * 
 * 为什么需要这个：
 * 1. 串口/Modbus/CAN 都是"设备"，统一接口
 * 2. 方便 Mock 设备（测试时不需要真实硬件）
 * 3. 设备可以热插拔（USB 串口）
 * 
 * 设计模式：
 * - 策略模式（Strategy Pattern）
 * - 不同设备类型有不同的实现策略
 */
class IDevice : public QObject {
    Q_OBJECT
public:
    enum class DeviceType {
        Serial,
        Modbus,
        CAN,
        Virtual  // 用于测试
    };
    Q_ENUM(DeviceType)

    explicit IDevice(QObject *parent = nullptr) : QObject(parent) {}
    virtual ~IDevice() = default;

    // 设备标识
    virtual QString deviceId() const = 0;
    virtual DeviceType deviceType() const = 0;

    // 生命周期
    virtual bool open() = 0;
    virtual void close() = 0;
    virtual bool isOpen() const = 0;

    // 读写操作（同步）
    // 注意：如果需要异步操作，使用 dataReceived 信号
    virtual bool write(const QByteArray &data) = 0;
    virtual QByteArray read(int maxSize = -1) = 0;

    // 参数设置（如波特率、超时等）
    virtual bool setParameter(const QString &key, const QVariant &value) = 0;
    virtual QVariant getParameter(const QString &key) const = 0;

signals:
    // 数据到达（异步通知）
    void dataReceived(const QByteArray &data);
    
    // 错误
    void errorOccurred(const QString &error);
    
    // 状态变化
    void stateChanged(bool isOpen);
};

