#include "DeviceManager.h"
#include <QDebug>

DeviceManager::DeviceManager(QObject *parent)
    : IService(parent)
{
}

DeviceManager::~DeviceManager() {
    cleanup();
}

bool DeviceManager::initialize() {
    qInfo() << "[DeviceManager] Initializing...";
    return true;
}

bool DeviceManager::start() {
    qInfo() << "[DeviceManager] Started with" << m_devices.size() << "devices";
    return true;
}

void DeviceManager::stop() {
    qInfo() << "[DeviceManager] Stopping...";
    
    // 关闭所有设备
    for (auto &device : m_devices) {
        if (device->isOpen()) {
            qInfo() << "[DeviceManager] Closing device:" << device->deviceId();
            device->close();
        }
    }
}

void DeviceManager::cleanup() {
    qInfo() << "[DeviceManager] Cleaning up...";
    m_devices.clear();
}

bool DeviceManager::registerDevice(const QString &deviceId, IDevice *device) {
    if (!device) {
        qWarning() << "[DeviceManager] Attempted to register null device";
        return false;
    }
    
    if (m_devices.contains(deviceId)) {
        qWarning() << "[DeviceManager] Device already registered:" << deviceId;
        return false;
    }
    
    // 连接设备信号
    connect(device, &IDevice::errorOccurred, this, &DeviceManager::onDeviceError);
    connect(device, &IDevice::stateChanged, this, &DeviceManager::onDeviceStateChanged);
    
    m_devices[deviceId] = std::shared_ptr<IDevice>(device);
    
    qInfo() << "[DeviceManager] Registered device:" << deviceId 
            << "Type:" << static_cast<int>(device->deviceType());
    
    emit deviceRegistered(deviceId);
    return true;
}

IDevice* DeviceManager::getDevice(const QString &deviceId) {
    auto it = m_devices.find(deviceId);
    if (it != m_devices.end()) {
        return it.value().get();
    }
    return nullptr;
}

void DeviceManager::removeDevice(const QString &deviceId) {
    auto it = m_devices.find(deviceId);
    if (it != m_devices.end()) {
        IDevice *device = it.value().get();
        
        // 先关闭设备
        if (device->isOpen()) {
            device->close();
        }
        
        // 断开信号
        disconnect(device, nullptr, this, nullptr);
        
        // 移除
        m_devices.erase(it);
        
        qInfo() << "[DeviceManager] Removed device:" << deviceId;
        emit deviceRemoved(deviceId);
    }
}

QStringList DeviceManager::getAllDeviceIds() const {
    return m_devices.keys();
}

void DeviceManager::onDeviceError(const QString &error) {
    auto *device = qobject_cast<IDevice*>(sender());
    if (device) {
        qWarning() << "[DeviceManager] Device error:" << device->deviceId() << error;
    }
}

void DeviceManager::onDeviceStateChanged(bool isOpen) {
    auto *device = qobject_cast<IDevice*>(sender());
    if (device) {
        qInfo() << "[DeviceManager] Device state changed:" << device->deviceId() 
                << (isOpen ? "OPEN" : "CLOSED");
    }
}

