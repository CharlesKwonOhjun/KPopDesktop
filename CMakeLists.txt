cmake_minimum_required(VERSION 3.20)
project(KPopDesktop LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(/utf-8)

add_executable(KPopDesktop WIN32
    src/main.cpp
    src/Config.cpp
    src/MonitorHelper.cpp
    src/OverlayWindow.cpp
    src/SettingsWindow.cpp
    src/WindowStore.cpp
    src/HotkeyManager.cpp
    src/DesktopController.cpp
    src/OsdWindow.cpp
    resources/app.rc
)

target_include_directories(KPopDesktop PRIVATE include)
target_link_libraries(KPopDesktop PRIVATE dwmapi)
