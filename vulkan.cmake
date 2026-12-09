include(FetchContent)

option(ENABLE_CPP20_MODULE "Enable C++ 20 module support for Vulkan" OFF)
add_definitions(-DDRIVER_3D_VK)
add_definitions(-DUSING_SDL)
if(ANDROID)
    # Android-specific settings
    add_definitions(-DPLATFORM_ANDROID)
#    find_package(game-activity REQUIRED CONFIG)
else()
    # Desktop-specific settings
    add_definitions(-DPLATFORM_DESKTOP)
#    find_package(glfw3 REQUIRED)
endif()
if (ENABLE_CPP20_MODULE)
    set(CMAKE_CXX_SCAN_FOR_MODULES ON)
endif ()

# ---------------------------------------------------------------------------
# SDL3 Dependency via FetchContent
# ---------------------------------------------------------------------------
set(SDL_TEST OFF CACHE BOOL "Disable SDL test suite" FORCE)
set(SDL_SHARED ON CACHE BOOL "Build SDL shared library" FORCE)
set(SDL_STATIC OFF CACHE BOOL "Build SDL static library" FORCE)

FetchContent_Declare(
        SDL3
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG        release-3.4.22
        GIT_SHALLOW    TRUE
)

# ---------------------------------------------------------------------------
# GLM Dependency via FetchContent
# ---------------------------------------------------------------------------
set(GLM_BUILD_TESTS OFF CACHE BOOL "Disable GLM tests" FORCE)

FetchContent_Declare(
        glm
        GIT_REPOSITORY https://github.com/g-truc/glm.git
        GIT_TAG        1.0.3
        GIT_SHALLOW    TRUE
)
include(FetchContent)
# This aims to provide similar functionality to the debug_draw of the DX12 counterpart
FetchContent_Declare(vkdd
        GIT_REPOSITORY https://github.com/qbart/vkdd
        GIT_TAG master)

# Populate dependencies
FetchContent_MakeAvailable(SDL3 glm vkdd)

# Resolve Vulkan/SDL before the Vulkan::cppm target below uses their variables
# and imported targets (find_package must run before ${Vulkan_INCLUDE_DIR} is read).
find_package(Vulkan REQUIRED) # Make sure the VULKAN_SDK variable is set.

set(VULKAN_HPP_INCLUDE_DIR "")
if (ANDROID AND NOT EXISTS "${Vulkan_INCLUDE_DIR}/vulkan/vulkan_raii.hpp")
    # Android NDK provides libvulkan.so and C headers, but does not ship Vulkan-Hpp (vulkan.hpp / vulkan_raii.hpp).
    if (DEFINED ENV{VULKAN_SDK} AND EXISTS "$ENV{VULKAN_SDK}/include/vulkan/vulkan_raii.hpp")
        set(VULKAN_HPP_INCLUDE_DIR "$ENV{VULKAN_SDK}/include")
    elseif (DEFINED ENV{HOME} AND EXISTS "$ENV{HOME}/vulkan-sdk/include/vulkan/vulkan_raii.hpp")
        set(VULKAN_HPP_INCLUDE_DIR "$ENV{HOME}/vulkan-sdk/include")
    else ()
        FetchContent_Declare(
                VulkanHeaders
                GIT_REPOSITORY https://github.com/KhronosGroup/Vulkan-Headers.git
                GIT_TAG v1.4.309
                GIT_SHALLOW TRUE
        )
        FetchContent_GetProperties(VulkanHeaders)
        if (NOT vulkanheaders_POPULATED)
            FetchContent_Populate(VulkanHeaders)
        endif ()
        set(VULKAN_HPP_INCLUDE_DIR "${vulkanheaders_SOURCE_DIR}/include")
    endif ()
endif ()

