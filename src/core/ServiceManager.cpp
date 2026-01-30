#include "ServiceManager.h"
#include <QDebug>

ServiceManager& ServiceManager::instance() {
    static ServiceManager instance;
    return instance;
}

bool ServiceManager::startAll() {
    qInfo() << "Starting all services...";
    
    // 按注册顺序初始化
    for (const QString &name : m_serviceOrder) {
        auto it = m_services.find(name);
        if (it == m_services.end()) {
            continue;
        }
        
        IService *service = it.value().get();
        qInfo() << "Initializing service:" << name;
        
        if (!service->initialize()) {
            qCritical() << "Failed to initialize service:" << name;
            return false;
        }
    }
    
    // 按注册顺序启动
    for (const QString &name : m_serviceOrder) {
        auto it = m_services.find(name);
        if (it == m_services.end()) {
            continue;
        }
        
        IService *service = it.value().get();
        qInfo() << "Starting service:" << name;
        
        if (!service->start()) {
            qCritical() << "Failed to start service:" << name;
            return false;
        }
    }
    
    qInfo() << "All services started successfully";
    return true;
}

void ServiceManager::stopAll() {
    qInfo() << "Stopping all services...";
    
    // 按注册逆序停止（先启动的后停止）
    for (int i = m_serviceOrder.size() - 1; i >= 0; --i) {
        const QString &name = m_serviceOrder[i];
        auto it = m_services.find(name);
        if (it == m_services.end()) {
            continue;
        }
        
        IService *service = it.value().get();
        qInfo() << "Stopping service:" << name;
        service->stop();
    }
    
    // 按注册逆序清理
    for (int i = m_serviceOrder.size() - 1; i >= 0; --i) {
        const QString &name = m_serviceOrder[i];
        auto it = m_services.find(name);
        if (it == m_services.end()) {
            continue;
        }
        
        IService *service = it.value().get();
        qInfo() << "Cleaning up service:" << name;
        service->cleanup();
    }
    
    qInfo() << "All services stopped";
}

