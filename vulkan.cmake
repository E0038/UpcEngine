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
FetchContent_MakeAvailable()

# Populate dependencies
FetchContent_MakeAvailable(SDL3 glm vkdd)

# Resolve Vulkan/SDL before the Vulkan::cppm target below uses their variables
# and imported targets (find_package must run before ${Vulkan_INCLUDE_DIR} is read).
find_package(Vulkan REQUIRED) # Make sure the VULKAN_SDK variable is set.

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

    target_sources(VulkanCppModule
            PUBLIC
            FILE_SET cxx_modules TYPE CXX_MODULES
            BASE_DIRS
            "${Vulkan_INCLUDE_DIR}"
            FILES
            "${Vulkan_INCLUDE_DIR}/vulkan/vulkan.cppm"
    )


    # Add the vulkan.cppm file directly as a source file
    target_sources(VulkanCppModule
            PRIVATE
            "${Vulkan_INCLUDE_DIR}/vulkan/vulkan.cppm"
    )
else ()
    # Create a dummy interface library when C++ 20 module is disabled
    add_library(VulkanCppModule INTERFACE)
    add_library(Vulkan::cppm ALIAS VulkanCppModule)
    target_link_libraries(VulkanCppModule INTERFACE Vulkan::Vulkan)
    target_compile_definitions(VulkanCppModule
            INTERFACE VULKAN_HPP_DISPATCH_LOADER_DYNAMIC=1 VULKAN_HPP_NO_STRUCT_CONSTRUCTORS=1
    )
endif ()

include_directories(${Vulkan_INCLUDE_DIRS})
include_directories(Source)
include_directories(Source/3rdParty/ImGuizmo)
include_directories(Source/3rdParty/tinygltf)
include_directories(Source/3rdParty/imgui-docking)

# ---------------------------------------------------------------------------
# HLSL -> SPIR-V (the same shader sources the DX12 build uses)
# ---------------------------------------------------------------------------
set(_dxc_hints "$ENV{VULKAN_SDK}/bin")
if (Vulkan_GLSLC_EXECUTABLE)
    get_filename_component(_vulkan_bin_dir "${Vulkan_GLSLC_EXECUTABLE}" DIRECTORY)
    list(APPEND _dxc_hints "${_vulkan_bin_dir}")
endif ()
find_program(DXC_EXECUTABLE NAMES dxc HINTS ${_dxc_hints})
if (NOT DXC_EXECUTABLE)
    message(FATAL_ERROR
            "dxc was not found. It ships with the Vulkan SDK; set VULKAN_SDK or add it to PATH.")
endif ()

set(VK_SHADER_OUTPUT_DIR "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/shaders")
file(MAKE_DIRECTORY "${VK_SHADER_OUTPUT_DIR}")

# Compile directX HLSL shader to a vulkan format, so I don't have create diferent shader for each platform
function(add_vk_hlsl_shader HLSL_SOURCE SPV_NAME SHADER_PROFILE)
    set(HLSL_PATH "${CMAKE_SOURCE_DIR}/${HLSL_SOURCE}")
    set(SPV_PATH "${VK_SHADER_OUTPUT_DIR}/${SPV_NAME}")

    add_custom_command(
            OUTPUT "${SPV_PATH}"
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${VK_SHADER_OUTPUT_DIR}"
            COMMAND "${DXC_EXECUTABLE}" -T ${SHADER_PROFILE} -E main -spirv ${ARGN} -Fo "${SPV_PATH}" "${HLSL_PATH}"
            DEPENDS "${HLSL_PATH}"
            COMMENT "Compiling ${HLSL_SOURCE} -> ${SPV_NAME}"
            VERBATIM
    )

    set(VK_SPV_SHADERS ${VK_SPV_SHADERS} "${SPV_PATH}" PARENT_SCOPE)
endfunction()

add_vk_hlsl_shader(Source/shaders/ex2VertexS.hlsl ex2VertexS.spv vs_6_0)
add_vk_hlsl_shader(Source/shaders/Ex4VS.hlsl Ex4VS.spv vs_6_0 -fvk-bind-register b0 0 0 0)
add_vk_hlsl_shader(Source/shaders/Ex2PixelS.hlsl Ex2PixelS.spv ps_6_0)
add_vk_hlsl_shader(Source/shaders/Ex4PS.hlsl Ex4PS.spv ps_6_0 -fvk-bind-register t0 0 1 0 -fvk-bind-register s0 0 2 0)

add_executable(${PROJECT_NAME}
        Source/Globals.h
        Source/Globals.cpp
        Source/VkEngine.cpp # entry point
        Source/Application.h
        Source/Application.cpp

        Source/input/Keyboard.cpp
        Source/input/Keyboard.h
        Source/input/Mouse.cpp
        Source/input/Mouse.h
        Source/input/GamePad.cpp
        Source/input/GamePad.h
        Source/input/ModuleInput.cpp
        Source/input/ModuleInput.h

        Source/core/ModuleCamera.cpp
        Source/core/ModuleCamera.h
        Source/vk/ModuleVulkan.cpp
        Source/vk/ModuleVulkan.h
        Source/vk/ModuleResources.cpp
        Source/vk/ModuleResources.h
        Source/vk/ModuleSampler.cpp
        Source/vk/ModuleSampler.h
        Source/vk/ModuleShaderDescriptors.cpp
        Source/vk/ModuleShaderDescriptors.h
        Source/vk/ShaderTable.cpp
        Source/vk/ShaderTable.h
        Source/vk/utils/DDSTextureLoaderVk.cpp
        Source/vk/utils/DDSTextureLoaderVk.h

        Source/imgui/ImGuiVK.cpp
        Source/imgui/ImGuiVK.h

#        Source/exercises/Ex1Vk.cpp
#        Source/exercises/Ex1Vk.h
#        Source/exercises/Ex2Vk.cpp
#        Source/exercises/Ex2Vk.h
        Source/exercises/AssignmentVK1.cpp
        Source/exercises/AssignmentVK1.h

        Source/3rdParty/imgui-docking/imgui.cpp
        Source/3rdParty/imgui-docking/imgui_draw.cpp
        Source/3rdParty/imgui-docking/imgui_tables.cpp
        Source/3rdParty/imgui-docking/imgui_widgets.cpp
        Source/3rdParty/imgui-docking/backends/imgui_impl_sdl3.cpp
        Source/3rdParty/imgui-docking/backends/imgui_impl_vulkan.cpp

        ${VK_SPV_SHADERS}
)

target_link_libraries(${PROJECT_NAME} PRIVATE ${Vulkan_LIBRARIES}
        SDL3::SDL3
        glm::glm
        Vulkan::cppm
        vkdd::vkdd)
if (CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
#    Put here flags for MSVC
else ()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic -Wno-missing-field-initializers $<$<CONFIG:Release>: -O3 >)
endif ()