# ---------------------------------------------------------------------------
# Vulkan HPP configuration to use the more modern c++ vulkan api
# ---------------------------------------------------------------------------
if (ENABLE_CPP20_MODULE)
    add_library(VulkanCppModule)
    add_library(Vulkan::cppm ALIAS VulkanCppModule)

    target_compile_definitions(VulkanCppModule
            PUBLIC VULKAN_HPP_DISPATCH_LOADER_DYNAMIC=1 VULKAN_HPP_NO_STRUCT_CONSTRUCTORS=1
    )
    # Make consumers use "import vulkan;" from Globals.h instead of the headers.
    target_compile_definitions(VulkanCppModule INTERFACE USE_CPP20_MODULES)
    if (VULKAN_HPP_INCLUDE_DIR)
        target_include_directories(VulkanCppModule BEFORE PUBLIC "${VULKAN_HPP_INCLUDE_DIR}")
    endif ()
    target_include_directories(VulkanCppModule
            PUBLIC
            "${Vulkan_INCLUDE_DIR}"
    )
    target_link_libraries(VulkanCppModule
            PUBLIC
            Vulkan::Vulkan
    )

    set_target_properties(VulkanCppModule PROPERTIES CXX_STANDARD 20)

    # Add MSVC-specific compiler options for proper C++ module support
    if (MSVC)
        target_compile_options(VulkanCppModule PRIVATE
                /std:c++latest      # Use latest C++ standard for better module support
                /permissive-        # Standards conformance mode
                /Zc:__cplusplus     # Enable correct __cplusplus macro
                /EHsc               # Enable C++ exception handling
                /Zc:preprocessor    # Use conforming preprocessor
                /translateInclude   # Automatically translate #include to import for standard library
        )
    endif ()

    set(_vulkan_cppm_dir "${Vulkan_INCLUDE_DIR}")
    if (VULKAN_HPP_INCLUDE_DIR)
        set(_vulkan_cppm_dir "${VULKAN_HPP_INCLUDE_DIR}")
    endif ()

    target_sources(VulkanCppModule
            PUBLIC
            FILE_SET cxx_modules TYPE CXX_MODULES
            BASE_DIRS
            "${_vulkan_cppm_dir}"
            FILES
            "${_vulkan_cppm_dir}/vulkan/vulkan.cppm"
    )


    # Add the vulkan.cppm file directly as a source file
    target_sources(VulkanCppModule
            PRIVATE
            "${_vulkan_cppm_dir}/vulkan/vulkan.cppm"
    )
else ()
    # Create a dummy interface library when C++ 20 module is disabled
    add_library(VulkanCppModule INTERFACE)
    add_library(Vulkan::cppm ALIAS VulkanCppModule)
    if (VULKAN_HPP_INCLUDE_DIR)
        target_include_directories(VulkanCppModule BEFORE INTERFACE "${VULKAN_HPP_INCLUDE_DIR}")
    endif ()
    target_link_libraries(VulkanCppModule INTERFACE Vulkan::Vulkan)
    target_compile_definitions(VulkanCppModule
            INTERFACE VULKAN_HPP_DISPATCH_LOADER_DYNAMIC=1 VULKAN_HPP_NO_STRUCT_CONSTRUCTORS=1
    )
endif ()

set(ENGINE_ROOT_DIR "${CMAKE_CURRENT_LIST_DIR}")

include_directories(${Vulkan_INCLUDE_DIRS})
include_directories(${ENGINE_ROOT_DIR}/Source)
include_directories(${ENGINE_ROOT_DIR}/Source/3rdParty/ImGuizmo)
include_directories(${ENGINE_ROOT_DIR}/Source/3rdParty/tinygltf)
include_directories(${ENGINE_ROOT_DIR}/Source/3rdParty/imgui-docking)

# ---------------------------------------------------------------------------
# HLSL -> SPIR-V (the same shader sources the DX12 build uses)
# ---------------------------------------------------------------------------
set(_dxc_hints "$ENV{VULKAN_SDK}/bin" "$ENV{HOME}/vulkan-sdk/bin")
if (Vulkan_GLSLC_EXECUTABLE)
    get_filename_component(_vulkan_bin_dir "${Vulkan_GLSLC_EXECUTABLE}" DIRECTORY)
    list(APPEND _dxc_hints "${_vulkan_bin_dir}")
endif ()
find_program(DXC_EXECUTABLE NAMES dxc HINTS ${_dxc_hints} NO_CMAKE_FIND_ROOT_PATH)
if (NOT DXC_EXECUTABLE)
    message(FATAL_ERROR
            "dxc was not found. It ships with the Vulkan SDK; set VULKAN_SDK or add it to PATH.")
endif ()

