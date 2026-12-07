#pragma once
#include "Globals.h"
#include "imgui.h"
#include "backends/imgui_impl_sdl3.h"
#include "backends/imgui_impl_vulkan.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

// Volk headers
#ifdef IMGUI_IMPL_VULKAN_USE_VOLK
#define VOLK_IMPLEMENTATION
#include <volk.h>
#endif

class ImGuiVK {
public:
    ImGuiVK();
    ~ImGuiVK();

    ImGuiVK& operator=(const ImGuiVK&) = delete;

    // Builds the UI for this frame. Must be called before record().
    void startFrame();

    // Records the ImGui draw data into the currently active command buffer.
    // The caller must have dynamic rendering begin/end around this call.
    void record(vk::CommandBuffer commandBuffer);

};
