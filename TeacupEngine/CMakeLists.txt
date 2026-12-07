cmake_minimum_required(VERSION 3.25)
project(TeacupEngine LANGUAGES CXX)

find_package(Vulkan REQUIRED)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Keep DLLs and the SandBox exe in the same directory.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")

set(SPDLOG_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/TeacupEngine/vendor/spdlog/include")
set(SDL3_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/TeacupEngine/vendor/SDL3")
set(SDL3_DLL "${SDL3_ROOT}/lib/x64/SDL3.dll")
set(IMGUI_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/TeacupEngine/vendor/imgui/imgui-1.93.1")

add_library(SDL3::SDL3 SHARED IMPORTED)
set_target_properties(SDL3::SDL3 PROPERTIES
    IMPORTED_LOCATION "${SDL3_ROOT}/lib/x64/SDL3.dll"
    IMPORTED_IMPLIB "${SDL3_ROOT}/lib/x64/SDL3.lib"
    INTERFACE_INCLUDE_DIRECTORIES "${SDL3_ROOT}/include"
)

add_library(imgui STATIC
    "${IMGUI_ROOT}/imgui.cpp"
    "${IMGUI_ROOT}/imgui_demo.cpp"
    "${IMGUI_ROOT}/imgui_draw.cpp"
    "${IMGUI_ROOT}/imgui_tables.cpp"
    "${IMGUI_ROOT}/imgui_widgets.cpp"
    "${IMGUI_ROOT}/backends/imgui_impl_sdl3.cpp"
    "${IMGUI_ROOT}/backends/imgui_impl_sdlrenderer3.cpp"
    "${IMGUI_ROOT}/backends/imgui_impl_vulkan.cpp"
)

target_include_directories(imgui PUBLIC
    "${IMGUI_ROOT}"
    "${IMGUI_ROOT}/backends"
)

target_compile_features(imgui PUBLIC cxx_std_17)
target_link_libraries(imgui PUBLIC SDL3::SDL3 Vulkan::Vulkan)

if(MSVC)
    target_compile_options(imgui PRIVATE /utf-8)
endif()

file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/TeacupEngine/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/TeacupEngine/src/*.h"
)

add_library(TeacupEngine SHARED ${ENGINE_SOURCES}
        TeacupEngine/src/Core/Debug/Assert.h
        TeacupEngine/src/Core/Time/TeaTime.cpp
        TeacupEngine/src/Core/Time/TeaTime.h
        TeacupEngine/src/Core/Events/KeyEvent.h
        TeacupEngine/src/Core/Events/MouseEvent.h
        TeacupEngine/src/Core/Input/MouseCode.h
        TeacupEngine/src/Core/Layer/Layer.h
        TeacupEngine/src/Core/Layer/LayerStack.cpp
        TeacupEngine/src/Core/Layer/LayerStack.h
        TeacupEngine/src/Core/Layer/TestLayer.h
        TeacupEngine/src/UI/Theme/EditorStyle.cpp
        TeacupEngine/src/UI/Theme/EditorStyle.h
        TeacupEngine/src/Platform/Vulkan/VulkanDevice.cpp
        TeacupEngine/src/Platform/Vulkan/VulkanDevice.h
        TeacupEngine/src/Platform/Vulkan/VulkanPipeline.cpp
        TeacupEngine/src/Platform/Vulkan/VulkanPipeline.h)

target_include_directories(TeacupEngine
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/TeacupEngine/src"
        "${SPDLOG_INCLUDE_DIR}"
    PRIVATE
        "${SDL3_ROOT}/include"
)

target_compile_definitions(TeacupEngine
    PUBLIC TC_PLATFORM_WINDOWS
        $<$<CONFIG:Debug>:TC_DEBUG>
    PRIVATE TC_BUILD_DLL
)

target_link_libraries(TeacupEngine PRIVATE SDL3::SDL3 imgui)

add_executable(SandBox
    "${CMAKE_CURRENT_SOURCE_DIR}/SandBox/Sandbox.cpp"
)

target_compile_definitions(SandBox PRIVATE TC_PLATFORM_WINDOWS)
target_link_libraries(SandBox PRIVATE TeacupEngine)

if(MSVC)
    target_compile_options(TeacupEngine PRIVATE /utf-8 /MP)
    target_compile_options(SandBox PRIVATE /utf-8 /MP)
endif()

add_custom_command(TARGET SandBox POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${SDL3_DLL}"
        "$<TARGET_FILE_DIR:SandBox>"
    COMMENT "Copying SDL3.dll next to SandBox.exe"
)

set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT SandBox)
