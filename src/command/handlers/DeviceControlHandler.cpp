#include "DeviceControlHandler.h"
#include "../../device/DeviceManager.h"
#include "../../device/IDevice.h"
#include <QDebug>
#include <QJsonArray>

DeviceControlHandler::DeviceControlHandler(DeviceManager *deviceManager, QObject *parent)
    : ICommandHandler(parent)
    , m_deviceManager(deviceManager)
{
}

bool DeviceControlHandler::canHandle(const QString &commandType) const {
    return commandType.startsWith("device.");
}

void DeviceControlHandler::handle(const CommandContext &context) {
    qDebug() << "[DeviceControlHandler] Handling command:" << context.commandType;
    
    if (context.commandType == "device.write") {
        handleWrite(context);
    } else if (context.commandType == "device.read") {
        handleRead(context);
    } else if (context.commandType == "device.open") {
        handleOpen(context);
    } else if (context.commandType == "device.close") {
        handleClose(context);
    } else if (context.commandType == "device.list") {
        handleList(context);
    } else {
        emit handleError(context.connectionId, "Unknown device command: " + context.commandType);
    }
}

void DeviceControlHandler::handleWrite(const CommandContext &context) {
    QString deviceId = context.params["deviceId"].toString();
    QString dataHex = context.params["data"].toString();
    
    if (deviceId.isEmpty()) {
        emit handleError(context.connectionId, "Missing 'deviceId' parameter");
        return;
    }
    
    if (dataHex.isEmpty()) {
        emit handleError(context.connectionId, "Missing 'data' parameter");
        return;
    }
    
    IDevice *device = m_deviceManager->getDevice(deviceId);
    if (!device) {
        emit handleError(context.connectionId, "Device not found: " + deviceId);
        return;
    }
    
    if (!device->isOpen()) {
        emit handleError(context.connectionId, "Device not open: " + deviceId);
        return;
    }
    
    // 将十六进制字符串转为字节数组（支持空格分隔）
    QString cleanHex = dataHex.remove(' ');
    QByteArray data = QByteArray::fromHex(cleanHex.toLatin1());
    
    if (data.isEmpty()) {
        emit handleError(context.connectionId, "Invalid hex data");
        return;
    }
    
    if (device->write(data)) {
        QJsonObject resp = context.createResponse(true, "Write successful");
        resp["bytesWritten"] = data.size();
        emit responseReady(context.connectionId, resp);
    } else {
        emit handleError(context.connectionId, "Write failed");
    }
}

void DeviceControlHandler::handleRead(const CommandContext &context) {
    QString deviceId = context.params["deviceId"].toString();
    int maxSize = context.params["maxSize"].toInt(1024);
    
    if (deviceId.isEmpty()) {
        emit handleError(context.connectionId, "Missing 'deviceId' parameter");
        return;
    }
    
    IDevice *device = m_deviceManager->getDevice(deviceId);
    if (!device) {
        emit handleError(context.connectionId, "Device not found: " + deviceId);
        return;
    }
    
    if (!device->isOpen()) {
        emit handleError(context.connectionId, "Device not open: " + deviceId);
        return;
    }
    
    QByteArray data = device->read(maxSize);
    
    QJsonObject resp = context.createResponse(true, "Read successful");
    resp["data"] = QString(data.toHex(' '));  // 带空格的十六进制
    resp["bytesRead"] = data.size();
    emit responseReady(context.connectionId, resp);
}

void DeviceControlHandler::handleOpen(const CommandContext &context) {
    QString deviceId = context.params["deviceId"].toString();
    
    if (deviceId.isEmpty()) {
        emit handleError(context.connectionId, "Missing 'deviceId' parameter");
        return;
    }
    
    IDevice *device = m_deviceManager->getDevice(deviceId);
    if (!device) {
        emit handleError(context.connectionId, "Device not found: " + deviceId);
        return;
    }
    
    if (device->isOpen()) {
        emit responseReady(context.connectionId, 
                          context.createResponse(true, "Device already open"));
        return;
    }
    
    if (device->open()) {
        emit responseReady(context.connectionId, 
                          context.createResponse(true, "Device opened"));
    } else {
        emit handleError(context.connectionId, "Failed to open device");
    }
}

void DeviceControlHandler::handleClose(const CommandContext &context) {
    QString deviceId = context.params["deviceId"].toString();
    
    if (deviceId.isEmpty()) {
        emit handleError(context.connectionId, "Missing 'deviceId' parameter");
        return;
    }
    
    IDevice *device = m_deviceManager->getDevice(deviceId);
    if (!device) {
        emit handleError(context.connectionId, "Device not found: " + deviceId);
        return;
    }
    
    device->close();
    emit responseReady(context.connectionId, 
                      context.createResponse(true, "Device closed"));
}

void DeviceControlHandler::handleList(const CommandContext &context) {
    QStringList deviceIds = m_deviceManager->getAllDeviceIds();
    
    QJsonObject resp = context.createResponse(true, "Device list retrieved");
    QJsonArray devicesArray;
    
    for (const QString &deviceId : deviceIds) {
        IDevice *device = m_deviceManager->getDevice(deviceId);
        if (device) {
            QJsonObject deviceInfo;
            deviceInfo["deviceId"] = deviceId;
            deviceInfo["isOpen"] = device->isOpen();
            deviceInfo["type"] = static_cast<int>(device->deviceType());
            devicesArray.append(deviceInfo);
        }
    }
    
    resp["devices"] = devicesArray;
    resp["count"] = devicesArray.size();
    
    emit responseReady(context.connectionId, resp);
}

