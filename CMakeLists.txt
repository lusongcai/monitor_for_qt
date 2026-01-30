cmake_minimum_required(VERSION 3.16)
project(monitorx3 VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Qt 模块
find_package(Qt6 COMPONENTS Core Network SerialPort QUIET)
if (NOT Qt6_FOUND)
    find_package(Qt5 5.15 REQUIRED COMPONENTS Core Network SerialPort)
endif()

# 源文件
set(SOURCES
    src/main.cpp
    
    # Core
    src/core/ServiceManager.cpp
    
    # Network
    src/network/TcpServer.cpp
    src/network/TcpConnection.cpp
    
    # Command
    src/command/CommandDispatcher.cpp
    src/command/handlers/DeviceControlHandler.cpp
    
    # Device
    src/device/DeviceManager.cpp
    src/device/serial/SerialDevice.cpp
)

set(HEADERS
    # Core
    src/core/IService.h
    src/core/ServiceManager.h
    
    # Network
    src/network/TcpServer.h
    src/network/TcpConnection.h
    
    # Command
    src/command/CommandDispatcher.h
    src/command/CommandContext.h
    src/command/ICommandHandler.h
    src/command/handlers/DeviceControlHandler.h
    
    # Device
    src/device/IDevice.h
    src/device/DeviceManager.h
    src/device/serial/SerialDevice.h
)

# 可执行文件
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# 链接 Qt 库
if (Qt6_FOUND)
    target_link_libraries(${PROJECT_NAME} PRIVATE
        Qt6::Core
        Qt6::Network
        Qt6::SerialPort
    )
else()
    target_link_libraries(${PROJECT_NAME} PRIVATE
        Qt5::Core
        Qt5::Network
        Qt5::SerialPort
    )
endif()

# 包含目录
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# 编译选项
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4 /utf-8)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
endif()

# 安装规则
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
)

# 平台特定设置
if(WIN32)
    # Windows 特定设置
    set_target_properties(${PROJECT_NAME} PROPERTIES
        WIN32_EXECUTABLE OFF  # 保留控制台窗口
    )
elseif(ANDROID)
    # Android 特定设置
    set_target_properties(${PROJECT_NAME} PROPERTIES
        QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
    )
endif()

# 测试（可选）
option(BUILD_TESTS "Build tests" OFF)
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

