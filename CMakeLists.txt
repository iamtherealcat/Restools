# The second way to build beside Restools.sln:
#   cmake -S . -B build/cmake -A x64
#   cmake --build build/cmake --config Release
cmake_minimum_required(VERSION 3.21)
project(Restools LANGUAGES CXX RC)
if(NOT MSVC)
    message(FATAL_ERROR "Build with the C++ compiler of Visual Studio 2022 or newer.")
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")     # the program starts on a PC without the C++ runtime

add_library(imgui STATIC
    thirdparty/imgui/imgui.cpp
    thirdparty/imgui/imgui_draw.cpp
    thirdparty/imgui/imgui_impl_dx11.cpp
    thirdparty/imgui/imgui_impl_win32.cpp
    thirdparty/imgui/imgui_tables.cpp
    thirdparty/imgui/imgui_widgets.cpp)
target_include_directories(imgui PUBLIC thirdparty/imgui)
target_compile_options(imgui PRIVATE /MP)

add_executable(Restools WIN32
    framework/main.cpp
    framework/helpers/market.cpp
    framework/gui.cpp
    framework/helpers/overlay.cpp
    framework/helpers/pages.cpp
    framework/helpers/panels.cpp
    framework/helpers/preview.cpp
    framework/helpers/profile.cpp
    framework/helpers/skin_editor.cpp
    framework/helpers/submenus.cpp
    framework/helpers/weapon.cpp
    framework/widgets/controls.cpp
    framework/widgets/picker.cpp
    framework/widgets/popups.cpp
    framework/widgets/rows.cpp
    framework/widgets/settings.cpp
    framework/widgets/tiles.cpp
    framework/settings/model.cpp
    framework/settings/skins.cpp
    framework/settings/theme.cpp
    framework/helpers/effects.cpp
    framework/helpers/figure.cpp
    framework/helpers/grade.cpp
    framework/helpers/rifle.cpp
    framework/helpers/stage.cpp
    framework/helpers/weather.cpp
    framework/helpers/host.cpp
    framework/helpers/gpu.cpp
    framework/helpers/scene.cpp
    framework/helpers/canvas.cpp
    framework/helpers/kern.cpp
    framework/helpers/shape.cpp
    framework/data/scene.rc
    framework/data/panels.rc
    framework/data/menu.rc
    framework/data/app.rc)
target_include_directories(Restools PRIVATE framework framework/headers framework/settings framework/data framework/data/fonts)
target_compile_definitions(Restools PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
target_compile_options(Restools PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/utf-8> $<$<COMPILE_LANGUAGE:CXX>:/W4> $<$<COMPILE_LANGUAGE:CXX>:/MP>)
target_link_libraries(Restools PRIVATE imgui d3d11 dxgi d3dcompiler dcomp dwmapi windowscodecs ole32 shell32)
set_target_properties(Restools PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin/$<CONFIG>")
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT Restools)

# fonts, pictures and shaders are part of the program: a change of them builds it again
file(GLOB_RECURSE embedded CONFIGURE_DEPENDS framework/data/*)
list(FILTER embedded EXCLUDE REGEX "\\.rc$")
set_source_files_properties(framework/data/scene.rc framework/data/panels.rc framework/data/menu.rc framework/data/app.rc PROPERTIES OBJECT_DEPENDS "${embedded}")
