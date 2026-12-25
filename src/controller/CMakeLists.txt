# ============================================
# Controller层 - 业务逻辑层
# ============================================
# 职责：
#   - 协调Model、Parser、Communication三层
#   - 处理用户交互逻辑
#   - 管理电机控制状态
#
# 依赖：
#   - 依赖其他所有层级 (Model, Parser, Communication)
#   - 依赖 Qt::Core
# ============================================

set(CONTROLLER_SOURCES
    ../diagnostics/DiagnosticsWidget.cpp
    ../diagnostics/DiagnosticsWidget.h
    controller.cpp
    controller.h
    CameraGridWidget.cpp
    CameraGridWidget.h
    CO2DisplayWidget.cpp
    CO2DisplayWidget.h
    ControlPanelWidget.cpp
    ControlPanelWidget.h
    GamepadDisplayWidget.cpp
    GamepadDisplayWidget.h
    DisplayLayoutManager.cpp
    DisplayLayoutManager.h
    FfmpegRtspDecoder.cpp
    FfmpegRtspDecoder.h
    KeyboardController.cpp
    KeyboardController.h
    OperatorInputManager.cpp
    OperatorInputManager.h
    MotorRuntimeCarouselWidget.cpp
    MotorRuntimeCarouselWidget.h
    handlekey.cpp
    handlekey.h
    RtspPlayerWidget.cpp
    RtspPlayerWidget.h
    VideoFrameWidget.cpp
    VideoFrameWidget.h
    RobotAttitudeWidget.cpp
    RobotAttitudeWidget.h
    RobotViewModel.cpp
    RobotViewModel.h
    TelemetryPanelWidget.cpp
    TelemetryPanelWidget.h
    TcpConnectionDialog.cpp
    TcpConnectionDialog.h
    ProtocolLogFormatter.cpp
    ProtocolLogFormatter.h
)

# 创建静态库
add_library(controller_layer STATIC ${CONTROLLER_SOURCES})
target_compile_definitions(controller_layer PRIVATE HOST_REFERENCE_ROOT="${CMAKE_SOURCE_DIR}/ros2_ws_car")


# 链接依赖
target_link_libraries(controller_layer PUBLIC
    Qt6::Core
    Qt6::Widgets
    Qt6::Network
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickWidgets

    # 层级依赖
    communication_layer
    state_layer
    management_ui
    utils_layer

    # OpenCV 依赖（如果需要）
    # ${OpenCV_LIBS}  # 暂时注释，避免依赖问题
)

# 优先启用vendored SDL3作为跨平台手柄后端，未提供SDL3时自动回退系统SDL2
if(TARGET SDL3::SDL3)
    target_link_libraries(controller_layer PUBLIC SDL3::SDL3)
    target_compile_definitions(controller_layer PUBLIC USE_SDL3_GAMEPAD)
    message(STATUS "SDL3 gamepad backend enabled")
else()
    find_package(SDL2 QUIET)
    if(SDL2_FOUND)
        if(TARGET SDL2::SDL2)
            target_link_libraries(controller_layer PUBLIC SDL2::SDL2)
        else()
            target_include_directories(controller_layer PUBLIC ${SDL2_INCLUDE_DIRS})
            target_link_libraries(controller_layer PUBLIC ${SDL2_LIBRARIES})
        endif()
        target_compile_definitions(controller_layer PUBLIC USE_SDL2_GAMEPAD)
        message(STATUS "SDL2 gamepad backend enabled")
    else()
        message(STATUS "SDL3/SDL2 gamepad backend not found; using platform fallback only")
    endif()
endif()

# Windows平台链接XInput库（手柄驱动）
if(WIN32)
    target_link_libraries(controller_layer PUBLIC xinput)
endif()

# 设置包含目录
target_include_directories(controller_layer PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/src/communication
    ${CMAKE_SOURCE_DIR}/src/utils
)
