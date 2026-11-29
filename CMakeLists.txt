cmake_minimum_required(VERSION 3.21)
project(DolbySwitch VERSION 1.0.0 LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Static CRT: a single self-contained .exe, no Visual C++ redistributable needed.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_executable(DolbySwitch WIN32
    src/main.cpp
    src/dolby_store.cpp
    src/dolby_app.cpp
    src/auto_detect.cpp
    src/config.cpp
    src/tray_icon.cpp
    res/app.rc
    res/app.manifest
)

target_compile_definitions(DolbySwitch PRIVATE
    UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX
    _WIN32_WINNT=0x0A00 WINVER=0x0A00)

target_compile_options(DolbySwitch PRIVATE /W4 /permissive- /utf-8 /EHsc /Zc:__cplusplus /bigobj
    $<$<CONFIG:Release>:/O1 /Gy /GL>)
target_link_options(DolbySwitch PRIVATE
    $<$<CONFIG:Release>:/LTCG /OPT:REF /OPT:ICF>)

target_link_libraries(DolbySwitch PRIVATE
    mmdevapi ole32 oleaut32 propsys shell32 shlwapi user32 advapi32 gdiplus uiautomationcore windowsapp)
