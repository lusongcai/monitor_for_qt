#pragma once
#include "../core/IService.h"
#include "IDevice.h"
#include <QMap>
#include <memory>

/**
 * 设备管理器 - 统一设备访问入口
 * 
 * 职责：
 * 1. 管理所有设备实例
 * 2. 提供设备查找
 * 3. 处理设备热插拔（后续扩展）
 * 4. 设备状态监控
 * 
 * 设计理由：
 * - 集中管理避免设备实例散落各处
 * - 统一生命周期管理（随服务启动/停止）
 * - 方便实现设备池（复用设备连接）
 */
class DeviceManager : public IService {
    Q_OBJECT
public:
    explicit DeviceManager(QObject *parent = nullptr);
    ~DeviceManager() override;

    bool initialize() override;
    bool start() override;
    void stop() override;
    void cleanup() override;

    // 注册设备（转移所有权）
    bool registerDevice(const QString &deviceId, IDevice *device);
    
    // 获取设备（不转移所有权）
    IDevice* getDevice(const QString &deviceId);
    
    // 移除设备
    void removeDevice(const QString &deviceId);
    
    // 获取所有设备 ID
    QStringList getAllDeviceIds() const;
    
    // 获取设备数量
    int deviceCount() const { return m_devices.size(); }

signals:
    // 设备注册/移除
    void deviceRegistered(const QString &deviceId);
    void deviceRemoved(const QString &deviceId);

private slots:
    void onDeviceError(const QString &error);
    void onDeviceStateChanged(bool isOpen);

private:
    QMap<QString, std::shared_ptr<IDevice>> m_devices;
};

