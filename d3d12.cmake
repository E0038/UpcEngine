add_subdirectory(Source/3rdParty/DirectXTex)

set(CMAKE_WIN32_EXECUTABLE ON)
set(CMAKE_CXX_COMPILER_ID "MSVC")
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(VCPKG_TARGET_TRIPLET ON)

set(ENABLE_CODE_ANALYSIS ON)

set(BUILD_TEST_TEMPLATE ON)

if (NOT BUILD_TEST_TEMPLATE)
    set(ENABLE_CODE_ANALYSIS OFF)
endif ()

# ---------------------------------------------------------------------------
# Shaders
# ---------------------------------------------------------------------------
set(HLSL_SHADER_FILES
        Source/shaders/Ex2PixelS.hlsl
        Source/shaders/ex2VertexS.hlsl
        Source/shaders/Ex3ContantS.hlsl
        Source/shaders/Ex4PS.hlsl
        Source/shaders/Ex4VS.hlsl
)

# ---------------------------------------------------------------------------
# Include paths
# ---------------------------------------------------------------------------
include_directories(Source)
include_directories(Source/3rdParty/ImGuizmo)
include_directories(Source/3rdParty/tinygltf)
include_directories(Source/3rdParty/imgui-docking)
include_directories(Source/3rdParty/DirectXTex)


# ---------------------------------------------------------------------------
# Executable
# ---------------------------------------------------------------------------
add_executable(${PROJECT_NAME} WIN32
#        Source/d3dx12.h
        Source/Engine.rc
        Source/Engine.cpp
        Source/Engine.h
        Source/dx12/debug/debug_draw.hpp
        Source/dx12/debug/DebugDrawPass.cpp
        Source/dx12/debug/DebugDrawPass.h

        Source/framework.h
        Source/Globals.cpp
        Source/Globals.h
        Source/Module.h
        Source/par_shapes.h
        Source/input/PlatformHelpers.h
        Source/dx12/util/ReadData.h
        Source/Resource.h
        Source/dx12/util/SimpleMath.cpp
        Source/dx12/util/SimpleMath.h
        Source/dx12/util/SimpleMath.inl
        Source/targetver.h

        Source/dx12/ModuleD3D12.cpp
        Source/dx12/ModuleD3D12.h
        Source/dx12/ModuleResources.cpp
        Source/dx12/ModuleResources.h

        Source/input/ModuleInput.cpp
        Source/input/ModuleInput.h
        Source/input/GamePad.cpp
        Source/input/GamePad.h
        Source/input/Keyboard.cpp
        Source/input/Keyboard.h
        Source/input/Mouse.cpp
        Source/input/Mouse.h

        Source/imgui/ImGuiPass.cpp
        Source/imgui/ImGuiPass.h
        Source/imgui/ModuleUI.cpp
        Source/imgui/ModuleUI.h

#        We don't need to compile the exercise for the relese this might reduce some size
#        Source/exercises/Exercise1.cpp
#        Source/exercises/Exercise1.h
#        Source/exercises/Exercise2.cpp
#        Source/exercises/Exercise2.h
#        Source/exercises/Exercise3.cpp
#        Source/exercises/Exercise3.h
#        Source/exercises/Exercise4.cpp
#        Source/exercises/Exercise4.h

        Source/exercises/Assignment1.cpp
        Source/exercises/Assignment1.h

        Source/dx12/ModuleShaderDescriptors.cpp
        Source/dx12/ModuleShaderDescriptors.h
        Source/dx12/ModuleSampler.cpp
        Source/dx12/ModuleSampler.h
        Source/dx12/ShaderTable.cpp
        Source/dx12/ShaderTable.h
        Source/dx12/ModuleCamera.cpp
        Source/dx12/ModuleCamera.h
        Source/dx12/ModuleScene.cpp
        Source/dx12/ModuleScene.h
        Source/dx12/SceneRenderTarget.cpp
        Source/dx12/SceneRenderTarget.h

        Source/Application.h
        Source/Application.cpp
        #compile imgui backend
        Source/3rdParty/imgui-docking/imgui.cpp
        Source/3rdParty/imgui-docking/imgui_draw.cpp
        Source/3rdParty/imgui-docking/imgui_tables.cpp
        Source/3rdParty/imgui-docking/imgui_widgets.cpp
        Source/3rdParty/imgui-docking/backends/imgui_impl_dx12.cpp
        Source/3rdParty/imgui-docking/backends/imgui_impl_win32.cpp
        ${HLSL_SHADER_FILES}
)

# ---------------------------------------------------------------------------
# Precompiled headers
# ---------------------------------------------------------------------------
# Globals.h is the precompiled header: every first-party translation unit
# includes it first. The sources below must NOT be force-included with it:
#   * imgui defines IMGUI_DEFINE_MATH_OPERATORS after its first include.
#   * GamePad.cpp and SimpleMath.cpp are standalone Microsoft sources.
#   * DebugDrawPass.cpp defines DEBUG_DRAW_IMPLEMENTATION *before* including
#     Globals.h, which the PCH would skip.
target_precompile_headers(${PROJECT_NAME} PRIVATE Source/Globals.h)

