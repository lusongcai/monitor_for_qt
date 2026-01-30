QT += core network serialport
QT -= gui

CONFIG += c++17 console
CONFIG -= app_bundle

# 定义应用程序信息
TARGET = monitorx3
TEMPLATE = app

# 源文件
SOURCES += \
    src/main.cpp \
    src/core/ServiceManager.cpp \
    src/network/TcpServer.cpp \
    src/network/TcpConnection.cpp \
    src/command/CommandDispatcher.cpp \
    src/command/handlers/DeviceControlHandler.cpp \
    src/device/DeviceManager.cpp \
    src/device/serial/SerialDevice.cpp

# 头文件
HEADERS += \
    src/core/IService.h \
    src/core/ServiceManager.h \
    src/network/TcpServer.h \
    src/network/TcpConnection.h \
    src/command/CommandContext.h \
    src/command/ICommandHandler.h \
    src/command/CommandDispatcher.h \
    src/command/handlers/DeviceControlHandler.h \
    src/device/IDevice.h \
    src/device/DeviceManager.h \
    src/device/serial/SerialDevice.h

# 包含路径
INCLUDEPATH += src

# 默认部署规则
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

# Windows 特定设置
win32 {
    # 保留控制台窗口
    CONFIG += console
}

# 编译器警告
QMAKE_CXXFLAGS += -Wall

# 输出目录
DESTDIR = $$PWD/bin
OBJECTS_DIR = $$PWD/build/obj
MOC_DIR = $$PWD/build/moc
RCC_DIR = $$PWD/build/rcc
UI_DIR = $$PWD/build/ui

