cmake_minimum_required(VERSION 4.3)
project(Engine CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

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

set_source_files_properties(Source/shaders/Ex2PixelS.hlsl PROPERTIES VS_SHADER_TYPE "Pixel")
set_source_files_properties(Source/shaders/ex2VertexS.hlsl PROPERTIES VS_SHADER_TYPE "Vertex")
set_source_files_properties(Source/shaders/Ex3ContantS.hlsl PROPERTIES VS_SHADER_TYPE "Vertex")
set_source_files_properties(Source/shaders/Ex4PS.hlsl PROPERTIES VS_SHADER_TYPE "Pixel")
set_source_files_properties(Source/shaders/Ex4VS.hlsl PROPERTIES VS_SHADER_TYPE "Vertex")

OPTION(FORCE_VULKAN "Force vulkan build on window" OFF) # Disabled by default

if(WIN32 AND NOT FORCE_VULKAN)
    include(d3d12.cmake)
else()
    include(vulkan.cmake)
endif()