set_source_files_properties(
        Source/3rdParty/imgui-docking/imgui.cpp
        Source/3rdParty/imgui-docking/imgui_draw.cpp
        Source/3rdParty/imgui-docking/imgui_tables.cpp
        Source/3rdParty/imgui-docking/imgui_widgets.cpp
        Source/3rdParty/imgui-docking/backends/imgui_impl_dx12.cpp
        Source/3rdParty/imgui-docking/backends/imgui_impl_win32.cpp
        Source/dx12/util/SimpleMath.cpp
        Source/input/GamePad.cpp
        Source/dx12/debug/DebugDrawPass.cpp
        PROPERTIES SKIP_PRECOMPILE_HEADERS ON
)

#private system requirements
target_link_libraries(${PROJECT_NAME} PRIVATE
        dxguid.lib
        d3d12.lib
        dxgi.lib
        d3dcompiler.lib
        dbghelp.lib
        gdi32.lib
        user32.lib
        shell32.lib
        windowscodecs.lib
        uuid.lib
        ole32.lib

)
# ---------------------------------------------------------------------------
# dependencies
# ---------------------------------------------------------------------------
include(FetchContent)
FetchContent_Declare(
        DirectXMath
        GIT_REPOSITORY https://github.com/microsoft/DirectXMath.git
        GIT_TAG jun2026
        GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(DirectXMath)

#fixme finish migrate to Fetch so i can remove the last dependency from vcpkg and have the project cleaner
#[[
#WIN PIX does not have cmake file so i have build it a bit different
# 1. download the NuGet package
FetchContent_Declare(
        winpixevent
        URL "https://www.nuget.org/api/v2/package/WinPixEventRuntime/1.0.240308001"
)
FetchContent_MakeAvailable(winpixevent)

if(CMAKE_VS_PLATFORM_NAME STREQUAL "ARM64" OR CMAKE_SYSTEM_PROCESSOR MATCHES "ARM64|aarch64")
    set(PIX_ARCH "ARM64")
else()
    set(PIX_ARCH "x64")
endif()

# Create a CMake target manually
add_library(WinPixEventRuntime SHARED IMPORTED)
set_target_properties(WinPixEventRuntime PROPERTIES
        IMPORTED_IMPLIB "${winpixevent_SOURCE_DIR}/bin/${PIX_ARCH}/WinPixEventRuntime.lib"
        IMPORTED_LOCATION "${winpixevent_SOURCE_DIR}/bin/${PIX_ARCH}/WinPixEventRuntime.dll"
        INTERFACE_INCLUDE_DIRECTORIES "${winpixevent_SOURCE_DIR}/include"
        INTERFACE_COMPILE_DEFINITIONS "USE_PIX"
)
]]

# this works but i don't want to have two instances of so I created and adapted the cmake build file in the vendored dir
#FetchContent_Declare(
#        DirectXTex
#        GIT_REPOSITORY https://github.com/microsoft/DirectXTex.git
#        GIT_TAG may2026
#        GIT_SHALLOW TRUE
#)
#
#FetchContent_MakeAvailable(DirectXTex)
# I still keep the lib vendored because in the vcpkg is missing some headers, I might move it outside when I have more time to fix it.
#find_package(directxtex CONFIG REQUIRED) # don't work with vcpkg
target_link_libraries(${PROJECT_NAME} PRIVATE DirectXTex)

find_package(winpixevent CONFIG REQUIRED)
target_link_libraries(${PROJECT_NAME} PRIVATE Microsoft::WinPixEventRuntime)

#find_package(directxmath CONFIG REQUIRED)
target_link_libraries(${PROJECT_NAME} PRIVATE DirectXMath)

#find_package(directx-headers CONFIG REQUIRED)
#target_link_libraries(${PROJECT_NAME} PRIVATE Microsoft::DirectX-Headers Microsoft::DirectX-Guids)

# ---------------------------------------------------------------------------
# Compiler options
# ---------------------------------------------------------------------------
target_compile_options(${PROJECT_NAME} PRIVATE
        "/wd4061" "/wd4365" "/wd4514" "/wd4571" "/wd4668" "/wd4710" "/wd4820" "/wd5039" "/wd5045"
        "/wd4265" "/wd4625" "/wd4626" "/wd4986" "/wd5204" "/wd5220")

if (ENABLE_CODE_ANALYSIS)
    target_compile_options(${PROJECT_NAME} PRIVATE /analyze)
endif ()

if (BUILD_TEST_TEMPLATE)
    target_compile_options(${PROJECT_NAME} PRIVATE "/wd4555")
endif ()

target_compile_definitions(${PROJECT_NAME} PRIVATE _WIN32_WINNT=0x0A00)

set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT ${PROJECT_NAME})
