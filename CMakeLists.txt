cmake_minimum_required(VERSION 3.20)
project(ImGuiBlueLoader LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.91.5
)
FetchContent_MakeAvailable(imgui)

add_library(imgui_dx11 STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_win32.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_dx11.cpp
)

target_include_directories(imgui_dx11 PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)

add_executable(ImGuiBlueLoader WIN32
    src/main.cpp
    src/audio/SoundFX.cpp
    src/core/ConfigManager.cpp
    src/core/SystemMonitor.cpp
    src/ui/Theme.cpp
    src/ui/AnimatedBg.cpp
    src/ui/TextureGen.cpp
    src/ui/SilkBackground.cpp
    src/ui/LoaderUI.cpp
)

target_include_directories(ImGuiBlueLoader PRIVATE src)
set_target_properties(ImGuiBlueLoader PROPERTIES OUTPUT_NAME "AuraXiters")

target_link_libraries(ImGuiBlueLoader PRIVATE
    imgui_dx11
    d3d11
    dxgi
    d3dcompiler
    dwmapi
    windowscodecs
    ole32
    winmm
)

add_custom_command(TARGET ImGuiBlueLoader POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:ImGuiBlueLoader>/assets"
)

if(MSVC)
    target_compile_options(ImGuiBlueLoader PRIVATE /W4 /utf-8)
endif()

add_executable(ImGuiUIEditor WIN32
    src/editor_main.cpp
    src/editor/EditorUI.cpp
    src/editor/CodeExporter.cpp
    src/ui/Theme.cpp
)

target_include_directories(ImGuiUIEditor PRIVATE src)

target_link_libraries(ImGuiUIEditor PRIVATE
    imgui_dx11
    d3d11
    dxgi
    d3dcompiler
)

if(MSVC)
    target_compile_options(ImGuiUIEditor PRIVATE /W4 /utf-8)
endif()
