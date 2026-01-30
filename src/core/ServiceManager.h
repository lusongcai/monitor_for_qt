#pragma once
#include <QObject>
#include <QMap>
#include <memory>
#include "IService.h"

/**
 * 服务容器 - 管理所有服务的生命周期
 * 
 * 为什么需要这个：
 * 1. 避免全局单例满天飞（单例难测试、难维护）
 * 2. 统一初始化顺序（设备管理器 -> 指令分发器 -> TCP 服务器）
 * 3. 统一错误处理和日志
 * 4. 方便测试时替换实现（依赖注入）
 * 
 * 使用方式：
 *   ServiceManager::instance().registerService("DeviceManager", deviceManager);
 *   auto *dm = ServiceManager::instance().getService<DeviceManager>("DeviceManager");
 */
class ServiceManager : public QObject {
    Q_OBJECT
public:
    static ServiceManager& instance();

    // 注册服务（转移所有权）
    template<typename T>
    void registerService(const QString &name, T *service) {
        m_services[name] = std::shared_ptr<IService>(service);
        m_serviceOrder.append(name);
    }

    // 获取服务（不转移所有权）
    template<typename T>
    T* getService(const QString &name) {
        auto it = m_services.find(name);
        if (it != m_services.end()) {
            return dynamic_cast<T*>(it.value().get());
        }
        return nullptr;
    }

    // 启动所有服务（按注册顺序）
    bool startAll();
    
    // 停止所有服务（按注册逆序）
    void stopAll();

private:
    ServiceManager() = default;
    ~ServiceManager() = default;
    ServiceManager(const ServiceManager&) = delete;
    ServiceManager& operator=(const ServiceManager&) = delete;

    QMap<QString, std::shared_ptr<IService>> m_services;
    QStringList m_serviceOrder;  // 记录注册顺序
};

