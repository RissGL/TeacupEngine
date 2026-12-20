cmake_minimum_required(VERSION 3.25)
project(TeacupEngine LANGUAGES CXX)

option(TC_FORCE_SHADER_RECOMPILE
       "Recompile all GLSL shaders on every build"
       OFF)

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
set(GLM_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/TeacupEngine/vendor/glm")

# GLM is header-only here: don't build its tests, install rules, or static library.
set(GLM_BUILD_LIBRARY OFF CACHE BOOL "" FORCE)
set(GLM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLM_BUILD_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory("${GLM_ROOT}" glm)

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
        TeacupEngine/src/Core/Editor/Theme/EditorStyle.cpp
        TeacupEngine/src/Core/Editor/Theme/EditorStyle.h
        TeacupEngine/src/Platform/Vulkan/Base/VulkanDevice.cpp
        TeacupEngine/src/Platform/Vulkan/Base/VulkanDevice.h
        TeacupEngine/src/Platform/Vulkan/VulkanPipeline.cpp
        TeacupEngine/src/Platform/Vulkan/VulkanPipeline.h
        TeacupEngine/src/Platform/Vulkan/VulkanRender.cpp
        TeacupEngine/src/Platform/Vulkan/VulkanRender.h
        TeacupEngine/src/Platform/Vulkan/VulkanSwapChain.cpp
        TeacupEngine/src/Platform/Vulkan/VulkanSwapChain.h
        TeacupEngine/src/Platform/Vulkan/Base/VulkanContext.cpp
        TeacupEngine/src/Platform/Vulkan/Base/VulkanContext.h
        TeacupEngine/src/Platform/Vulkan/VulkanMesh.cpp
        TeacupEngine/src/Platform/Vulkan/VulkanMesh.h
        TeacupEngine/src/Platform/Vulkan/VulkanFrameBufferSet.cpp
        TeacupEngine/src/Platform/Vulkan/VulkanFrameBufferSet.h
        TeacupEngine/src/Platform/Vulkan/VulkanRenderPass.cpp
        TeacupEngine/src/Platform/Vulkan/VulkanRenderPass.h
        TeacupEngine/src/Platform/Vulkan/VulkanFrameContext.cpp
        TeacupEngine/src/Platform/Vulkan/VulkanFrameContext.h
        TeacupEngine/src/Platform/Vulkan/PushConstants.h
        TeacupEngine/src/Core/UI/Imgui/ImguiLayer.cpp
        TeacupEngine/src/Core/UI/Imgui/ImguiLayer.h
        TeacupEngine/src/Core/Editor/EditorLayer.cpp
        TeacupEngine/src/Core/Editor/EditorLayer.h
        TeacupEngine/src/Platform/Vulkan/Buffer/VulkanBuffer.cpp
        TeacupEngine/src/Platform/Vulkan/Buffer/VulkanBuffer.h
        TeacupEngine/src/Core/Renderer/Renderer2D.cpp
        TeacupEngine/src/Core/Renderer/Renderer2D.h
        TeacupEngine/src/Core/Camera/Camera.h
        TeacupEngine/src/Core/Camera/CameraSystem.h
        TeacupEngine/src/Platform/Vulkan/VulkanTexture2D.cpp
        TeacupEngine/src/Platform/Vulkan/VulkanTexture2D.h
        TeacupEngine/src/Core/ECS/Scene2D.cpp
        TeacupEngine/src/Core/ECS/Scene2D.h
        TeacupEngine/src/Core/Renderer/SceneRenderer2D.cpp
        TeacupEngine/src/Core/Renderer/SceneRenderer2D.h
        TeacupEngine/src/Core/ECS/ECS/SparseSet.h
        TeacupEngine/src/Core/ECS/ECS/ECSWorld.h
        TeacupEngine/src/Core/ECS/ECS/ECSCommands.h
        TeacupEngine/src/Core/ECS/ECS/ECSResources.h
        TeacupEngine/src/Core/ECS/ECS/ECSQueryer.h
        TeacupEngine/src/Platform/Vulkan/VulkanGBuffer.cpp
        TeacupEngine/src/Platform/Vulkan/VulkanGBuffer.h
        TeacupEngine/src/Core/Renderer/RenderPipeline2D.cpp
        TeacupEngine/src/Core/Renderer/RenderPipeline2D.h
        TeacupEngine/src/Platform/Vulkan/VulkanGIProbePass.cpp
        TeacupEngine/src/Platform/Vulkan/VulkanGIProbePass.h)

target_include_directories(TeacupEngine
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/TeacupEngine/src"
        "${SPDLOG_INCLUDE_DIR}"
    PRIVATE
        "${SDL3_ROOT}/include"
)

# Imported targets (including Vulkan::Vulkan) have their include directories
# treated as SYSTEM by default, which MSVC receives as -external:I. CLion does
# not index those external headers reliably. Keep imported includes normal for
# this target so IDE navigation and completion work.
set_target_properties(TeacupEngine PROPERTIES
    NO_SYSTEM_FROM_IMPORTED TRUE
)

# Also add the Vulkan SDK include directory explicitly as a normal include.
if(Vulkan_INCLUDE_DIRS)
    target_include_directories(TeacupEngine PRIVATE ${Vulkan_INCLUDE_DIRS})
elseif(Vulkan_INCLUDE_DIR)
    target_include_directories(TeacupEngine PRIVATE ${Vulkan_INCLUDE_DIR})
endif()

target_compile_definitions(TeacupEngine
    PUBLIC TC_PLATFORM_WINDOWS
        $<$<CONFIG:Debug>:TC_DEBUG>
    PRIVATE TC_BUILD_DLL
)

target_link_libraries(TeacupEngine
    PUBLIC
        SDL3::SDL3
        glm::glm-header-only
    PRIVATE
        imgui
        Vulkan::Vulkan
)

add_executable(SandBox
    "${CMAKE_CURRENT_SOURCE_DIR}/SandBox/Sandbox.cpp"
)

target_compile_definitions(SandBox PRIVATE TC_PLATFORM_WINDOWS)
target_link_libraries(SandBox PRIVATE TeacupEngine)

if(MSVC)
    target_compile_options(TeacupEngine PRIVATE /utf-8 /MP)
    target_compile_options(SandBox PRIVATE /utf-8 /MP)
endif()

# ---------------------------------------------------------------------------
# GLSL -> SPIR-V
# ---------------------------------------------------------------------------
set(SHADER_DIR "${CMAKE_CURRENT_SOURCE_DIR}/TeacupEngine/src/Shaders")
set(SHADER_OUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/shaders")

if(NOT Vulkan_GLSLC_EXECUTABLE)
    set(Vulkan_GLSLC_EXECUTABLE "$ENV{VULKAN_SDK}/Bin/glslc.exe")
endif()

file(GLOB SHADER_SOURCES CONFIGURE_DEPENDS
    "${SHADER_DIR}/*.vert"
    "${SHADER_DIR}/*.frag"
    "${SHADER_DIR}/*.comp"
)

set(SHADER_SPV_FILES)

foreach(SHADER ${SHADER_SOURCES})
    get_filename_component(SHADER_NAME "${SHADER}" NAME)
    set(SHADER_SPV "${SHADER_OUT_DIR}/${SHADER_NAME}.spv")

    add_custom_command(
        OUTPUT "${SHADER_SPV}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${SHADER_OUT_DIR}"
        COMMAND "${Vulkan_GLSLC_EXECUTABLE}"
                --target-env=vulkan1.3
                -g
                -I "${SHADER_DIR}"
                "${SHADER}"
                -o "${SHADER_SPV}"
        DEPENDS
            "${SHADER}"
            "${SHADER_DIR}/sdf_common.glsl"
        COMMENT "Compiling ${SHADER_NAME} -> ${SHADER_NAME}.spv"
        VERBATIM
    )

    list(APPEND SHADER_SPV_FILES "${SHADER_SPV}")
endforeach()

add_custom_target(CompileShaders ALL DEPENDS ${SHADER_SPV_FILES})
add_dependencies(SandBox CompileShaders)

if(TC_FORCE_SHADER_RECOMPILE AND SHADER_SPV_FILES)
    add_custom_target(ForceRecompileShaders ALL
        COMMAND ${CMAKE_COMMAND} -E remove -f ${SHADER_SPV_FILES}
        COMMENT "Forcing shader recompilation"
        VERBATIM
    )

    add_dependencies(CompileShaders ForceRecompileShaders)
endif()

if(SHADER_SPV_FILES)
    add_custom_target(CopyShaders ALL
        COMMAND ${CMAKE_COMMAND} -E make_directory
                "$<TARGET_FILE_DIR:SandBox>/shaders"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${SHADER_SPV_FILES}
                "$<TARGET_FILE_DIR:SandBox>/shaders"
        DEPENDS CompileShaders
        COMMENT "Copying SPIR-V shaders next to SandBox.exe"
        VERBATIM
    )

    add_dependencies(SandBox CopyShaders)
endif()

add_custom_command(TARGET SandBox POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${SDL3_DLL}"
        "$<TARGET_FILE_DIR:SandBox>"
    COMMENT "Copying SDL3.dll next to SandBox.exe"
)

add_custom_command(TARGET SandBox POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/TeacupEngine/assets"
        "$<TARGET_FILE_DIR:SandBox>/assets"
    COMMENT "Copying assets next to SandBox.exe"
)

set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT SandBox)
