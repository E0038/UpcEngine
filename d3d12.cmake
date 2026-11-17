include_external_msproject(DirectXTex Source/3rdParty/DirectXTex)

set(CMAKE_WIN32_EXECUTABLE ON)
set(CMAKE_CXX_COMPILER_ID "MSVC")
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_WIN32_EXECUTABLE ON)
set(CMAKE_CXX_COMPILER_ID "MSVC")

set(ENABLE_CODE_ANALYSIS ON)

set(BUILD_TEST_TEMPLATE ON)

if (NOT BUILD_TEST_TEMPLATE)
    set(ENABLE_CODE_ANALYSIS OFF)
endif ()

include_directories(Source)
include_directories(Source/3rdParty/WinPixEventRunTime/Include)
include_directories(Source/3rdParty/ImGuizmo)
include_directories(Source/3rdParty/tinygltf)
include_directories(Source/3rdParty/imgui-docking)
include_directories(Source/3rdParty/DirectXTex)

add_executable(${PROJECT_NAME} Source/Application.cpp)
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE
        dxguid.lib
        d3d12.lib
        dxgi.lib
        d3dcompiler.lib
        gdi32.lib
        user32.lib
        shell32.lib
)

find_package(directxmath CONFIG REQUIRED)
target_link_libraries(${PROJECT_NAME} PRIVATE Microsoft::DirectXMath)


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

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E $<IF:$<BOOL:$<TARGET_RUNTIME_DLLS:${PROJECT_NAME}>>,copy,true>
        $<TARGET_RUNTIME_DLLS:${PROJECT_NAME}> $<TARGET_FILE_DIR:${PROJECT_NAME}>
        COMMAND_EXPAND_LISTS
)

if (TARGET Microsoft::DirectX12-Agility)
    file(MAKE_DIRECTORY "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/D3D12")
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_PROPERTY:Microsoft::DirectX12-Core,IMPORTED_LOCATION_RELEASE> $<TARGET_FILE_DIR:${PROJECT_NAME}>/D3D12
            COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_PROPERTY:Microsoft::DirectX12-Layers,IMPORTED_LOCATION_DEBUG> $<TARGET_FILE_DIR:${PROJECT_NAME}>/D3D12
            COMMAND ${CMAKE_COMMAND} -E rm -f $<TARGET_FILE_DIR:${PROJECT_NAME}>/D3D12Core.dll
            COMMAND ${CMAKE_COMMAND} -E rm -f $<TARGET_FILE_DIR:${PROJECT_NAME}>/d3d12SDKLayers.dll
            COMMAND_EXPAND_LISTS
    )
endif ()