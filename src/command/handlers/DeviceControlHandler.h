#pragma once
#include "../ICommandHandler.h"

class DeviceManager;

/**
 * 设备控制指令处理器
 * 
 * 处理指令示例：
 * {
 *   "command": "device.write",
 *   "params": {
 *     "deviceId": "serial0",
 *     "data": "01 03 00 00 00 0A"
 *   }
 * }
 * 
 * {
 *   "command": "device.read",
 *   "params": {
 *     "deviceId": "serial0",
 *     "maxSize": 1024
 *   }
 * }
 * 
 * {
 *   "command": "device.open",
 *   "params": {
 *     "deviceId": "serial0"
 *   }
 * }
 * 
 * {
 *   "command": "device.close",
 *   "params": {
 *     "deviceId": "serial0"
 *   }
 * }
 */
class DeviceControlHandler : public ICommandHandler {
    Q_OBJECT
public:
    explicit DeviceControlHandler(DeviceManager *deviceManager, QObject *parent = nullptr);

    bool canHandle(const QString &commandType) const override;
    void handle(const CommandContext &context) override;

private:
    DeviceManager *m_deviceManager;
    
    // 具体操作
    void handleWrite(const CommandContext &context);
    void handleRead(const CommandContext &context);
    void handleOpen(const CommandContext &context);
    void handleClose(const CommandContext &context);
    void handleList(const CommandContext &context);
};