if (NOT DEFINED VK_SHADER_OUTPUT_DIR OR "${VK_SHADER_OUTPUT_DIR}" STREQUAL "")
    if (CMAKE_RUNTIME_OUTPUT_DIRECTORY)
        set(VK_SHADER_OUTPUT_DIR "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/shaders")
    else ()
        set(VK_SHADER_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/shaders")
    endif ()
endif ()
file(MAKE_DIRECTORY "${VK_SHADER_OUTPUT_DIR}")

# Compile directX HLSL shader to a vulkan format, so I don't have create diferent shader for each platform
function(add_vk_hlsl_shader HLSL_SOURCE SPV_NAME SHADER_PROFILE)
    set(HLSL_PATH "${ENGINE_ROOT_DIR}/${HLSL_SOURCE}")
    set(SPV_PATH "${VK_SHADER_OUTPUT_DIR}/${SPV_NAME}")

    if (ANDROID)
        set(LOCAL_SHADER_DIR "${CMAKE_CURRENT_BINARY_DIR}/shaders")
        set(LOCAL_SPV_PATH "${LOCAL_SHADER_DIR}/${SPV_NAME}")
        set(TMP_SPV_PATH "${SPV_PATH}.tmp.${ANDROID_ABI}")
        add_custom_command(
                OUTPUT "${LOCAL_SPV_PATH}"
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${LOCAL_SHADER_DIR}"
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${VK_SHADER_OUTPUT_DIR}"
                COMMAND "${DXC_EXECUTABLE}" -T ${SHADER_PROFILE} -E main -spirv ${ARGN} -Fo "${LOCAL_SPV_PATH}" "${HLSL_PATH}"
                COMMAND "${CMAKE_COMMAND}" -E copy "${LOCAL_SPV_PATH}" "${TMP_SPV_PATH}"
                COMMAND "${CMAKE_COMMAND}" -E rename "${TMP_SPV_PATH}" "${SPV_PATH}"
                DEPENDS "${HLSL_PATH}"
                COMMENT "Compiling ${HLSL_SOURCE} -> ${SPV_NAME} (${ANDROID_ABI})"
                VERBATIM
        )
        set(VK_SPV_SHADERS ${VK_SPV_SHADERS} "${LOCAL_SPV_PATH}" PARENT_SCOPE)
    else ()
        add_custom_command(
                OUTPUT "${SPV_PATH}"
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${VK_SHADER_OUTPUT_DIR}"
                COMMAND "${DXC_EXECUTABLE}" -T ${SHADER_PROFILE} -E main -spirv ${ARGN} -Fo "${SPV_PATH}" "${HLSL_PATH}"
                DEPENDS "${HLSL_PATH}"
                COMMENT "Compiling ${HLSL_SOURCE} -> ${SPV_NAME}"
                VERBATIM
        )
        set(VK_SPV_SHADERS ${VK_SPV_SHADERS} "${SPV_PATH}" PARENT_SCOPE)
    endif ()
endfunction()

add_vk_hlsl_shader(Source/shaders/ex2VertexS.hlsl ex2VertexS.spv vs_6_0)
add_vk_hlsl_shader(Source/shaders/Ex4VS.hlsl Ex4VS.spv vs_6_0 -fvk-bind-register b0 0 0 0)
add_vk_hlsl_shader(Source/shaders/Ex2PixelS.hlsl Ex2PixelS.spv ps_6_0)
add_vk_hlsl_shader(Source/shaders/Ex4PS.hlsl Ex4PS.spv ps_6_0 -fvk-bind-register t0 0 1 0 -fvk-bind-register s0 0 2 0)

set(ENGINE_SOURCES
        ${ENGINE_ROOT_DIR}/Source/Globals.h
        ${ENGINE_ROOT_DIR}/Source/Globals.cpp
        ${ENGINE_ROOT_DIR}/Source/VkEngine.cpp # entry point
        ${ENGINE_ROOT_DIR}/Source/Application.h
        ${ENGINE_ROOT_DIR}/Source/Application.cpp

        ${ENGINE_ROOT_DIR}/Source/input/Keyboard.cpp
        ${ENGINE_ROOT_DIR}/Source/input/Keyboard.h
        ${ENGINE_ROOT_DIR}/Source/input/Mouse.cpp
        ${ENGINE_ROOT_DIR}/Source/input/Mouse.h
        ${ENGINE_ROOT_DIR}/Source/input/GamePad.cpp
        ${ENGINE_ROOT_DIR}/Source/input/GamePad.h
        ${ENGINE_ROOT_DIR}/Source/input/ModuleInput.cpp
        ${ENGINE_ROOT_DIR}/Source/input/ModuleInput.h

        ${ENGINE_ROOT_DIR}/Source/core/ModuleCamera.cpp
        ${ENGINE_ROOT_DIR}/Source/core/ModuleCamera.h
        ${ENGINE_ROOT_DIR}/Source/vk/ModuleVulkan.cpp
        ${ENGINE_ROOT_DIR}/Source/vk/ModuleVulkan.h
        ${ENGINE_ROOT_DIR}/Source/vk/ModuleResources.cpp
        ${ENGINE_ROOT_DIR}/Source/vk/ModuleResources.h
        ${ENGINE_ROOT_DIR}/Source/vk/DescriptorLayout.cpp
        ${ENGINE_ROOT_DIR}/Source/vk/DescriptorLayout.h
        ${ENGINE_ROOT_DIR}/Source/vk/ModuleSampler.cpp
        ${ENGINE_ROOT_DIR}/Source/vk/ModuleSampler.h
        ${ENGINE_ROOT_DIR}/Source/vk/ModuleShaderDescriptors.cpp
        ${ENGINE_ROOT_DIR}/Source/vk/ModuleShaderDescriptors.h
        ${ENGINE_ROOT_DIR}/Source/vk/ShaderTable.cpp
        ${ENGINE_ROOT_DIR}/Source/vk/ShaderTable.h
        ${ENGINE_ROOT_DIR}/Source/vk/utils/DDSTextureLoaderVk.cpp
        ${ENGINE_ROOT_DIR}/Source/vk/utils/DDSTextureLoaderVk.h

        ${ENGINE_ROOT_DIR}/Source/imgui/ImGuiVK.cpp
        ${ENGINE_ROOT_DIR}/Source/imgui/ImGuiVK.h

#        ${ENGINE_ROOT_DIR}/Source/exercises/Ex1Vk.cpp
#        ${ENGINE_ROOT_DIR}/Source/exercises/Ex1Vk.h
#        ${ENGINE_ROOT_DIR}/Source/exercises/Ex2Vk.cpp
#        ${ENGINE_ROOT_DIR}/Source/exercises/Ex2Vk.h
        ${ENGINE_ROOT_DIR}/Source/exercises/AssignmentVK1.cpp
        ${ENGINE_ROOT_DIR}/Source/exercises/AssignmentVK1.h

        ${ENGINE_ROOT_DIR}/Source/3rdParty/imgui-docking/imgui.cpp
        ${ENGINE_ROOT_DIR}/Source/3rdParty/imgui-docking/imgui_draw.cpp
        ${ENGINE_ROOT_DIR}/Source/3rdParty/imgui-docking/imgui_tables.cpp
        ${ENGINE_ROOT_DIR}/Source/3rdParty/imgui-docking/imgui_widgets.cpp
        ${ENGINE_ROOT_DIR}/Source/3rdParty/imgui-docking/backends/imgui_impl_sdl3.cpp
        ${ENGINE_ROOT_DIR}/Source/3rdParty/imgui-docking/backends/imgui_impl_vulkan.cpp

        ${VK_SPV_SHADERS}
)

if (ANDROID)
    # SDLActivity loads libmain.so and calls SDL_main from it.
    add_library(main SHARED ${ENGINE_SOURCES})
    set(ENGINE_TARGET main)
else ()
    add_executable(${PROJECT_NAME} ${ENGINE_SOURCES})
    set(ENGINE_TARGET ${PROJECT_NAME})
endif ()

if (VULKAN_HPP_INCLUDE_DIR)
    target_include_directories(${ENGINE_TARGET} BEFORE PRIVATE "${VULKAN_HPP_INCLUDE_DIR}")
endif ()

target_link_libraries(${ENGINE_TARGET} PRIVATE ${Vulkan_LIBRARIES}
        SDL3::SDL3
        glm::glm
        Vulkan::cppm
        vkdd::vkdd)

if (ANDROID)
    target_link_libraries(${ENGINE_TARGET} PRIVATE android log)
endif ()

if (WIN32)
    # MiniDumpWriteDump lives in dbghelp. The header's MSVC-only
    # #pragma comment(lib, "dbghelp.lib") does nothing on MinGW
    target_link_libraries(${ENGINE_TARGET} PRIVATE dbghelp)
endif ()

if (CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
#    Put here flags for MSVC
else ()
    target_compile_options(${ENGINE_TARGET} PRIVATE -Wall -Wextra -Wpedantic -Wno-missing-field-initializers $<$<CONFIG:Release>: -O3 >)
endif ()

