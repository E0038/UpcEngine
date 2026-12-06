#pragma once
#include <string>

#define NOMINMAX
#define INITGUID

#define FRAMES_IN_FLIGHT 3
#define ENGINE_NAME "MyEngine"
#define APP_NAME "MyEngine"
#define APP_VERSION_MAJOR 1
#define APP_VERSION_MINOR 0
#define APP_VERSION_PATCH 0
constexpr std::string APP_VERSION_STRING = "1.0.0";
#ifdef WIN32
//directx12 globals
#ifndef DRIVER_3D_DX12
#define DRIVER_3D_DX12
#endif
#ifdef _DEBUG
#define USE_PIX 1
#else
#define USE_PIX 0
#endif 

#define _CRT_SECURE_NO_WARNINGS

#include <windows.h>
#include <memory>
#include <wrl.h>
#include <d3d12.h>
#include "d3dx12.h"

#include "dx12/util/SimpleMath.h"

#if USE_PIX
#include "pix3.h"
#endif 

#include <assert.h>

using namespace DirectX;
using namespace DirectX::SimpleMath;
using Microsoft::WRL::ComPtr;

#define LOG(format, ...) log(__FILE__, __LINE__, format, __VA_ARGS__);
void log(const char file[], int line, const char* format, ...);


#include "dx12/debug/debug_draw.hpp"
inline const ddVec3& ddConvert(const DirectX::SimpleMath::Vector3& v) { return reinterpret_cast<const ddVec3&>(v); }
inline const ddMat4x4& ddConvert(const DirectX::SimpleMath::Matrix& m) { return reinterpret_cast<const ddMat4x4&>(m); }


inline size_t alignUp(size_t value, size_t alignment)
{
    return (value + alignment - 1) & ~(alignment - 1);
}

#if USE_PIX
#define BEGIN_EVENT(commandList, text)  PIXBeginEvent(commandList, PIX_COLOR_DEFAULT, text)
#define END_EVENT(commandList) PIXEndEvent(commandList)
#define SET_MARKER(commandList, text) PIXSetMarker(commandList, PIX_COLOR_DEFAULT, text)
#else
#define BEGIN_EVENT(commandList, text)
#define END_EVENT(commandList)
#define SET_MARKER(commandList, text) 
#endif
#else
//vk globals
#include <assert.h>
#ifndef DRIVER_3D_VK
#define DRIVER_3D_VK
#endif
#include <vulkan/vulkan.hpp>
#if defined(__INTELLISENSE__) || !defined(USE_CPP20_MODULES)
#include <vulkan/vulkan_raii.hpp>
#else
import vulkan_hpp;
#endif

// SDL3 includes
#include <SDL3/SDL.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_vulkan.h>
// GLM mathematics library
#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#endif
#include "util/debug_system.h"
#include <imgui.h>
#include <imgui_internal.h>
