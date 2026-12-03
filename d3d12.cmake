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
# Include paths
# ---------------------------------------------------------------------------
include_directories(Source)
include_directories(Source/3rdParty/WinPixEventRunTime/Include)
include_directories(Source/3rdParty/ImGuizmo)
include_directories(Source/3rdParty/tinygltf)
include_directories(Source/3rdParty/imgui-docking)
include_directories(Source/3rdParty/DirectXTex/DirectXTex)
include_directories(Source/3rdParty/DirectXTex/Common)


# ---------------------------------------------------------------------------
# Executable
# ---------------------------------------------------------------------------
add_executable(${PROJECT_NAME} WIN32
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

        Source/exercises/Exercise1.cpp
        Source/exercises/Exercise1.h
        Source/exercises/Exercise2.cpp
        Source/exercises/Exercise2.h
        Source/exercises/Exercise3.cpp
        Source/exercises/Exercise3.h
        Source/exercises/Exercise4.cpp
        Source/exercises/Exercise4.h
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
        Source/dx12/ModuleShaderDescriptors.cpp
        Source/dx12/ModuleShaderDescriptors.h
        Source/dx12/ModuleSampler.cpp
        Source/dx12/ModuleSampler.h
        Source/dx12/ShaderTable.cpp
        Source/dx12/ShaderTable.h
        Source/dx12/ModuleCamera.cpp
        Source/dx12/ModuleCamera.h
        Source/exercises/ExerCamera.cpp
        Source/exercises/ExerCamera.h
)

target_link_libraries(${PROJECT_NAME} PRIVATE
        DirectXTex
        dxguid.lib
        d3d12.lib
        dxgi.lib
        d3dcompiler.lib
        gdi32.lib
        user32.lib
        shell32.lib
        windowscodecs.lib
        uuid.lib
        ole32.lib

)
# ---------------------------------------------------------------------------
# vcpkg dependencies
# ---------------------------------------------------------------------------
find_package(directxmath CONFIG REQUIRED)
target_link_libraries(${PROJECT_NAME} PRIVATE Microsoft::DirectXMath)

find_package(winpixevent CONFIG QUIET)
#
# all this winpix config is ugly and not sure it has to be this complicated but for now it works...
if (NOT TARGET Microsoft::WinPixEventRuntime)
    set(_pix_root "${CMAKE_CURRENT_LIST_DIR}/Source/3rdParty/WinPixEventRunTime")

    if (CMAKE_SIZEOF_VOID_P EQUAL 8)
        if (CMAKE_SYSTEM_PROCESSOR MATCHES "^(ARM64|arm64|aarch64)$")
            set(_pix_arch ARM64)
        else ()
            set(_pix_arch x64)
        endif ()
    else ()
        set(_pix_arch x86)
    endif ()

    set(_pix_lib "${_pix_root}/bin/${_pix_arch}/WinPixEventRuntime.lib")
    set(_pix_dll "${_pix_root}/bin/${_pix_arch}/WinPixEventRuntime.dll")

    if (EXISTS "${_pix_lib}" AND EXISTS "${_pix_dll}")
        message(STATUS "winpixevent vcpkg port not found, using bundled WinPixEventRuntime (${_pix_arch})")

        add_library(Microsoft::WinPixEventRuntime SHARED IMPORTED)
        set_target_properties(Microsoft::WinPixEventRuntime PROPERTIES
                IMPORTED_LOCATION                  "${_pix_dll}"
                IMPORTED_IMPLIB                    "${_pix_lib}"
                # The bundled package keeps headers under Include/WinPixEventRuntime.
                INTERFACE_INCLUDE_DIRECTORIES      "${_pix_root}/Include/WinPixEventRuntime"
                IMPORTED_LINK_INTERFACE_LANGUAGES  "C")
    else ()
        message(FATAL_ERROR
                "WinPixEventRuntime was not found.\n"
                "Install it with vcpkg (\"vcpkg install winpixevent:x64-windows\" via the project manifest) "
                "or restore Source/3rdParty/WinPixEventRunTime.")
    endif ()

    unset(_pix_lib)
    unset(_pix_dll)
    unset(_pix_arch)
    unset(_pix_root)
endif ()
target_link_libraries(${PROJECT_NAME} PRIVATE Microsoft::WinPixEventRuntime)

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
