#pragma once
#include <QObject>

/**
 * 所有服务的基类接口
 * 统一生命周期管理：init -> start -> stop -> cleanup
 * 
 * 设计理由：
 * 1. 统一服务启动/停止流程
 * 2. 方便 ServiceManager 批量管理
 * 3. 强制每个服务实现生命周期方法
 */
class IService : public QObject {
    Q_OBJECT
public:
    explicit IService(QObject *parent = nullptr) : QObject(parent) {}
    virtual ~IService() = default;

    // 初始化资源（不启动）- 如分配内存、加载配置
    virtual bool initialize() = 0;
    
    // 启动服务 - 如开始监听端口、启动线程
    virtual bool start() = 0;
    
    // 停止服务 - 如停止监听、停止线程
    virtual void stop() = 0;
    
    // 清理资源 - 如释放内存、关闭文件
    virtual void cleanup() = 0;

signals:
    // 服务错误信号
    void errorOccurred(const QString &error);
};

